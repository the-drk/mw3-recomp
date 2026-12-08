#include "../../runtime/ps4/draw_profile.h"
#include <cassert>

int main()
{
    ps4draw::Selection selection;
    for (unsigned frame = 0; frame < 128; ++frame)
    {
        unsigned selected = 0;
        for (unsigned draw = 0; draw < 640; ++draw) selected += selection.Next(frame);
        assert(selected == 10);
    }
    { ps4draw::Draw off(false); off.Enter(ps4draw::Textures); }
    assert(ps4draw::samples[ps4draw::Textures].load() == 0);
    { ps4draw::Draw on(true); on.Enter(ps4draw::Targets); on.Enter(ps4draw::Textures); }
    assert(ps4draw::samples[ps4draw::Setup].load() == 1);
    assert(ps4draw::samples[ps4draw::Targets].load() == 1);
    assert(ps4draw::samples[ps4draw::Textures].load() == 1);
    // Early-return scope still publishes its active section.
    [] { ps4draw::Draw on(true); on.Enter(ps4draw::Constants); return; }();
    assert(ps4draw::samples[ps4draw::Constants].load() == 1);
}
