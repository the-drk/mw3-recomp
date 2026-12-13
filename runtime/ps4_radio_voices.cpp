// MW3 campaign TU0 discovery: observe alias -> allocated source voice only.
// This does NOT classify radio, tap PCM, or change the game's main mix.
#include <ppc_recomp_shared.h>
#include "title.h"
#if defined(MW3_TITLE) && !defined(MW3_TITLE_MP) && defined(MW3_PS4_BOOT)
#include "guest.h"
#include "log.h"
#include "ps4/reload_trace.h"
#include "ps4/reload_association.h"
#include "ps4/reload_playback.h"
#include "ps4/weapon_audio.h"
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
    bool ReloadEnabled()
    {
        static const bool enabled = [] {
            const bool present = access("/data/mw3-ps4/trace-reload-voices", F_OK) == 0;
            LOGI("reload voices v2: marker trace-reload-voices present=%u; bounded all-channel/AK47 discovery, no speaker playback yet", present ? 1u : 0u);
            return present;
        }();
        return enabled;
    }
    std::atomic<unsigned> reloadVisits{};
    std::atomic<unsigned> exactReloadVisits{};
    std::array<std::atomic<unsigned>, 64> discoveryVisits{};
    std::atomic<unsigned> entryVisits{}, rejectedVisits{};
    struct ReloadStart
    {
        bool active = false;
        char alias[129]{};
        uint32_t channel = 0;
        bool shot = false;
    };
    thread_local ReloadStart reloadStart;
    struct ReloadScope
    {
        ReloadStart previous;
        ReloadScope() : previous(reloadStart) { reloadStart = {}; }
        ~ReloadScope() { reloadStart = previous; }
    };
}

