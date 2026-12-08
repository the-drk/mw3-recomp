// MW3 campaign TU0: the HUD's own clamped health fraction, called by the
// injured/critical HUD and blood-overlay paths. Observe only; keep its return
// value/register side effects untouched. No sampling guest memory on pad thread.
#include <ppc_recomp_shared.h>
#include "title.h"
#if defined(MW3_TITLE) && !defined(MW3_TITLE_MP) && defined(MW3_PS4_BOOT)
#include "ps4/controller_effects.h"
#include "log.h"
#include <cmath>

GUEST_HOOK(820E96C0)
{
    // Callers form cg = 0x8253C1F8 + localClient * 0x387A0, then
    // pass cg + 0x15AF0. Only observe player one's predicted playerState.
    const bool local = ctx.r3.u32 == 0x82551CE8u;
    GUEST_ORIG(820E96C0)(ctx, base);
    if (!local) return;
    const double fraction = ctx.f1.f64;
    if (!std::isfinite(fraction) || fraction < 0.0 || fraction > 1.0) return;
    ps4effects::NoteHealth(uint32_t(fraction * 1000.0 + 0.5));
    static std::atomic<bool> logged{false};
    if (!logged.exchange(true, std::memory_order_relaxed))
    {
        LOGI("ps4 input: local HUD health light source active");
    }
}
#endif
