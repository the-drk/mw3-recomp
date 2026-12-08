// Actual MW3 guest code: untimed rendering alpha, bounded headless probe.
#include "run.h"
#include "platform.h"
#include "ps4_kit_diag.h"
#include "ps4/exit_ps4.h"
#include "ps4/boot_progress.h"
#include "ps4/memory_policy.h"
#include "ps4/draw_profile.h"
#include "ps4_kit.h"
#include "stutters.h"
#ifdef MW3_PS4_RENDER
#include "gpu/vulkan/renderer.h"
#include "gpu/internal.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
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
    constexpr unsigned kGuestSeconds = 0;
    constexpr unsigned kWatchdogSeconds = 0;
#else
    constexpr unsigned kGuestSeconds = 20;
    constexpr unsigned kWatchdogSeconds = 60;
#endif

    void Deadline(void*)
    {
        const uint64_t start = sceKernelGetProcessTime();
        uint64_t nextTrace = 5000000;
#ifdef MW3_PS4_RENDER
        // Statistical occupancy, not exact durations: no per-draw clocks or
        // logging on the renderer hot path. Each window has about 50 samples.
        const char* stages[64]{};
        unsigned samples[64]{}, stageCount = 0;
#endif
        // POSIX sleep may return early (including during crash handling).
        // Check elapsed time rather than claiming any wakeup is the deadline.
        while (!kWatchdogSeconds || sceKernelGetProcessTime() - start < uint64_t(kWatchdogSeconds) * 1000000)
        {
            sceKernelUsleep(100000);
#ifdef MW3_PS4_RENDER
            const char* stage = gpu::detail::CurrentDrawStage();
            if (stage)
            {
                unsigned i = 0;
                while (i < stageCount && std::strcmp(stages[i], stage) != 0) ++i;
                if (i == stageCount && stageCount < 64) stages[stageCount++] = stage;
                if (i < stageCount) ++samples[i];
            }
#endif
            const uint64_t elapsed = sceKernelGetProcessTime() - start;
            if (elapsed >= nextTrace)
            {
                char trace[96];
                std::snprintf(trace, sizeof trace, "MW3 progress monitor alive: %llu seconds",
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
                // Reclaim empty overflow heaps and record live ownership. A
                // texture budget alone cannot describe CPU/driver heap growth.
                ps4_heap_trim();
                char heap[256];
                ps4rt_heap_report(heap, sizeof heap);
                int overflow = 0;
                const size_t used = ps4_heap_in_use_mib(&overflow);
                std::snprintf(progress, sizeof progress,
                    "MW3 memory: heap_live=%zu MiB overflow_heaps=%d; %s", used, overflow, heap);
                ps4_boot_trace(progress);
#ifdef MW3_PS4_RENDER
                uint64_t pipelineUs = 0, pipelineWaits = 0;
                vk::renderer::StoodForPipelines(pipelineUs, pipelineWaits);
                std::snprintf(progress, sizeof progress,
                    "MW3 perf cumulative us: shaders=%llu pipelines=%llu new_textures=%llu refreshed_textures=%llu gpu_waits=%llu queries=%llu ring=%llu pipeline_standing=%llu waits=%llu",
                    (unsigned long long)bootprogress::costUs[stutters::kShaders].load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::costUs[stutters::kPipelines].load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::costUs[stutters::kNewTextures].load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::costUs[stutters::kRefreshedTextures].load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::costUs[stutters::kGpuWaits].load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::costUs[stutters::kQueryReads].load(std::memory_order_relaxed),
                    (unsigned long long)bootprogress::costUs[stutters::kRingBatches].load(std::memory_order_relaxed),
                    (unsigned long long)pipelineUs, (unsigned long long)pipelineWaits);
                ps4_boot_trace(progress);
                unsigned top = 0, total = 0;
                for (unsigned i = 0; i < ps4draw::Count; ++i)
                {
                    const auto ns = ps4draw::nanos[i].exchange(0, std::memory_order_relaxed);
                    const auto count = ps4draw::samples[i].exchange(0, std::memory_order_relaxed);
                    if (!count) continue;
                    std::snprintf(progress, sizeof progress,
                        "MW3 draw CPU sample: stage=%s ns=%llu visits=%llu (1/64 draws, not total CPU/GPU time)",
                        ps4draw::names[i], (unsigned long long)ns, (unsigned long long)count);
                    ps4_boot_trace(progress);
                }
                for (unsigned i = 0; i < stageCount; ++i)
                {
                    total += samples[i];
                    if (samples[i] > samples[top]) top = i;
                }
                if (total)
                {
                    std::snprintf(progress, sizeof progress,
                        "MW3 stage samples: dominant=%s count=%u/%u (100ms sampling, not CPU/GPU time)",
                        stages[top], samples[top], total);
                    ps4_boot_trace(progress);
                    for (unsigned i = 0; i < stageCount; ++i) samples[i] = 0;
                }
#endif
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
    mkdir("/data/mw3-ps4/cache", 0777);
    // Detailed per-draw clocks are diagnostic-only. Normal gameplay keeps
    // the original coarse stage sampler without the extra per-draw stores.
    setenv("MW3_DRAW_PROFILE", access("/data/mw3-ps4/enable-draw-profile", F_OK) == 0 ? "1" : "0", 1);
    char memoryOption[16];
    std::snprintf(memoryOption, sizeof memoryOption, "%u", ps4memory::kTextureBudgetMiB);
    setenv("MW2_TEXTURE_BUDGET_MB", memoryOption, 1);
    std::snprintf(memoryOption, sizeof memoryOption, "%u", ps4memory::kArenaMiB);
    setenv("MW2_ARENA_MB", memoryOption, 1);
    // Sample live allocation sites for long-session OOM diagnosis (~3.5 MiB
    // profiler tables). The monitor emits a profile approximately every minute.
    ps4_kit_set_heap_profiler(1);
    setenv("MW2_PIPELINE_CACHE", "/data/mw3-ps4/cache/pipeline.vkcache", 1);
    setenv("MW2_SHADER_CACHE", "/data/mw3-ps4/cache/shaders.bin", 1);
    // Finish the known pipeline set before guest play, rather than contend
    // with the guest for compilation or meet unfinished warmup work at a draw.
    setenv("MW2_SHADER_PREWARM_ALL", "1", 1);
    ps4_boot_trace("MW3 performance test: untimed; recorded pipelines prewarmed before play; render FPS overlay");
#else
    ps4_boot_trace("MW3 headless boot: experimental, no graphics/audio/controller output");
#endif
    if (!platform::StartThread(Deadline, nullptr, 2 * 1024 * 1024, "mw3-progress")) return 1;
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
