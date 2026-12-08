#include "audio_ps4.h"
#include "pad_speaker_probe.h"
#include "../log.h"
#include "../platform.h"
#include <orbis/AudioOut.h>
#include <orbis/UserService.h>
#include <array>
#include <mutex>
#include <unistd.h>

// OpenOrbis's incomplete enum cannot represent PADSPK. The exported C ABI
// takes a 32-bit port selector; keep this declaration local to the probe.
extern "C" int32_t mw3AudioOutOpenPad(int32_t, int32_t, int32_t, uint32_t,
                                    uint32_t, uint32_t) __asm__("sceAudioOutOpen");

namespace ps4audio
{
    namespace
    {
        constexpr unsigned kCapacity = 24;
        using Frame = std::array<float, 512>;
        Frame ring[kCapacity];
        std::mutex lock;
        unsigned read = 0, write = 0, held = 0;
        uint64_t dropped = 0;
        int handle = -1;
        bool ready = false;

        void SpeakerProbe(void*)
        {
            int32_t user = ORBIS_USER_SERVICE_USER_ID_INVALID;
            if (sceUserServiceGetInitialUser(&user) < 0) return;
            // Public ABI reference: shadPS4 AudioOut OrbisAudioOutPort::PadSpk
            // is 4. Our OpenOrbis header only names MAIN. Hardware validation
            // is the purpose of this opt-in test, not presumed from emulation.
            constexpr int32_t kPadSpk = 4;
            const int port = mw3AudioOutOpenPad(user, kPadSpk, 0, ps4speaker::kBlock,
                ps4speaker::kRate, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_MONO);
            LOGI("ps4 speaker probe: PADSPK user=%08X mono 48kHz/256 open=%08X (not radio audio)",
                unsigned(user), unsigned(port));
            if (port < 0) return;
            int volume = 8192; // quarter-scale port volume, in addition to quiet PCM
            const int gain = sceAudioOutSetVolume(port, 1, &volume);
            if (gain < 0)
            {
                LOGW("ps4 speaker probe: volume failed %08X; no tone sent", unsigned(gain));
                sceAudioOutClose(port);
                return;
            }
            int result = 0;
            alignas(16) std::array<int16_t, ps4speaker::kBlock> pcm{};
            for (uint32_t b = 0; b < ps4speaker::kBlocks + 2; ++b)
            {
                pcm = ps4speaker::ProbeBlock(b);
                result = sceAudioOutOutput(port, pcm.data());
                if (result < 0) break;
            }
            // Drain before close; keep the final submitted buffer alive.
            if (result >= 0) result = sceAudioOutOutput(port, nullptr);
            const int closed = sceAudioOutClose(port);
            LOGI("ps4 speaker probe: finished output=%08X close=%08X; confirm which physical speaker played",
                unsigned(result), unsigned(closed));
        }

        void Output(void*)
        {
            uint64_t outputs = 0, silent = 0;
            for (;;)
            {
                alignas(16) Frame frame{};
                {
                    std::lock_guard guard(lock);
                    if (held)
                    {
                        frame = ring[read];
                        read = (read + 1) % kCapacity;
                        --held;
                    }
                    else ++silent;
                }
                // Blocking AudioOut is the consumer clock, never the guest's.
                const int result = sceAudioOutOutput(handle, frame.data());
                if (result < 0)
                {
                    LOGW("ps4 audio: output failed %08X; disabling sink", unsigned(result));
                    { std::lock_guard guard(lock); ready = false; held = 0; }
                    sceAudioOutClose(handle);
                    return;
                }
                if (++outputs % 1875 == 0)
                {
                    unsigned queued;
                    uint64_t drops;
                    { std::lock_guard guard(lock); queued = held; drops = dropped; }
                    LOGI("ps4 audio: %llu output blocks, %llu empty-queue blocks, %llu dropped, %u queued",
                         (unsigned long long)outputs, (unsigned long long)silent, (unsigned long long)drops, queued);
                }
            }
        }
    }

    bool Open()
    {
        const int init = sceAudioOutInit();
        LOGI("ps4 audio: AudioOut init=%08X", unsigned(init));
        // OpenOrbis' audio-wav sample uses the system user for main output.
        // Pad ownership still belongs to the signed-in player; audio need not.
        const auto open = [](int32_t user)
        {
            const int port = sceAudioOutOpen(user, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0, 256, 48000,
                                            ORBIS_AUDIO_OUT_PARAM_FORMAT_FLOAT_STEREO);
            LOGI("ps4 audio: open user=%08X main, 256 samples, 48000 Hz stereo float -> %08X",
                 unsigned(user), unsigned(port));
            return port;
        };
        handle = open(ORBIS_USER_SERVICE_USER_ID_SYSTEM);
        if (handle < 0)
        {
            int32_t user = ORBIS_USER_SERVICE_USER_ID_INVALID;
            const int users = sceUserServiceInitialize(nullptr);
            const int result = sceUserServiceGetInitialUser(&user);
            if (result < 0)
            {
                LOGW("ps4 audio: user lookup failed %08X (init %08X)", unsigned(result), unsigned(users));
                return false;
            }
            if (user != ORBIS_USER_SERVICE_USER_ID_SYSTEM) handle = open(user);
            if (handle < 0) { LOGW("ps4 audio: open failed %08X", unsigned(handle)); return false; }
        }
        int volumes[2] = {32768, 32768};
        const int volume = sceAudioOutSetVolume(handle, 3, volumes);
        LOGI("ps4 audio: main output handle=%08X, 48000 Hz stereo float, 256 samples, volume=%08X", unsigned(handle), unsigned(volume));
        { std::lock_guard guard(lock); ready = true; }
        if (!platform::StartThread(Output, nullptr, 2 * 1024 * 1024, "mw3-audio-out"))
        {
            { std::lock_guard guard(lock); ready = false; }
            sceAudioOutClose(handle);
            return false;
        }
        if (access("/data/mw3-ps4/test-controller-speaker", F_OK) == 0 &&
            !platform::StartThread(SpeakerProbe, nullptr, 256 * 1024, "mw3-speaker-test"))
            LOGW("ps4 speaker probe: could not start diagnostic worker");
        return true;
    }

    unsigned QueuedFrames()
    {
        std::lock_guard guard(lock);
        return held;
    }

    void Write(const uint8_t* guestPlanes)
    {
        Frame frame;
        Convert(guestPlanes, frame.data());
        std::lock_guard guard(lock);
        if (!ready) return;
        if (held == kCapacity) { ++dropped; return; }
        ring[write] = frame;
        write = (write + 1) % kCapacity;
        ++held;
    }
}
