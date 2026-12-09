#include "../../runtime/ps4/reload_trace.h"
#include "../../runtime/ps4/reload_association.h"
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
}
