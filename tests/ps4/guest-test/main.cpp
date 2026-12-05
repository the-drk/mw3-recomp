// On-console test of runtime/ps4/guest_memory_ps4.cpp. No game data; the image
// and table sizes are the stand-ins in ../fake/ppc_config.h.
// Results: /data/mw3-ps4/guest-test.log. The app exits when done.
#include "guest_memory.h"
#include "log.h"
#include <sys/mman.h>
#include <sys/stat.h>
#include <cstdarg>
#include <cstdint>
#include <cstdio>

struct Ps4Sigaction { void (*handler)(int, void*, void*); int flags; uint32_t mask[4]; };
int ps4k_sigaction(int sig, const Ps4Sigaction* action, Ps4Sigaction* old) __asm__("sigaction");
extern "C" int sceKernelDebugOutText(int channel, const char* text);

void report(const char* fmt, ...)
{
    char line[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line - 1, fmt, ap);
    va_end(ap);
    static FILE* file = (mkdir("/data/mw3-ps4", 0777), fopen("/data/mw3-ps4/guest-test.log", "w"));
    if (file) { fprintf(file, "%s\n", line); fflush(file); }   // survives a crash
    sceKernelDebugOutText(0, line);
    sceKernelDebugOutText(0, "\n");
}

namespace
{
    constexpr size_t kPage = 16384;
    int g_failures = 0;
    uint8_t* g_page[2];                 // the watched page in both windows
    volatile int g_faults = 0;

    void Check(bool ok, const char* name)
    {
        report("%s %s", ok ? "PASS" : "FAIL", name);
        if (!ok) ++g_failures;
    }

    void OnFault(int signal, void*, void*)
    {
        // A second fault means unprotecting did not help: let it crash.
        if (g_faults++)
        {
            Ps4Sigaction none{};
            ps4k_sigaction(signal, &none, nullptr);
            return;
        }
        for (uint8_t* page : g_page) mprotect(page, kPage, PROT_READ | PROT_WRITE);
    }
}

int main()
{
    report("mw3 ps4 guest memory test 2");
    // Each step is announced first, so a crash shows where it happened.
    report("step: reserve and map");
    uint8_t* base = guest::Initialise();
    Check(base != nullptr, "reserve 4 GiB and map the guest layout");
    if (!base) { report("== FAILED"); return 1; }
    report("base %p", static_cast<void*>(base));

    report("step: windows");
    volatile uint8_t* low = base + guest::kPhysicalBase;
    volatile uint8_t* high = base + guest::kApertureBase;
    bool alias = true;
    for (size_t at = 0; at < guest::kPhysicalEnd - guest::kPhysicalBase; at += kPage)
    {
        low[at] = uint8_t(at / kPage);
        alias &= high[at] == uint8_t(at / kPage);
    }
    high[5] = 99;
    Check(alias && low[5] == 99, "both physical windows are the same 512 MiB");

    report("step: other regions");
    volatile uint8_t* bytes = base;
    Check(bytes[0] == 0, "guest address 0 reads zero");
    bytes[guest::kHeapBase] = 1;
    bytes[guest::kHeapEnd - 1] = 2;
    Check(bytes[guest::kHeapBase] == 1 && bytes[guest::kHeapEnd - 1] == 2, "heap ends are writable");
    const bool committed = guest::Commit(0x7000FFFFu, 2);
    if (committed) { bytes[0x7000FFFFu] = 3; bytes[0x70010000u] = 4; }
    Check(committed && bytes[0x7000FFFFu] == 3 && bytes[0x70010000u] == 4, "late commit across two chunks");

    report("step: write protection");
    g_page[0] = base + guest::kPhysicalBase + 64 * kPage;
    g_page[1] = base + guest::kApertureBase + 64 * kPage;
    Ps4Sigaction action{};
    action.handler = OnFault;
    action.flags = 0x40;                              // SA_SIGINFO
    ps4k_sigaction(11, &action, nullptr);             // SIGSEGV
    ps4k_sigaction(10, &action, nullptr);             // SIGBUS
    bool protectedBoth = true;
    for (uint8_t* page : g_page) protectedBoth &= mprotect(page, kPage, PROT_READ) == 0;
    Check(protectedBoth, "mprotect on direct memory");
    if (protectedBoth)
    {
        for (int window = 0; window < 2; ++window)
        {
            g_faults = 0;
            for (uint8_t* page : g_page) mprotect(page, kPage, PROT_READ);
            report("step: write through window %d", window);
            *static_cast<volatile uint8_t*>(g_page[window]) = uint8_t(7 + window);
            Check(g_faults == 1 && *static_cast<volatile uint8_t*>(g_page[1 - window]) == 7 + window,
                  "write faults once, then lands in both windows");
        }
    }

    report("== %s: %d check(s) failed", g_failures ? "FAILED" : "ALL PASSED", g_failures);
    return g_failures ? 1 : 0;
}
