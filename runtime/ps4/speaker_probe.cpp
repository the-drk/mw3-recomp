#include "speaker_probe.h"
#include "reload_playback.h"
#include "../log.h"
#include "../platform.h"
#include <orbis/AudioOut.h>
#include <orbis/UserService.h>
#include <cerrno>
#include <unistd.h>

// OpenOrbis only declares MAIN in its enum. The public C ABI uses a 32-bit
// selector, PadSpk=4 (shadPS4 audioout.h). No out-of-range enum conversions.
extern "C" int32_t mw3SpeakerOpen(int32_t, int32_t, int32_t, uint32_t,
                                 uint32_t, uint32_t) __asm__("sceAudioOutOpen");

namespace ps4speaker
{
    namespace
    {
        struct Backend
        {
            void Initialize()
            {
                const int result = sceUserServiceInitialize(nullptr);
                LOGI("speaker test v2: worker entered; UserService init=%08X (already initialized is allowed)", unsigned(result));
            }
            bool User(int32_t& user)
            {
                user = ORBIS_USER_SERVICE_USER_ID_INVALID;
                const int result = sceUserServiceGetInitialUser(&user);
                LOGI("speaker test v2: initial user result=%08X id=%08X", unsigned(result), unsigned(user));
                return result >= 0;
            }
            void NoUser() { LOGW("speaker test v2: stopped; no signed-in player after 10 attempts"); }
            void Wait(unsigned micros) { usleep(micros); }
            int Open(int32_t user)
            {
                LOGI("speaker test v2: opening PADSPK=4 user=%08X mono S16 48000Hz/256; MAIN unchanged", unsigned(user));
                const int port = mw3SpeakerOpen(user, 4, 0, kBlock, kRate, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_MONO);
                LOGI("speaker test v2: PADSPK open=%08X", unsigned(port));
                return port;
            }
            int Volume(int port)
            {
                int32_t volume = 16384; // half port gain; PCM peak <=2000
                const int result = sceAudioOutSetVolume(port, 1, &volume);
                LOGI("speaker test v2: volume result=%08X (no system volume changes)", unsigned(result));
                return result;
            }
            void Begin(int) { LOGI("speaker test v2: sending two quiet tones to controller; not radio playback"); }
            int Output(int port, const int16_t* pcm, unsigned block)
            {
                const int result = sceAudioOutOutput(port, pcm);
                if (block == 0 || result < 0)
                    LOGI("speaker test v2: output block=%u result=%08X", block, unsigned(result));
                return result;
            }
            void Drain(int port)
            {
                const int result = sceAudioOutOutput(port, nullptr);
                uint64_t time = 0;
                const int timed = sceAudioOutGetLastOutputTime(port, &time);
                LOGI("speaker test v2: drain=%08X last-output query=%08X time=%llu", unsigned(result), unsigned(timed), (unsigned long long)time);
            }
            void Close(int port)
            {
                const int result = sceAudioOutClose(port);
                LOGI("speaker test v2: close=%08X; hardware audibility still needs confirmation", unsigned(result));
            }
        };
        void Worker(void*) { Backend io; Run(io); }
    }

    void StartDiagnostic()
    {
        ps4reload::StartSpeaker();
        if (ps4reload::playback.enabled.load()) return; // never open two PADSPK probes
        errno = 0;
        const int marker = access("/data/mw3-ps4/test-controller-speaker", F_OK);
        const int error = marker < 0 ? errno : 0;
        LOGI("speaker test v2: marker /data/mw3-ps4/test-controller-speaker present=%u errno=%d", marker == 0 ? 1u : 0u, error);
        if (marker != 0) return;
        const bool started = platform::StartThread(Worker, nullptr, 256 * 1024, "mw3-speaker-test");
        LOGI("speaker test v2: worker start=%u", started ? 1u : 0u);
    }
}
