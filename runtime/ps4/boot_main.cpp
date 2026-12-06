// A bounded, headless run of actual MW3 guest code, not an asset-free probe.
#include "run.h"
#include "platform.h"
#include "ps4_kit_diag.h"
#include "ps4/exit_ps4.h"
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
    void Deadline(void*)
    {
        const uint64_t start = sceKernelGetProcessTime();
        uint64_t nextTrace = 5000000;
        // POSIX sleep may return early (including during crash handling).
        // Check elapsed time rather than claiming any wakeup is the deadline.
        while (sceKernelGetProcessTime() - start < 60000000ull)
        {
            sceKernelUsleep(100000);
            const uint64_t elapsed = sceKernelGetProcessTime() - start;
            if (elapsed >= nextTrace)
            {
                char trace[96];
                std::snprintf(trace, sizeof trace, "MW3 watchdog alive: %llu seconds",
                              (unsigned long long)(elapsed / 1000000));
                ps4_boot_trace(trace);
                nextTrace = elapsed + 5000000;
            }
        }
        // Avoid waiting on guest/runtime logging locks when it is hung.
        ps4_boot_trace("MW3 headless boot: 60-second hard deadline reached");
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
    setenv("MW2_RUN_SECONDS", "20", 1);
    ps4_boot_trace("MW3 headless boot: experimental, no graphics/audio/controller output");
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
