// Discovery only: no guessed radio classification and no audio diversion.
#include <ppc_recomp_shared.h>
#include "title.h"
#if defined(MW3_TITLE) && !defined(MW3_TITLE_MP) && defined(MW3_PS4_BOOT)
#include "guest.h"
#include "log.h"
#include <atomic>
#include <unistd.h>

GUEST_HOOK(8244DDD0)
{
    GUEST_ORIG(8244DDD0)(ctx, base);
    static const bool enabled = access("/data/mw3-ps4/trace-radio-channels", F_OK) == 0;
    static std::atomic<unsigned> dumps{0};
    if (!enabled || dumps.fetch_add(1, std::memory_order_relaxed) >= 4) return;
    // Derived from loader stores: snd base 84253298, count +BBC0,
    // channel definitions +A5B8, 84 bytes each, first 64 bytes name.
    const uint32_t count = *GuestPtr<be32>(0x8425EE58u);
    if (count > 64) { LOGW("radio trace: invalid channel count %u", count); return; }
    for (uint32_t i = 0; i < count; ++i)
    {
        char name[65]{};
        const auto* source = GuestPtr<uint8_t>(0x8425D850u + i * 84);
        for (unsigned j = 0; j < 64 && source[j]; ++j)
            name[j] = source[j] >= 32 && source[j] <= 126 ? char(source[j]) : '?';
        LOGI("radio trace: entity channel %u name=%s", i, name);
    }
}
#endif
