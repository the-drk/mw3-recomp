#include "../../runtime/ps4/weapon_audio.h"
#include <cassert>
#include <limits>

int main()
{
    assert(ps4weapon::Candidate(10, "weap_m4_fire_plr"));
    assert(ps4weapon::Candidate(10, "weap_spas12_shot_plr"));
    for (const char* name : {"weap_m4_fire_npc", "weap_m4_dry_fire_plr", "weap_m4_clipin_plr", "voice_fire_plr", "weap_m4_melee_plr"})
        assert(!ps4weapon::Candidate(10, name));
    assert(!ps4weapon::Candidate(24, "weap_m4_fire_plr"));
    assert(!ps4weapon::Candidate(23, "weap_m4_fire_plr"));
    ps4weapon::Punch punch;
    assert(punch.Process(0, 0) == 0);
    assert(punch.Process(0.25f, 0) > 0.25f);
    punch.Reset();
    const float left = punch.Process(0.25f, 0);
    assert(left == punch.Process(0.25f, 1));
    for (unsigned i = 0; i < 10000; ++i)
    {
        const float value = punch.Process(i % 2 ? -1.0f : 1.0f, i % 2);
        assert(std::isfinite(value) && std::abs(value) <= 1);
    }
    assert(punch.Process(std::numeric_limits<float>::quiet_NaN(), 0) == 0);
}
