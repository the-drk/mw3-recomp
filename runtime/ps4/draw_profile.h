#pragma once
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>

namespace ps4draw
{
    enum Stage { Setup, Targets, BeginFrame, Indices, Constants, Pipeline, Textures, Record, Count };
    inline constexpr const char* names[Count] = {
        "setup", "targets", "begin_frame", "indices", "constants", "pipeline", "textures", "record"
    };
    inline std::atomic<uint64_t> nanos[Count]{}, samples[Count]{};

    // One whole draw in 64, with a rotating phase each frame. Never multiply
    // sampled durations into alleged total CPU/GPU time. Consumer thread only.
    class Selection
    {
        uint64_t frame = ~uint64_t(0), ordinal = 0;
    public:
        bool Next(uint64_t currentFrame)
        {
            if (frame != currentFrame) { frame = currentFrame; ordinal = 0; }
            return ((ordinal++ + currentFrame) & 63) == 0;
        }
    };

    class Draw
    {
        using Clock = std::chrono::steady_clock;
        bool enabled;
        Stage stage = Setup;
        Clock::time_point from{};
        void Finish()
        {
            const auto now = Clock::now();
            nanos[stage].fetch_add(uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(now - from).count()),
                                   std::memory_order_relaxed);
            samples[stage].fetch_add(1, std::memory_order_relaxed);
            from = now;
        }
    public:
        explicit Draw(bool on) : enabled(on) { if (enabled) from = Clock::now(); }
        void Enter(Stage next) { if (enabled) { Finish(); stage = next; } }
        ~Draw() { if (enabled) Finish(); }
    };
}
