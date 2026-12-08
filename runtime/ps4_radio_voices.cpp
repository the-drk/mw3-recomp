// MW3 campaign TU0 discovery: observe alias -> allocated source voice only.
// This does NOT classify radio, tap PCM, or change the game's main mix.
#include <ppc_recomp_shared.h>
#include "title.h"
#if defined(MW3_TITLE) && !defined(MW3_TITLE_MP) && defined(MW3_PS4_BOOT)
#include "guest.h"
#include "log.h"
#include <array>
#include <atomic>
#include <cstring>
#include <unistd.h>

namespace
{
    // Arithmetic guards only, not a general guest mapping validator. Every
    // dynamic address below has already been dereferenced by the original
    // start routine; read it on that same thread, never on the pad worker.
    bool Range(uint32_t address, uint32_t size)
    {
        return address >= 0x82000000u && address < 0xE0000000u &&
               size <= 0xE0000000u - address;
    }
    uint32_t Word(uint32_t address)
    {
        uint32_t value;
        std::memcpy(&value, GuestPtr<uint8_t>(address), sizeof value);
        return __builtin_bswap32(value);
    }
    void Text(uint32_t address, char* destination, unsigned capacity)
    {
        destination[0] = 0;
        if (!Range(address, capacity)) return;
        const auto* source = GuestPtr<uint8_t>(address);
        for (unsigned i = 0; i + 1 < capacity; ++i)
        {
            const auto c = source[i];
            destination[i] = c >= 32 && c <= 126 ? char(c) : '?';
            destination[i + 1] = 0;
            if (!c) { destination[i] = 0; break; }
        }
    }
    bool Enabled()
    {
        static const bool enabled = [] {
            const bool present = access("/data/mw3-ps4/trace-radio-voices", F_OK) == 0;
            LOGI("radio voices v1: marker trace-radio-voices present=%u; observation only, no routing", present ? 1u : 0u);
            return present;
        }();
        return enabled;
    }
    std::array<std::atomic<unsigned>, 64> visits{};
}

GUEST_HOOK(82324A08)
{
    // Original reads startParams[0] as snd_alias*, then alias+60 flags.
    // It writes the allocated engine slot through r4 and creates/stores the
    // source voice in the table at 83D1ABD4 + 4*slot (see 82323578).
    if (!Enabled()) { GUEST_ORIG(82324A08)(ctx, base); return; }
    const uint32_t params = ctx.r3.u32, outputSlot = ctx.r4.u32;
    if (!Range(params, 68) || !Range(outputSlot, 4))
    { GUEST_ORIG(82324A08)(ctx, base); return; }
    const uint32_t alias = Word(params);
    if (!Range(alias, 112)) { GUEST_ORIG(82324A08)(ctx, base); return; }
    const uint32_t flags = Word(alias + 60);
    const uint32_t channel = (flags >> 9) & 63;
    char channelName[65]{};
    Text(0x8425D850u + channel * 84, channelName, sizeof channelName);
    // Dialogue candidates only, NOT a radio classifier. Separate per-channel
    // budgets keep UI/local sounds from exhausting voice/mission samples.
    const bool candidate = std::strstr(channelName, "voice") ||
        std::strstr(channelName, "mission") || std::strstr(channelName, "critical") ||
        std::strstr(channelName, "announcer") || std::strcmp(channelName, "local") == 0;
    const unsigned visit = candidate ? visits[channel].fetch_add(1, std::memory_order_relaxed) : 64;
    if (visit >= 64) { GUEST_ORIG(82324A08)(ctx, base); return; }
    // Copy before original runs; no guest pointers escape this call.
    char aliasName[129]{};
    Text(Word(alias), aliasName, sizeof aliasName);
    const uint32_t pitch = Word(params + 40), volume = Word(params + 48);
    GUEST_ORIG(82324A08)(ctx, base);
    const uint32_t slot = Word(outputSlot);
    const uint32_t source = slot < 60 ? Word(0x83D1ABD4u + slot * 4) : 0;
    LOGI("radio voices v1: channel=%u/%s sample=%u alias=%s aliasPtr=%08X slot=%d source=%08X pitchBits=%08X volumeBits=%08X return=%08X",
        channel, channelName, visit + 1, aliasName, unsigned(alias), int32_t(slot),
        unsigned(source), unsigned(pitch), unsigned(volume), unsigned(ctx.r3.u32));
    if (visit == 63) LOGI("radio voices v1: channel=%u trace budget exhausted; restart for another section", channel);
}
#endif
