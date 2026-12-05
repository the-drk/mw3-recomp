// Asset-free Orbis runtime probe. No intentional fatal crash; unexpected faults
// go back to ps4-kit's original handler. Results survive a later failure.
#include "platform.h"
#include "ps4/signal_context.h"
#include "ps4/write_watch_fault.h"
#include "guest_memory.h"
#include "ps4_kit_diag.h"
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <pthread.h>
#include <sched.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

PS4_DIAG_DATA_DIR("/data/mw3-ps4");
extern "C" void* memalign(size_t, size_t);
extern "C" int sceKernelDebugOutText(int, const char*);
extern "C" void* mw3_scePthreadSelf(void) __asm__("scePthreadSelf");
extern "C" int mw3_scePthreadGetprio(void*, int*) __asm__("scePthreadGetprio");
extern "C" char __text_start[], __eh_frame_start[];

namespace
{
    FILE* g_file = nullptr;
    int g_failures = 0;
    constexpr size_t kPage = 16384;
    struct Result
    {
        std::atomic<bool> done{false};
        uint32_t tid = 0;
        bool main = true, stack = false;
        int initial = -1, lower = -1, idle = -1;
    } g_worker;
    ps4signal::Action g_old[2];
    void* g_page = nullptr;
    volatile sig_atomic_t g_faults = 0, g_recovered = 0;
    uint64_t g_pc = 0, g_sp = 0, g_address = 0;
    std::atomic<uint32_t> g_watchFaults{0};
    static_assert(std::atomic<uint32_t>::is_always_lock_free);
    std::atomic<bool> g_stressDone{false}, g_testDone{false};
    uint64_t g_completed = 0;

    void Report(const char* fmt, ...)
    {
        char line[512];
        va_list args;
        va_start(args, fmt);
        vsnprintf(line, sizeof line, fmt, args);
        va_end(args);
        if (g_file) { fprintf(g_file, "%s\n", line); fflush(g_file); }
        sceKernelDebugOutText(0, line);
        sceKernelDebugOutText(0, "\n");
    }
    void Check(bool ok, const char* name)
    {
        Report("%s %s", ok ? "PASS" : "FAIL", name);
        if (!ok) ++g_failures;
    }
    int Priority()
    {
        int value = -1;
        return mw3_scePthreadGetprio(mw3_scePthreadSelf(), &value) ? -1 : value;
    }
    __attribute__((noinline)) bool TouchStack()
    {
        volatile unsigned char bytes[256 * 1024];
        for (size_t i = 0; i < sizeof bytes; i += kPage) bytes[i] = unsigned(i / kPage);
        for (size_t i = 0; i < sizeof bytes; i += kPage)
            if (bytes[i] != unsigned(i / kPage)) return false;
        return true;
    }
    void Worker(void*)
    {
        g_worker.tid = platform::ThreadId();
        g_worker.main = platform::IsMainThread();
        g_worker.stack = TouchStack();
        g_worker.initial = Priority();
        platform::LowerThreadPriority();
        g_worker.lower = Priority();
        platform::IdleThreadPriority();
        g_worker.idle = Priority();
        g_worker.done.store(true, std::memory_order_release);
    }
    void Fault(int signal, void* info, void* context)
    {
        if (ps4signal::HandleWriteWatch(signal, info))
        {
            g_watchFaults.fetch_add(1, std::memory_order_relaxed);
            return;
        }
        if (info && context && g_faults == 0 && ps4signal::Address(info) == reinterpret_cast<uintptr_t>(g_page))
        {
            g_address = ps4signal::Address(info);
            g_pc = ps4signal::Pc(context);
            g_sp = ps4signal::Sp(context);
            g_faults = 1;
            // Same operation already validated by guest-test, no allocation or
            // stdio in the handler. Returning retries the store, not skips it.
            if (mprotect(g_page, kPage, PROT_READ | PROT_WRITE) == 0)
            {
                g_recovered = 1;
                return;
            }
        }
        // Restore the kit handler; a synchronous fault retries into it.
        mw3_ps4_sigaction(signal, &g_old[signal == ps4signal::kBus], nullptr);
    }

    uint64_t Completed() { return UINT64_MAX; }
    uint64_t SimulatedCompleted() { return g_completed; }

