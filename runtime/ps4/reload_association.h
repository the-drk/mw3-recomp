#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace ps4reload
{
    // Discovery only. Immutable scalar submissions, no guest pointers retained
    // for dereferencing. No eviction/reuse: cannot mistake a rewritten record
    // for one previously observed by the decoder. Not a voice-lifetime tracker.
    inline unsigned Stage(unsigned channel, const char* name)
    {
        if (channel != 24) return 0;
        constexpr const char* names[] = {"weap_ak47_lift_plr", "weap_ak47_clipout_plr",
            "weap_ak47_clipin_plr", "weap_ak47_chamber_plr"};
        for (unsigned i = 0; i < 4; ++i)
        {
            unsigned j = 0;
            while (names[i][j] && name[j] && names[i][j] == name[j]) ++j;
            if (!names[i][j] && !name[j]) return i + 1;
        }
        return 0;
    }
    struct Association
    {
        std::atomic<bool> ready{false}, reported{false};
        uint32_t address = 0, bytes = 0, source = 0;
        unsigned stage = 0;
    };
    class Associations
    {
        std::array<Association, 96> records{};
        std::atomic<unsigned> count{0};
    public:
        bool Note(uint32_t address, uint32_t bytes, uint32_t source, unsigned stage)
        {
            if (!stage || stage > 4 || address < 0xA0000000u || address >= 0xE0000000u ||
                !bytes || bytes > 1024 * 1024 || (bytes % 2048) ||
                bytes > 0x20000000u - (address & 0x1FFFFFFFu)) return false;
            unsigned index = count.load(std::memory_order_relaxed);
            do { if (index >= records.size()) return false; }
            while (!count.compare_exchange_weak(index, index + 1, std::memory_order_relaxed));
            auto& r = records[index];
            r.address = address & 0x1FFFFFFFu; r.bytes = bytes;
            r.source = source; r.stage = stage;
            r.ready.store(true, std::memory_order_release);
            return true;
        }
        template<class Report> void Match(uint32_t physical, uint32_t packets, Report report)
        {
            // Exact base/extent only; never guess from overlapping memory.
            if (!packets || packets > 512) return;
            const unsigned used = count.load(std::memory_order_relaxed);
            for (unsigned i = 0; i < used; ++i)
            {
                auto& r = records[i];
                if (r.ready.load(std::memory_order_acquire) && r.address == physical &&
                    r.bytes == packets * 2048 && !r.reported.exchange(true, std::memory_order_relaxed))
                    report(r);
            }
        }
    };
    inline Associations associations;
}
