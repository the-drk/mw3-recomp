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
        unsigned token = 0;
        uint64_t created = 0;
    };
    struct Chunk
    {
        unsigned token = 0, samples = 0, rate = 44100;
        uint64_t time = 0;
        std::array<int16_t, 512> pcm{};
    };
    class Playback
    {
        std::array<Ticket, 96> tickets{};
        unsigned serial = 0;
        mutable std::mutex ticketLock;
        std::array<Chunk, 24> queue{};
        std::mutex lock;
        unsigned read = 0, write = 0, held = 0;
    public:
        std::atomic<bool> enabled{false}, ready{false};
        std::atomic<unsigned> drops{0};
        void Stop(uint32_t source)
        {
            std::lock_guard guard(ticketLock);
            for (unsigned i = 0; i < tickets.size(); ++i)
            {
                auto& t = tickets[i];
                if (t.active.load(std::memory_order_acquire) && t.source == source)
                    t.active.store(false, std::memory_order_release);
            }
        }
        unsigned Begin(uint32_t source, uint32_t address, uint32_t bytes, unsigned stage)
        {
            if (!ready.load() || !stage || stage > 4 || address < 0xA0000000u || address >= 0xE0000000u ||
                !bytes || bytes > 1048576 || bytes % 2048 || bytes > 0x20000000u - (address & 0x1FFFFFFFu)) return 0;
            std::unique_lock guard(ticketLock, std::try_to_lock);
            if (!guard.owns_lock() || serial == UINT32_MAX) return 0;
            const uint64_t now = NowMs();
            const unsigned token = serial + 1;
            auto& t = tickets[serial % tickets.size()];
            if (t.active.load() && now - t.created < 1500) return 0;
            serial = token;
            t.active.store(false);
            t.claimed.store(false);
            t.token = token;
            t.source = source; t.physical = address & 0x1FFFFFFFu;
            t.bytes = bytes; t.stage = stage; t.created = NowMs();
            t.active.store(true, std::memory_order_release);
            return token;
        }
        void Cancel(unsigned token)
        {
            if (!token) return;
            std::lock_guard guard(ticketLock);
            auto& t = tickets[(token - 1) % tickets.size()];
            if (t.token == token) t.active.store(false);
        }
        bool Valid(unsigned token) const
        {
            if (!token) return false;
            std::unique_lock guard(ticketLock, std::try_to_lock);
            if (!guard.owns_lock()) return false;
            const auto& t = tickets[(token - 1) % tickets.size()];
            return t.token == token && t.active.load() && NowMs() - t.created < 1500;
        }
        unsigned Claim(uint32_t physical, uint32_t packets)
        {
            if (!ready.load()) return 0;
            std::unique_lock guard(ticketLock, std::try_to_lock);
            if (!guard.owns_lock() || packets > 512) return 0;
            // Ambiguous live submissions fail closed. Claim only once per start.
            unsigned found = 0;
            const uint64_t now = NowMs();
            const unsigned used = serial < tickets.size() ? serial : tickets.size();
            for (unsigned i = 0; i < used; ++i)
                if (tickets[i].active.load(std::memory_order_acquire) && tickets[i].physical == physical && tickets[i].bytes == packets * 2048 &&
                    now - tickets[i].created < 500)
                { if (found) return 0; found = i + 1; }
            if (!found || tickets[found - 1].claimed.exchange(true)) return 0;
            return tickets[found - 1].token;
        }
        void Push(unsigned token, const uint8_t* bigEndian, unsigned bytes, unsigned rate = 44100, unsigned channels = 1)
        {
            if (rate != 24000 && rate != 32000 && rate != 44100 && rate != 48000) return;
            if (channels != 1 && channels != 2) return;
            if (!ready.load() || !Valid(token) || !bytes || bytes > 1024 * channels || bytes % (2 * channels)) return;
            std::unique_lock guard(lock, std::try_to_lock);
            if (!guard.owns_lock() || held == queue.size()) { ++drops; return; }
            auto& c = queue[write]; c.token = token; c.samples = bytes / (2 * channels); c.time = NowMs();
            c.rate = rate;
            for (unsigned i = 0; i < c.samples; ++i)
            {
                const unsigned at = i * 2 * channels;
                const int left = int16_t(uint16_t(bigEndian[at]) << 8 | bigEndian[at + 1]);
                const int right = channels == 2 ? int16_t(uint16_t(bigEndian[at + 2]) << 8 | bigEndian[at + 3]) : left;
                c.pcm[i] = int16_t((left + right) / 2);
            }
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