    void Watchdog(void*)
    {
        for (int i = 0; i < 1500; ++i)
        {
            if (g_testDone.load(std::memory_order_acquire)) return;
            usleep(10000);
        }
        // No stdio lock: a fault loop may have interrupted its owner.
        static const char text[] = "FAIL runtime test watchdog timeout\n";
        if (g_file) write(fileno(g_file), text, sizeof text - 1);
        _exit(2);
    }

    void StressWriter(void*)
    {
        auto* base = guest::Base();
        for (uint32_t i = 0; i < 400; ++i)
        {
            const uint32_t window = i & 1 ? guest::kPhysicalBase : guest::kApertureBase;
            // No shadow reads during stress. Atomic stores avoid a C++ data
            // race when the final value is inspected after the worker ends.
            std::atomic_ref<uint32_t>(*reinterpret_cast<uint32_t*>(base + window + 32 * kPage)).store(i + 1);
            usleep(100);
        }
        g_stressDone.store(true, std::memory_order_release);
    }

    void ShadowAndStress(uint8_t* base)
    {
        Report("step: shadow serving with simulated GPU completion (no real GPU submissions)");
        constexpr uint32_t bankBytes = guest::kPhysicalEnd - guest::kPhysicalBase;
        auto* shadow = static_cast<uint8_t*>(memalign(kPage, bankBytes));
        Check(shadow != nullptr, "allocate 512 MiB shadow");
        if (shadow)
        {
            constexpr uint32_t offset = 16 * kPage;
            auto* low = static_cast<volatile uint8_t*>(base + guest::kPhysicalBase + offset);
            auto* high = static_cast<volatile uint8_t*>(base + guest::kApertureBase + offset);
            low[0] = 21;
            low[kPage] = 22;
            gpu::watch::Start(shadow, bankBytes);
            g_completed = 0;
            const bool served = gpu::watch::Serve(offset, 2 * kPage, 10, SimulatedCompleted, 10000);
            Check(served && shadow[offset] == 21 && shadow[offset + kPage] == 22,
                  "Serve copies both pages into shadow");
            if (served)
            {
                high[0] = 31;
                Check(shadow[offset] == 21, "guest write does not overwrite shadow");
                Check(!gpu::watch::Serve(offset, 2 * kPage, 11, SimulatedCompleted, 20000) && shadow[offset] == 21,
                      "in-flight submission prevents dirty shadow replacement");
                g_completed = 10;
                Check(gpu::watch::Serve(offset, 2 * kPage, 11, SimulatedCompleted, 30000) && shadow[offset] == 31,
                      "completed submission permits fresh shadow copy");
                high[kPage] = 32;
                Check(!gpu::watch::Serve(offset + kPage, 1, 12, SimulatedCompleted, 40000) && shadow[offset + kPage] == 22,
                      "second page retains its own in-flight submission");
                g_completed = 11;
                Check(gpu::watch::Serve(offset + kPage, 1, 12, SimulatedCompleted, 50000) && shadow[offset + kPage] == 32,
                      "second page refreshes after completion");
            }
            gpu::watch::Stop();
            free(shadow);
        }

        Report("step: concurrent alias writer and re-arm (400 iterations each)");
        gpu::watch::Start(nullptr, 0);
        g_stressDone.store(false);
        const bool started = platform::StartThread(StressWriter, nullptr, 2 * 1024 * 1024, "mw3-watch-write");
        Check(started, "start concurrent watch writer");
        if (started)
        {
            uint32_t armed = 0;
            for (uint32_t i = 0; i < 400; ++i)
            {
                armed += gpu::watch::Track(32 * kPage, kPage, Completed, 60000 + i) != 0;
                usleep(100);
            }
            for (int i = 0; i < 500 && !g_stressDone.load(std::memory_order_acquire); ++i) usleep(1000);
            const bool done = g_stressDone.load(std::memory_order_acquire);
            Check(done, "concurrent writer finishes without a fault loop");
            if (!done) { Report("FAIL unsafe to stop watch with writer active"); _exit(2); }
            Report("stress: %u of 400 Track calls armed (racing writes may refuse)", armed);
            auto& value = *reinterpret_cast<uint32_t*>(base + guest::kPhysicalBase + 32 * kPage);
            Check(std::atomic_ref<uint32_t>(value).load() == 400, "last concurrent write is visible through alias");
            const uint64_t stamp = gpu::watch::Track(32 * kPage, kPage, Completed, 70000);
            Check(stamp && gpu::watch::Unwritten(32 * kPage, kPage, stamp), "watch re-arms cleanly after writer exits");
        }
        gpu::watch::Stop();
    }

