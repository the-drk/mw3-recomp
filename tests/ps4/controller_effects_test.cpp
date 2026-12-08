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
}
