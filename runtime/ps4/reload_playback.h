#pragma once
#include "reload_association.h"
#include <chrono>
#include <mutex>
#include <cstring>

namespace ps4reload
{
    inline uint64_t NowMs()
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    struct Ticket
    {
        std::atomic<bool> active{false}, claimed{false};
        uint32_t source = 0, physical = 0, bytes = 0;
        unsigned stage = 0;
        uint64_t created = 0;
    };
    struct Chunk
    {
        unsigned token = 0, samples = 0;
        uint64_t time = 0;
        std::array<int16_t, 512> pcm{};
    };
    class Playback
    {
        std::array<Ticket, 96> tickets{};
        std::atomic<unsigned> count{0};
        std::array<Chunk, 24> queue{};
        std::mutex lock;
        unsigned read = 0, write = 0, held = 0;
    public:
        std::atomic<bool> enabled{false}, ready{false};
        std::atomic<unsigned> drops{0};
        void Stop(uint32_t source)
        {
            for (auto& t : tickets)
                if (t.active.load(std::memory_order_acquire) && t.source == source)
                    t.active.store(false, std::memory_order_release);
        }
        unsigned Begin(uint32_t source, uint32_t address, uint32_t bytes, unsigned stage)
        {
            if (!ready.load() || !stage || stage > 4 || address < 0xA0000000u || address >= 0xE0000000u ||
                !bytes || bytes > 1048576 || bytes % 2048 || bytes > 0x20000000u - (address & 0x1FFFFFFFu)) return 0;
            unsigned i = count.load();
            do { if (i >= tickets.size()) return 0; } while (!count.compare_exchange_weak(i, i + 1));
            auto& t = tickets[i];
            t.source = source; t.physical = address & 0x1FFFFFFFu;
            t.bytes = bytes; t.stage = stage; t.created = NowMs();
            t.active.store(true, std::memory_order_release);
            return i + 1;
        }
        void Cancel(unsigned token) { if (token && token <= tickets.size()) tickets[token - 1].active.store(false); }
        bool Valid(unsigned token) const
        {
            return token && token <= tickets.size() && tickets[token - 1].active.load(std::memory_order_acquire) &&
                NowMs() - tickets[token - 1].created < 1500;
        }
        unsigned Claim(uint32_t physical, uint32_t packets)
        {
            if (!ready.load()) return 0;
            // Ambiguous live submissions fail closed. Claim only once per start.
            unsigned found = 0;
            for (unsigned i = 0; i < tickets.size(); ++i)
                if (Valid(i + 1) && tickets[i].physical == physical && tickets[i].bytes == packets * 2048 &&
                    NowMs() - tickets[i].created < 500)
                { if (found) return 0; found = i + 1; }
            if (!found || tickets[found - 1].claimed.exchange(true)) return 0;
            return found;
        }
        void Push(unsigned token, const uint8_t* bigEndian, unsigned bytes)
        {
            if (!ready.load() || !Valid(token) || !bytes || bytes > 1024 || bytes % 2) return;
            std::unique_lock guard(lock, std::try_to_lock);
            if (!guard.owns_lock() || held == queue.size()) { ++drops; return; }
            auto& c = queue[write]; c.token = token; c.samples = bytes / 2; c.time = NowMs();
            for (unsigned i = 0; i < c.samples; ++i)
                c.pcm[i] = int16_t(uint16_t(bigEndian[i * 2]) << 8 | bigEndian[i * 2 + 1]);
            write = (write + 1) % queue.size(); ++held;
        }
        bool Pop(Chunk& chunk)
        {
            std::unique_lock guard(lock, std::try_to_lock);
            if (!guard.owns_lock()) return false;
            while (held)
            {
                chunk = queue[read]; read = (read + 1) % queue.size(); --held;
                if (Valid(chunk.token) && NowMs() - chunk.time <= 80) return true;
                ++drops;
            }
            return false;
        }
    };
    inline Playback playback;
    void StartSpeaker();
}