    void WriteWatch()
    {
        Report("step: real guest memory and GPU write-watch (16 KiB pages)");
        static_assert(gpu::watch::kPageBytes == kPage);
        uint8_t* base = guest::Initialise();
        Check(base != nullptr, "map guest memory for write-watch");
        if (!base) return;
        constexpr uint32_t offset = 8 * kPage;
        auto* low = static_cast<volatile uint8_t*>(base + guest::kPhysicalBase + offset);
        auto* high = static_cast<volatile uint8_t*>(base + guest::kApertureBase + offset);
        low[0] = 1;
        low[kPage] = 2;
        ps4signal::Action action{};
        action.handler = Fault;
        action.flags = ps4signal::kSiginfo | ps4signal::kOnStack;
        const bool segv = mw3_ps4_sigaction(ps4signal::kSegv, &action, &g_old[0]) == 0;
        const bool bus = mw3_ps4_sigaction(ps4signal::kBus, &action, &g_old[1]) == 0;
        Check(segv && bus, "install write-watch dispatch before kit crash handlers");
        if (segv && bus)
        {
            gpu::watch::Start(nullptr, 0); // tracking only; no extra 512 MiB shadow
            Check(gpu::watch::Enabled(), "enable real GPU write-watch");
            Check(!ps4signal::HandleWriteWatch(4, nullptr) &&
                  !gpu::watch::HandleFault(base + guest::kHeapBase), "reject unrelated signals and addresses");
            uint64_t stamp = gpu::watch::Track(offset, 2 * kPage, Completed, 1);
            Check(stamp && gpu::watch::Unwritten(offset, 2 * kPage, stamp), "arm two adjacent watch pages");
            if (stamp)
            {
                g_watchFaults = 0;
                low[0] = 3;
                Check(g_watchFaults == 1 && high[0] == 3, "low alias faults once and updates high alias");
                high[1] = 4;
                Check(g_watchFaults == 1 && low[1] == 4, "both aliases writable after recovery");
                Check(!gpu::watch::Unwritten(offset, kPage, stamp) &&
                      gpu::watch::Unwritten(offset + kPage, kPage, stamp), "only written 16 KiB page becomes dirty");
                uint32_t pages[2]{};
                Check(gpu::watch::WrittenSince(offset, 2 * kPage, stamp, pages, 2) == 1 && pages[0] == 0,
                      "WrittenSince identifies dirty page");
                const uint64_t old = stamp;
                stamp = gpu::watch::Track(offset, 2 * kPage, Completed, 2);
                Check(stamp > old && gpu::watch::Unwritten(offset, 2 * kPage, stamp) &&
                      !gpu::watch::Unwritten(offset, kPage, old), "re-arm advances dirty stamp");
                if (stamp)
                {
                    g_watchFaults = 0;
                    high[kPage - 1] = 5;
                    high[kPage] = 6;
                    Check(g_watchFaults == 2 && low[kPage - 1] == 5 && low[kPage] == 6,
                          "high alias writes across page boundary fault once per page");
                    stamp = gpu::watch::Track(offset, 2 * kPage, Completed, 3);
                    Check(stamp != 0, "re-arm before bulk write");
                    if (stamp)
                    {
                        g_watchFaults = 0;
                        gpu::watch::WillWrite(guest::kApertureBase + offset, 2 * kPage);
                        low[0] = 7;
                        high[kPage] = 8;
                        Check(g_watchFaults == 0 && !gpu::watch::Unwritten(offset, 2 * kPage, stamp),
                              "WillWrite through high alias dirties range without faults");
                    }
                    Check(gpu::watch::Track(offset, 2 * kPage, Completed, 4) != 0, "re-arm before Stop");
                }
            }
            gpu::watch::Stop();
            g_watchFaults = 0;
            low[0] = 9;
            high[kPage] = 10;
            Check(!gpu::watch::Enabled() && g_watchFaults == 0 && high[0] == 9 && low[kPage] == 10,
                  "Stop restores writable aliases and disables watch");
            Report("watch: %llu handled faults", (unsigned long long)gpu::watch::CostsSoFar().faults);
            ShadowAndStress(base);
        }
        if (segv) mw3_ps4_sigaction(ps4signal::kSegv, &g_old[0], nullptr);
        if (bus) mw3_ps4_sigaction(ps4signal::kBus, &g_old[1], nullptr);
    }
}

