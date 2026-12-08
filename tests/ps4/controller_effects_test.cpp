#include "../../runtime/ps4/controller_effects.h"
#include <cassert>
int main()
{
    using namespace ps4effects;
    static_assert(MissionColor("unknown") == MissionColor(""));
    static_assert(!(MissionColor("sp_ny_harbor") == MissionColor("sp_ny_manhattan")));
    static_assert(Unpack(Pack(Color{1, 2, 255})) == Color{1, 2, 255});
    Color c{0, 255, 20}, end{56, 12, 20};
    for (int i = 0; i < 256; ++i) c = Step(c, end);
    assert(c == end);
    assert(Step(c, end) == end);
    NoteMission("sp_intro");
    assert(Unpack(target.load()) == MissionColor("sp_intro"));
    static_assert(HealthColor(1000) == Color{0, 52, 0});
    static_assert(HealthColor(550) == Color{64, 52, 0});
    static_assert(HealthColor(250) == Color{64, 0, 0});
    static_assert(HealthColor(0) == Color{64, 0, 0});
    static_assert(HealthColor(2000) == HealthColor(1000));
    for (uint32_t h = 1; h <= 1000; ++h)
    {
        assert(HealthColor(h).r <= HealthColor(h - 1).r);
        assert(HealthColor(h).g >= HealthColor(h - 1).g);
    }
    static_assert(!Fresh(0, 0));
    static_assert(Fresh((uint64_t(100) << 32) | 501, 1600));
    static_assert(!Fresh((uint64_t(100) << 32) | 501, 1601));
    static_assert(Fresh((uint64_t(0xfffffff0) << 32) | 1, 32));
    static_assert(Approach(Color{0, 52, 0}, Color{64, 0, 0}, 16) == Color{16, 36, 0});
    static_assert(Approach(Color{1, 51, 0}, Color{0, 52, 0}, 4) == Color{0, 52, 0});
    NoteHealth(550);
    assert(Desired(NowMs()) == HealthColor(550));
    NoteMission("sp_intro");
    assert(Desired(NowMs()) == MissionColor("sp_intro"));
}
