// A bounded run of actual MW3 guest code, not an asset-free probe.
#include "run.h"
#include "platform.h"
#include "ps4_kit_diag.h"
#include "ps4/exit_ps4.h"
#include "ps4/boot_progress.h"
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdint>
#include <fcntl.h>

extern "C" uint64_t sceKernelGetProcessTime(void);
extern "C" int sceKernelUsleep(unsigned int);

PS4_DIAG_DATA_DIR("/data/mw3-ps4");
namespace
{
#ifdef MW3_PS4_RENDER
    constexpr unsigned kGuestSeconds = 1800;
    constexpr unsigned kWatchdogSeconds = 1860;
#else
    constexpr unsigned kGuestSeconds = 20;
    constexpr unsigned kWatchdogSeconds = 60;
#endif

    void Deadline(void*)
    {
        const uint64_t start = sceKernelGetProcessTime();
        uint64_t nextTrace = 5000000;
        // POSIX sleep may return early (including during crash handling).
        // Check elapsed time rather than claiming any wakeup is the deadline.
        while (sceKernelGetProcessTime() - start < uint64_t(kWatchdogSeconds) * 1000000)
        {
            sceKernelUsleep(100000);
            const uint64_t elapsed = sceKernelGetProcessTime() - start;
            if (elapsed >= nextTrace)
            {
                char trace[96];
                std::snprintf(trace, sizeof trace, "MW3 watchdog alive: %llu seconds",
                              (unsigned long long)(elapsed / 1000000));
                ps4_boot_trace(trace);
                char progress[512];
                std::snprintf(progress, sizeof progress,
                    "MW3 progress: opens=%llu ok=%llu reads_requested=%llu reads_completed=%llu bytes=%llu ring_started=%llu ring_completed=%llu dwords=%llu swaps=%llu vblanks=%llu",
                    (unsigned long long)bootprogress::opens.load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::openOk.load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::readRequests.load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::readsDone.load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::bytesRead.load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::ringStarted.load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::ringDone.load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::dwordsDone.load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::swaps.load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::vblanks.load(std::memory_order_relaxed));
                ps4_boot_trace(progress);
                nextTrace = elapsed + 5000000;
            }
        }
        // Avoid waiting on guest/runtime logging locks when it is hung.
        char trace[96];
        std::snprintf(trace, sizeof trace, "MW3 boot: %u-second hard deadline reached", kWatchdogSeconds);
        ps4_boot_trace(trace);
        ps4_kit_exit(2);
    }
}
int main()
{
    mkdir("/data/mw3-ps4", 0777);
    if (chdir("/data/mw3-ps4") != 0) return 1;
    const int log = open("/data/mw3-ps4/mw3-boot.log", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (log >= 0) close(log);
    setenv("MW2_LOG_FILE", "/data/mw3-ps4/mw3-boot.log", 1);
    setenv("MW2_NETWORK", "none", 1);
    char seconds[16];
    std::snprintf(seconds, sizeof seconds, "%u", kGuestSeconds);
    setenv("MW2_RUN_SECONDS", seconds, 1);
    char deadlines[128];
    std::snprintf(deadlines, sizeof deadlines, "MW3 boot limits: guest %u seconds, watchdog %u seconds",
                  kGuestSeconds, kWatchdogSeconds);
    ps4_boot_trace(deadlines);
#ifdef MW3_PS4_RENDER
    ps4_boot_trace("MW3 rendering boot: experimental RADV/VideoOut, native player-1 pad and stereo AudioOut");
#else
    ps4_boot_trace("MW3 headless boot: experimental, no graphics/audio/controller output");
#endif
    if (!platform::StartThread(Deadline, nullptr, 2 * 1024 * 1024, "mw3-boot-timer")) return 1;
    char app[] = "mw3_ps4_boot";
    char xex[] = "/data/mw3-ps4/game/default.xex";
    char game[] = "/data/mw3-ps4/game";
    char* argv[] = {app, xex, game, nullptr};
    const int result = mw2::Run(3, argv);
    char trace[96];
    std::snprintf(trace, sizeof trace, "MW3 runtime returned: code %d", result);
    ps4_boot_trace(trace);
    return result;
}