GUEST_HOOK(82324A08)
{
    // Original reads startParams[0] as snd_alias*, then alias+60 flags.
    // It writes the allocated engine slot through r4 and creates/stores the
    // source voice in the table at 83D1ABD4 + 4*slot (see 82323578).
    const bool radio = Enabled(), reload = ReloadEnabled();
    const bool playback = ps4reload::playback.enabled.load();
    const bool weaponAudio = ps4weapon::Enabled();
    if (!radio && !reload && !playback && !weaponAudio) { GUEST_ORIG(82324A08)(ctx, base); return; }
    ReloadScope scope; // nested starts must not inherit an outer reload label
    const uint32_t params = ctx.r3.u32, outputSlot = ctx.r4.u32;
    if (reload && entryVisits.fetch_add(1, std::memory_order_relaxed) < 8)
        LOGI("reload voices v2: hook entry params=%08X outputSlot=%08X stack=%08X", unsigned(params), unsigned(outputSlot), unsigned(ctx.r1.u32));
    if (!Range(params, 68) || !Range(outputSlot, 4))
    {
        if (reload && rejectedVisits.fetch_add(1, std::memory_order_relaxed) < 8)
            LOGI("reload voices v2: rejected params/slot address; params=%08X outputSlot=%08X", unsigned(params), unsigned(outputSlot));
        GUEST_ORIG(82324A08)(ctx, base); return;
    }
    const uint32_t alias = Word(params);
    if (!Range(alias, 112))
    {
        if (reload && rejectedVisits.fetch_add(1, std::memory_order_relaxed) < 8)
            LOGI("reload voices v2: rejected alias address=%08X params=%08X", unsigned(alias), unsigned(params));
        GUEST_ORIG(82324A08)(ctx, base); return;
    }
    const uint32_t flags = Word(alias + 60);
    const uint32_t channel = (flags >> 9) & 63;
    // Playback-only fast path: no discovery counters, channel-name reads,
    // descriptor dumps or completed-start logs. Never budget playback labels.
    if (!radio && !reload)
    {
        if (channel == 24 || weaponAudio)
        {
            Text(Word(alias), reloadStart.alias, sizeof reloadStart.alias);
            reloadStart.channel = channel;
            reloadStart.active = ps4reload::Stage(channel, reloadStart.alias) != 0;
            reloadStart.shot = weaponAudio && ps4weapon::Candidate(channel, reloadStart.alias);
        }
        GUEST_ORIG(82324A08)(ctx, base);
        return;
    }
    char channelName[65]{};
    Text(0x8425D850u + channel * 84, channelName, sizeof channelName);
    // Dialogue candidates only, NOT a radio classifier. Separate per-channel
    // budgets keep UI/local sounds from exhausting voice/mission samples.
    const bool candidate = std::strstr(channelName, "voice") ||
        std::strstr(channelName, "mission") || std::strstr(channelName, "critical") ||
        std::strstr(channelName, "announcer") || std::strcmp(channelName, "local") == 0;
    // Copy before original runs; no guest pointers escape this call.
    char aliasName[129]{};
    Text(Word(alias), aliasName, sizeof aliasName);
    reloadStart.shot = weaponAudio && ps4weapon::Candidate(channel, aliasName);
    // Independent channel budgets expose names even if every heuristic fails.
    // Weapon matches retain a separate budget so menu/ambience cannot use it.
    const unsigned discovery = reload ? discoveryVisits[channel].fetch_add(1, std::memory_order_relaxed) : 8;
    if (discovery < 8)
        LOGI("reload voices v2: discovery channel=%u/%s sample=%u alias=%s aliasPtr=%08X namePtr=%08X flags=%08X",
            channel, channelName, discovery + 1, aliasName, unsigned(alias), unsigned(Word(alias)), unsigned(flags));
    const bool exactReload = reload && ps4reload::Stage(channel, aliasName) != 0;
    const unsigned exactVisit = exactReload ? exactReloadVisits.fetch_add(1, std::memory_order_relaxed) : 96;
    const bool reloadCandidate = reload && ps4reload::WeaponCandidate(aliasName);
    const unsigned reloadVisit = reloadCandidate ? reloadVisits.fetch_add(1, std::memory_order_relaxed) : 96;
    const unsigned visit = radio && candidate ? visits[channel].fetch_add(1, std::memory_order_relaxed) : 64;
    if (playback && ps4reload::Stage(channel, aliasName))
    {
        reloadStart.active = true;
        std::memcpy(reloadStart.alias, aliasName, sizeof aliasName);
        reloadStart.channel = channel;
    }
    if (visit >= 64 && reloadVisit >= 96 && discovery >= 8 && exactVisit >= 96) { GUEST_ORIG(82324A08)(ctx, base); return; }
    if (reloadVisit < 96 || discovery < 8 || exactVisit < 96)
    {
        reloadStart.active = true;
        std::memcpy(reloadStart.alias, aliasName, sizeof aliasName);
        reloadStart.channel = channel;
        LOGI("reload voices v2: start weaponMatch=%u channel=%u/%s alias=%s flags=%08X params=%08X",
            reloadVisit < 96 ? 1u : 0u, channel, channelName, aliasName, unsigned(flags), unsigned(params));
    }
    const uint32_t pitch = Word(params + 40), volume = Word(params + 48);
    GUEST_ORIG(82324A08)(ctx, base);
    const uint32_t slot = Word(outputSlot);
    const uint32_t source = slot < 60 ? Word(0x83D1ABD4u + slot * 4) : 0;
    if (reloadVisit < 96 || discovery < 8 || exactVisit < 96)
        LOGI("reload voices v1: completed alias=%s slot=%d source=%08X return=%08X; no audio diverted",
            aliasName, int32_t(slot), unsigned(source), unsigned(ctx.r3.u32));
    if (visit < 64) LOGI("radio voices v1: channel=%u/%s sample=%u alias=%s aliasPtr=%08X slot=%d source=%08X pitchBits=%08X volumeBits=%08X return=%08X",
        channel, channelName, visit + 1, aliasName, unsigned(alias), int32_t(slot),
        unsigned(source), unsigned(pitch), unsigned(volume), unsigned(ctx.r3.u32));
    if (visit == 63) LOGI("radio voices v1: channel=%u trace budget exhausted; restart for another section", channel);
}

