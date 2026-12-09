#include "../../runtime/ps4/reload_trace.h"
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
}
