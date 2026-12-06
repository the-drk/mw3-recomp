// A bounded, headless run of actual MW3 guest code, not an asset-free probe.
#include "run.h"
#include "platform.h"
#include "ps4_kit_diag.h"
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdint>

extern "C" uint64_t sceKernelGetProcessTime(void);
extern "C" int sceKernelUsleep(unsigned int);

PS4_DIAG_DATA_DIR("/data/mw3-ps4");
namespace
{
    void Deadline(void*)
    {
        const uint64_t start = sceKernelGetProcessTime();
        // POSIX sleep may return early (including during crash handling).
        // Check elapsed time rather than claiming any wakeup is the deadline.
        while (sceKernelGetProcessTime() - start < 60000000ull)
            sceKernelUsleep(100000);
        // Avoid waiting on guest/runtime logging locks when it is hung.
        ps4_boot_trace("MW3 headless boot: 60-second hard deadline reached");
        _exit(2);
    }
}
int main()
{
    mkdir("/data/mw3-ps4", 0777);
    if (chdir("/data/mw3-ps4") != 0) return 1;
    setenv("MW2_LOG_FILE", "/data/mw3-ps4/mw3-boot.log", 1);
    setenv("MW2_NETWORK", "none", 1);
    setenv("MW2_RUN_SECONDS", "20", 1);
    ps4_boot_trace("MW3 headless boot: experimental, no graphics/audio/controller output");
    if (!platform::StartThread(Deadline, nullptr, 2 * 1024 * 1024, "mw3-boot-timer")) return 1;
    char app[] = "mw3_ps4_boot";
    char xex[] = "/data/mw3-ps4/game/default.xex";
    char game[] = "/data/mw3-ps4/game";
    char* argv[] = {app, xex, game, nullptr};
    return mw2::Run(3, argv);
}
