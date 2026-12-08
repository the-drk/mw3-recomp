#pragma once
#include <atomic>
#include <cstdint>
#include <string_view>

namespace ps4effects
{
    struct Color
    {
        uint8_t r, g, b;
        constexpr bool operator==(const Color&) const = default;
    };
    // First implementation: authored mission atmosphere, not screen readback
    // or guessed health. Conservative brightness; unknown missions use blue.
    constexpr Color MissionColor(std::string_view mission)
    {
        if (mission == "sp_ny_manhattan") return {48, 34, 16};
        if (mission == "sp_ny_harbor") return {12, 40, 56};
        if (mission == "sp_intro") return {30, 20, 44};
        if (mission == "sp_paris" || mission == "sp_paris_ac130") return {20, 44, 32};
        return {16, 28, 48};
    }
    constexpr uint32_t Pack(Color c) { return (uint32_t(c.r) << 16) | (uint32_t(c.g) << 8) | c.b; }
    constexpr Color Unpack(uint32_t c) { return {uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c)}; }
    constexpr Color Step(Color from, Color to)
    {
        const auto channel = [](uint8_t a, uint8_t b) -> uint8_t {
            return a < b ? a + 1 : a > b ? a - 1 : a;
        };
        return {channel(from.r, to.r), channel(from.g, to.g), channel(from.b, to.b)};
    }
    inline std::atomic<uint32_t> target{Pack(MissionColor(""))};
    inline void NoteMission(std::string_view name)
    {
        target.store(Pack(MissionColor(name)), std::memory_order_relaxed);
    }
}
