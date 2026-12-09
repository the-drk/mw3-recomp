#include "reload_playback.h"
#include "../platform.h"
#include "../log.h"
#include <orbis/AudioOut.h>
#include <orbis/UserService.h>
#include <unistd.h>

extern "C" int32_t mw3ReloadOpen(int32_t, int32_t, int32_t, uint32_t,
    uint32_t, uint32_t) __asm__("sceAudioOutOpen");
namespace ps4reload
{
    namespace
    {
        void Worker(void*)
        {
            sceUserServiceInitialize(nullptr);
            int port = -1;
            for (unsigned attempt = 0; attempt < 10; ++attempt)
            {
                int32_t user = -1;
                if (sceUserServiceGetInitialUser(&user) >= 0 && user >= 0 && user != 255)
                    port = mw3ReloadOpen(user, 4, 0, 256, 48000, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_MONO);
                if (port >= 0) break;
                usleep(250000);
            }
            LOGI("reload speaker v2: PADSPK open=%08X; player weapon reloads, MAIN unchanged", unsigned(port));
            if (port < 0) return;
            int32_t volume = 16384;
            if (sceAudioOutSetVolume(port, 1, &volume) < 0) { sceAudioOutClose(port); return; }
            playback.ready.store(true);
            Chunk chunk;
            unsigned at = 0, phase = 0, previousToken = 0;
            bool have = false;
            uint64_t blocks = 0, audible = 0;
            for (;;)
            {
                alignas(16) std::array<int16_t, 256> out{};
                bool nonzero = false;
                const uint64_t now = NowMs();
                bool valid = have && playback.Valid(chunk.token) && now - chunk.time <= 80;
                bool empty = false;
                for (unsigned i = 0; i < out.size(); ++i)
                {
                    if (empty) break;
                    if (!have || at >= chunk.samples)
                    {
                        have = playback.Pop(chunk); at = 0;
                        if (!have) { phase = 0; previousToken = 0; empty = true; continue; }
                        if (previousToken != chunk.token) { phase = 0; previousToken = chunk.token; }
                        valid = playback.Valid(chunk.token); // Pop already checked age using its newer clock
                    }
                    if (!valid) { have = false; continue; }
                    // Rational input rate -> 48000 zero-order hold. Deliberately low
                    // gain (1/8 PCM + half port gain), no system volume changes.
                    out[i] = chunk.pcm[at] / 8;
                    nonzero |= out[i] != 0;
                    phase += chunk.rate;
                    if (phase >= 48000) { phase -= 48000; ++at; }
                }
                const int result = sceAudioOutOutput(port, out.data());
                if (result < 0)
                {
                    playback.ready.store(false);
                    LOGW("reload speaker v1: output failed=%08X; disabled until restart, MAIN retained", unsigned(result));
                    break;
                }
                if (nonzero) ++audible;
                if (++blocks % 1875 == 0)
                    LOGI("reload speaker v1: blocks=%llu nonzero=%llu dropped=%u", (unsigned long long)blocks,
                        (unsigned long long)audible, playback.drops.load());
            }
            sceAudioOutClose(port);
        }
    }
    void StartSpeaker()
    {
        const bool enabled = access("/data/mw3-ps4/disable-reload-speaker", F_OK) != 0;
        playback.enabled.store(enabled);
        LOGI("reload speaker v3: enabled=%u (default on; disable-reload-speaker opts out); 96 generation-checked reusable slots", enabled ? 1u : 0u);
        if (enabled) LOGI("reload speaker v1: worker start=%u", platform::StartThread(Worker, nullptr, 256 * 1024, "mw3-reload-spk") ? 1u : 0u);
    }
}
