#include "../../runtime/ps4/reload_trace.h"
#include "../../runtime/ps4/reload_association.h"
#include "../../runtime/ps4/reload_playback.h"
#include <cassert>
#include <string>

int main()
{
    using ps4reload::Candidate;
    assert(Candidate("wpn_m4_reload_plr"));
    assert(Candidate("WPN_AK47_RELOAD_PLR"));
    assert(ps4reload::WeaponCandidate("weap_ak47_mag_release"));
    assert(ps4reload::WeaponCandidate("weap_AK_47_bolt"));
    assert(!ps4reload::WeaponCandidate("mission_voice"));
    assert(!ps4reload::WeaponCandidate(std::string(129, 'a') + "ak47"));
    assert(Candidate("wpn_m4_magout"));
    assert(Candidate("wpn_m4_magin"));
    assert(!Candidate(""));
    assert(!Candidate("wpn_m4_fire_plr"));
    assert(!Candidate("mission_voice"));
    assert(!Candidate(std::string(129, 'a') + "reload"));
    assert(ps4reload::Stage(24, "weap_ak47_clipin_plr") == 3);
    assert(ps4reload::Stage(42, "weap_ak47_clipin_plr") == 0);
    assert(ps4reload::Stage(24, "weap_ak47_fire_npc") == 0);
    for (const auto* weapon : {"mk14", "m4", "usp", "mp5", "spas12", "rpg"})
        assert(ps4reload::Stage(24, (std::string("weap_") + weapon + "_clipin_plr").c_str()) == 3);
    assert(ps4reload::Stage(24, "weap_spas12_shell_plr") == 4);
    for (const auto* excluded : {"weap_raise_plr", "weap_lower_plr", "weap_switch_plr", "weap_m4_fire_plr", "weap_reload_smg_clipin_npc"})
        assert(!ps4reload::Stage(24, excluded));
    assert(!ps4reload::Stage(23, "weap_m4_clipin_plr"));
    ps4reload::Associations associations;
    assert(!associations.Note(0, 2048, 1, 1));
    assert(!associations.Note(0xA0000800, 2049, 1, 1));
    assert(associations.Note(0xA45D1800, 16384, 2, 2));
    unsigned matches = 0;
    auto matched = [&](const ps4reload::Association& r) { ++matches; assert(r.stage == 2 && r.source == 2); };
    associations.Match(0x045D1800, 7, matched);
    assert(matches == 0);
    associations.Match(0x045D1800, 8, matched);
    associations.Match(0x045D1800, 8, matched);
    assert(matches == 1);
    for (unsigned i = 1; i < 96; ++i) assert(associations.Note(0xC45D1800, 16384, 2, 2));
    assert(!associations.Note(0xA45D1800, 16384, 2, 2));
    ps4reload::Playback playback;
    playback.ready.store(true);
    const unsigned token = playback.Begin(123, 0xA45D1800, 16384, 2);
    assert(token);
    assert(playback.Claim(0x045D1800, 7) == 0);
    assert(playback.Claim(0x045D1800, 8) == token);
    assert(playback.Claim(0x045D1800, 8) == 0);
    const uint8_t pcm[] = {0x12, 0x34, 0xFF, 0xFF};
    playback.Push(token, pcm, sizeof pcm);
    ps4reload::Chunk chunk;
    assert(playback.Pop(chunk) && chunk.samples == 2);
    assert(chunk.pcm[0] == 0x1234 && chunk.pcm[1] == -1);
    playback.Push(token, pcm, sizeof pcm);
    playback.Stop(123);
    assert(!playback.Valid(token));
    assert(!playback.Pop(chunk));
    auto a = playback.Begin(1, 0xA45D1800, 16384, 2);
    auto b = playback.Begin(2, 0xA45D1800, 16384, 2);
    assert(a && b && !playback.Claim(0x045D1800, 8));
    playback.Cancel(a); playback.Cancel(b);
    auto queued = playback.Begin(3, 0xA45D1800, 16384, 2);
    for (unsigned i = 0; i < 30; ++i) playback.Push(queued, pcm, sizeof pcm);
    unsigned popped = 0;
    while (playback.Pop(chunk)) ++popped;
    assert(popped == 24 && playback.drops.load() >= 6);
    playback.Cancel(queued);
    // Reuse beyond the old lifetime cap; stale cancellation must never cancel
    // a new generation occupying the same slot.
    for (unsigned i = 0; i < 300; ++i)
    {
        const auto next = playback.Begin(4, 0xA45D1800, 16384, 2);
        assert(next && playback.Valid(next));
        playback.Cancel(token);
        assert(playback.Valid(next));
        assert(playback.Claim(0x045D1800, 8) == next);
        for (unsigned rate : {24000u, 32000u, 44100u, 48000u})
        {
            playback.Push(next, pcm, sizeof pcm, rate, 2);
            assert(playback.Pop(chunk) && chunk.rate == rate && chunk.samples == 1);
            assert(chunk.pcm[0] == (0x1234 - 1) / 2);
        }
        playback.Cancel(next);
    }
    assert(!playback.Valid(token));
    // An old queued generation is discarded even after its slot is reused.
    ps4reload::Playback generations;
    generations.ready.store(true);
    const auto old = generations.Begin(7, 0xA45D1800, 16384, 1);
    generations.Push(old, pcm, sizeof pcm);
    generations.Cancel(old);
    for (unsigned i = 0; i < 95; ++i)
    {
        const auto t = generations.Begin(7, 0xA45D1800, 16384, 1);
        assert(t);
        generations.Cancel(t);
    }
    const auto reused = generations.Begin(7, 0xA45D1800, 16384, 1);
    assert(reused && reused != old && generations.Valid(reused));
    generations.Cancel(old);
    assert(generations.Valid(reused) && !generations.Pop(chunk));
}
