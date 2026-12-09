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
}
