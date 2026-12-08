#pragma once
#include <array>
#include <cmath>
#include <cstdint>

namespace ps4speaker
{
    constexpr uint32_t kRate = 48000, kBlock = 256, kBlocks = 48;
    // 256ms, 660Hz, -30dBFS, with 10ms fades. Synthetic diagnostic only.
    inline std::array<int16_t, kBlock> ProbeBlock(uint32_t block)
    {
        std::array<int16_t, kBlock> out{};
        if (block >= kBlocks) return out;
        for (uint32_t i = 0; i < kBlock; ++i)
        {
            const uint32_t s = block * kBlock + i;
            const uint32_t left = kBlocks * kBlock - 1 - s;
            const uint32_t edge = s < left ? s : left;
            const double fade = edge < 480 ? double(edge) / 480.0 : 1.0;
            out[i] = int16_t(1000.0 * fade * std::sin(6.283185307179586 * 660.0 * s / kRate));
        }
        return out;
    }
}
