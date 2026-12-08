#pragma once
#include <array>
#include <cmath>
#include <cstdint>

namespace ps4speaker
{
    constexpr uint32_t kRate = 48000, kBlock = 256;
    constexpr uint32_t kToneBlocks = 48, kGapBlocks = 48;
    constexpr uint32_t kBlocks = 2 * kToneBlocks + kGapBlocks + 2;
    // Two quiet 256ms tones with a 256ms gap. No guest PCM is consumed.
    inline std::array<int16_t, kBlock> Tone(uint32_t block)
    {
        std::array<int16_t, kBlock> pcm{};
        const bool second = block >= kToneBlocks + kGapBlocks;
        if (second) block -= kToneBlocks + kGapBlocks;
        if (block >= kToneBlocks) return pcm;
        for (uint32_t i = 0; i < kBlock; ++i)
        {
            const uint32_t sample = block * kBlock + i;
            const uint32_t remaining = kToneBlocks * kBlock - 1 - sample;
            const uint32_t edge = sample < remaining ? sample : remaining;
            const double fade = edge < 480 ? double(edge) / 480.0 : 1.0;
            pcm[i] = int16_t(2000.0 * fade * std::sin(
                6.283185307179586 * (second ? 880.0 : 660.0) * sample / kRate));
        }
        return pcm;
    }

    // Always initialize UserService before looking up a player. MAIN can open
    // as SYSTEM without initializing it: the old 00.24 probe missed this.
    // Backend reports every operation; retries are finite and worker-only.
    template<class Backend> void Run(Backend& io)
    {
        io.Initialize();
        int32_t user = -1;
        bool found = false;
        for (unsigned attempt = 0; attempt < 10; ++attempt)
        {
            if (io.User(user) && user >= 0 && user != 255) { found = true; break; }
            if (attempt != 9) io.Wait(250000);
        }
        if (!found) { io.NoUser(); return; }
        // Give the player time to notice the startup test. Never sleep on
        // MAIN output, input polling or the guest mixer thread.
        io.Wait(2000000);
        const int port = io.Open(user);
        if (port < 0) return;
        if (io.Volume(port) >= 0)
        {
            alignas(16) std::array<int16_t, kBlock> pcm{};
            io.Begin(port);
            for (uint32_t block = 0; block < kBlocks; ++block)
            {
                pcm = Tone(block);
                if (io.Output(port, pcm.data(), block) < 0) break;
            }
            io.Drain(port);
        }
        io.Close(port);
    }
}