GUEST_HOOK(82469548)
{
    // Called synchronously from the original start path. Copy scalar buffer
    // fields while owned by that call; never retain a pointer or read PCM.
    const bool observe = reloadStart.active;
    const uint32_t source = ctx.r3.u32, buffer = ctx.r4.u32;
    unsigned playbackToken = 0;
    unsigned shotToken = 0;
    if (ps4weapon::Enabled())
    {
        ps4weapon::shots.Stop(source);
        if (reloadStart.shot && Range(buffer, 88))
        {
            shotToken = ps4weapon::shots.Begin(source, Word(buffer), Word(buffer + 4), 1);
            static std::atomic<unsigned> reports{0};
            if (shotToken && reports.fetch_add(1, std::memory_order_relaxed) < 12)
                LOGI("weapon audio: selected player shot source=%08X token=%u; MAIN-only presence processing", source, shotToken);
        }
    }
    if (ps4reload::playback.enabled.load())
    {
        // Every submission invalidates an earlier selection on this source,
        // including gunfire, unlabelled starts and streaming submissions.
        ps4reload::playback.Stop(source);
        const unsigned stage = observe ? ps4reload::Stage(reloadStart.channel, reloadStart.alias) : 0;
        if (stage && Range(buffer, 88))
        {
            playbackToken = ps4reload::playback.Begin(source, Word(buffer), Word(buffer + 4), stage);
            if (playbackToken && playbackToken <= 8)
                LOGI("reload speaker v2: submitted stage=%u token=%u source=%08X", stage, playbackToken, unsigned(source));
        }
    }
    if (observe && ReloadEnabled() && Range(source, 80) && Range(buffer, 88))
    {
        // 82324CDC copies 88 bytes from loaded sound+4. Field names remain
        // provisional except the observed address/size pair; no PCM read here.
        LOGI("reload voices v3: native submit alias=%s source=%08X xaudio=%08X w00=%08X w04=%08X w08=%08X w0C=%08X w10=%08X w14=%08X w18=%08X w1C=%08X w20=%08X",
            reloadStart.alias, unsigned(source), unsigned(Word(source + 76)),
            unsigned(Word(buffer)), Word(buffer + 4), unsigned(Word(buffer + 8)),
            Word(buffer + 12), Word(buffer + 16), Word(buffer + 20), Word(buffer + 24),
            Word(buffer + 28), unsigned(Word(buffer + 32)));
        const unsigned stage = ps4reload::Stage(reloadStart.channel, reloadStart.alias);
        if (stage)
        {
            const bool noted = ps4reload::associations.Note(Word(buffer), Word(buffer + 4), source, stage);
            LOGI("reload voices v3: association stage=%u recorded=%u; address/size hypothesis only, no routing", stage, noted ? 1u : 0u);
        }
    }
    GUEST_ORIG(82469548)(ctx, base);
    if (int32_t(ctx.r3.u32) < 0) ps4reload::playback.Cancel(playbackToken);
    if (int32_t(ctx.r3.u32) < 0) ps4weapon::shots.Cancel(shotToken);
    if (observe && ReloadEnabled()) LOGI("reload voices v1: submit return=%08X", unsigned(ctx.r3.u32));
}

GUEST_HOOK(82469368)
{
    if (ps4weapon::Enabled()) ps4weapon::shots.Stop(ctx.r3.u32);
    if (ps4reload::playback.enabled.load()) ps4reload::playback.Stop(ctx.r3.u32);
    GUEST_ORIG(82469368)(ctx, base);
}

GUEST_HOOK(82469648)
{
    if (ps4weapon::Enabled()) ps4weapon::shots.Stop(ctx.r3.u32);
    // Stop/pause path: fail closed, do not resume copied audio automatically.
    if (ps4reload::playback.enabled.load()) ps4reload::playback.Stop(ctx.r3.u32);
    GUEST_ORIG(82469648)(ctx, base);
}

GUEST_HOOK(82470E78)
{
    // Source creation consumes/copies the first 56 bytes of its r4 descriptor.
    // Observe only inside a labelled sound start, before original consumes it.
    const uint32_t descriptor = ctx.r4.u32;
    if (ReloadEnabled() && reloadStart.active && ps4reload::Stage(reloadStart.channel, reloadStart.alias) && Range(descriptor, 56))
        LOGI("reload voices v3: creation alias=%s w00=%08X w04=%08X w08=%08X w0C=%08X w10=%08X w14=%08X w18=%08X w1C=%08X w20=%08X w24=%08X w28=%08X w2C=%08X w30=%08X w34=%08X",
            reloadStart.alias, Word(descriptor), Word(descriptor + 4), Word(descriptor + 8), Word(descriptor + 12),
            Word(descriptor + 16), Word(descriptor + 20), Word(descriptor + 24), Word(descriptor + 28),
            Word(descriptor + 32), Word(descriptor + 36), Word(descriptor + 40), Word(descriptor + 44),
            Word(descriptor + 48), Word(descriptor + 52));
    GUEST_ORIG(82470E78)(ctx, base);
}
#endif