void mw3_ps4_memory_log(const char* fmt, ...)
{
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof text, fmt, args);
    va_end(args);
    Report("%s", text);
}

int main()
{
    mkdir("/data/mw3-ps4", 0777);
    g_file = fopen("/data/mw3-ps4/runtime-test.log", "w");
    Report("mw3 ps4 runtime test 4 (shadow and concurrent write-watch)");
    if (!platform::StartThread(Watchdog, nullptr, 2 * 1024 * 1024, "mw3-test-timer"))
    {
        Report("FAIL cannot start safety watchdog");
        return 1;
    }
    platform::Initialise();
    platform::SetThreadName("mw3-test-main");
    const uint32_t main = platform::ThreadId();
    Check(main != 0 && platform::IsMainThread(), "main thread identity");
    Check(!platform::StartThread(nullptr, nullptr, 0, nullptr), "reject null thread entry");
    Check(!platform::StartThread(Worker, nullptr, size_t(-1), "invalid"), "reject overflowing stack size");
    Report("step: detached worker with 2 MiB stack");
    const bool started = platform::StartThread(Worker, nullptr, 2 * 1024 * 1024, "mw3-test-worker");
    Check(started, "create detached runtime thread");
    // Sleeping lets strict-priority background work run; never spin on a
    // lower-priority worker. Static result storage also survives a timeout.
    for (int i = 0; started && i < 500 && !g_worker.done.load(std::memory_order_acquire); ++i) usleep(10000);
    const bool done = g_worker.done.load(std::memory_order_acquire);
    Check(done, "worker completes within 5 seconds");
    if (done)
    {
        Check(g_worker.tid != 0 && g_worker.tid != main && !g_worker.main, "worker has distinct non-main identity");
        Check(g_worker.stack, "touch and verify 256 KiB of worker stack");
        Report("priorities: initial %d, lower %d, idle %d", g_worker.initial, g_worker.lower, g_worker.idle);
        Check(g_worker.lower == 700 && g_worker.idle == 767, "Orbis background and idle priorities round-trip");
    }

    Report("step: controlled write fault and Orbis context");
    g_page = memalign(kPage, kPage);
    Check(g_page != nullptr, "allocate aligned fault-test page");
    if (g_page)
    {
        ps4signal::Action action{};
        action.handler = Fault;
        action.flags = ps4signal::kSiginfo | ps4signal::kOnStack;
        const bool segv = mw3_ps4_sigaction(ps4signal::kSegv, &action, &g_old[0]) == 0;
        const bool bus = mw3_ps4_sigaction(ps4signal::kBus, &action, &g_old[1]) == 0;
        Check(segv && bus, "install recoverable handlers preserving kit crash handlers");
        if (segv && bus)
        {
            const bool protectedPage = mprotect(g_page, kPage, PROT_READ) == 0;
            Check(protectedPage, "protect fault-test page");
            if (protectedPage)
            {
                *static_cast<volatile uint8_t*>(g_page) = 0x5A;
                Check(g_faults == 1 && g_recovered && *static_cast<volatile uint8_t*>(g_page) == 0x5A,
                      "fault recovers and retries the original store");
                Report("fault: address 0x%llx, pc 0x%llx, sp 0x%llx",
                       (unsigned long long)g_address, (unsigned long long)g_pc, (unsigned long long)g_sp);
                const uintptr_t stackHere = reinterpret_cast<uintptr_t>(&action);
                const uint64_t stackDistance = g_sp > stackHere ? g_sp - stackHere : stackHere - g_sp;
                Check(g_address == reinterpret_cast<uintptr_t>(g_page) &&
                      g_pc >= reinterpret_cast<uintptr_t>(__text_start) &&
                      g_pc < reinterpret_cast<uintptr_t>(__eh_frame_start) && stackDistance < 1024 * 1024,
                      "decode Orbis fault address, PC and SP");
            }
        }
        if (segv) mw3_ps4_sigaction(ps4signal::kSegv, &g_old[0], nullptr);
        if (bus) mw3_ps4_sigaction(ps4signal::kBus, &g_old[1], nullptr);
        mprotect(g_page, kPage, PROT_READ | PROT_WRITE);
        free(g_page);
    }
    WriteWatch();
    g_testDone.store(true, std::memory_order_release);
    Report("== %s: %d check(s) failed", g_failures ? "FAILED" : "ALL PASSED", g_failures);
    return g_failures ? 1 : 0;
}
