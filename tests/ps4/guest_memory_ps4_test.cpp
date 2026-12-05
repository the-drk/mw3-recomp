// Host test of runtime/ps4/guest_memory_ps4.cpp's layout logic, with the Orbis
// calls faked over a memfd. It says nothing about how a real console behaves.
#include "guest_memory.h"
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <cstdio>

static int g_fd = int(syscall(SYS_memfd_create, "dmem", 0));
static off_t g_next = 0;
extern "C" {
size_t sceKernelGetDirectMemorySize(void) { return 0x120000000ull; }
int32_t sceKernelEnableDmemAliasing(void) { return 0; }
int32_t sceKernelReserveVirtualRange(void** a, size_t len, int, size_t)
{ *a = mmap(nullptr, len, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0); return *a == MAP_FAILED; }
int32_t sceKernelAllocateDirectMemory(off_t, off_t, size_t len, size_t, int, off_t* out)
{ *out = g_next; g_next += len; return ftruncate(g_fd, g_next); }
int32_t sceKernelMapDirectMemory(void** a, size_t len, int, int, off_t phys, size_t)
{ *a = mmap(*a, len, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, g_fd, phys); return *a == MAP_FAILED; }
}
#define CHECK(x) do { if (!(x)) { std::printf("FAIL: %s\n", #x); return 1; } } while (0)
int main()
{
    uint8_t* base = guest::Initialise();
    CHECK(base);
    base[0xA0001234u] = 42;  CHECK(base[0xC0001234u] == 42);   // the two windows alias
    base[0xDFFFFFFFu] = 7;   CHECK(base[0xBFFFFFFFu] == 7);
    CHECK(base[0] == 0);
    base[guest::kHeapBase] = 1; base[guest::kHeapEnd - 1] = 1;
    const off_t used = g_next;
    CHECK(guest::Commit(guest::kHeapBase, 4096) && g_next == used);   // no double mapping
    CHECK(guest::Commit(0x7000FFFFu, 2));                             // straddles two chunks
    base[0x7000FFFFu] = 3; base[0x70010000u] = 4;
    std::printf("ok: %lld MiB of direct memory\n", (long long)(g_next >> 20));
}
