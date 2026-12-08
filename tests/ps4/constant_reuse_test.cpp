#include "../../runtime/gpu/vulkan/constant_reuse.h"
#include <cassert>
struct Cache { uint64_t stamp; uint32_t base; bool valid; uint32_t count; };
int main()
{
    gpu::RegisterFile r{};
    using namespace vk::constantreuse;
    static_assert(Covered(0) == 0 && Covered(1) == 16 && Covered(255) == 256);
    Cache c{Stamp(r, 0, 32), 0, true, 32};
    assert(Unchanged(r, c, 0, 16));
    r.Write(gpu::kConstantBaseAlu + 4 * 31, 42);
    assert(!Unchanged(r, c, 0, 16));
    c.stamp = Stamp(r, 0, 32);
    assert(Unchanged(r, c, 0, 32));
    r.Write(gpu::kConstantBaseAlu + 4 * 40, 1);
    assert(Unchanged(r, c, 0, 32));
    assert(!Unchanged(r, c, 16, 16));
    assert(!Unchanged(r, c, 1, 16));
    assert(!Unchanged(r, c, 0, 48));
    c.valid = false;
    assert(!Unchanged(r, c, 0, 16));
    c = {0, 0, true, 0};
    assert(Unchanged(r, c, 0, 0));
    assert(!Unchanged(r, c, 0, 16));
    c = {Stamp(r, 256, 256), 256, true, 256};
    assert(Unchanged(r, c, 256, 256));
    r.Write(gpu::kConstantBaseAlu + 511 * 4 + 3, 7);
    assert(!Unchanged(r, c, 256, 256));
    c.stamp = Stamp(r, 256, 256);
    // Identical writes must not invalidate constants; changed runs must.
    r.Write(gpu::kConstantBaseAlu + 511 * 4 + 3, 7);
    assert(Unchanged(r, c, 256, 256));
    uint32_t run[]{8, 9};
    r.WriteRun(gpu::kConstantBaseAlu + 256 * 4, run, 2);
    assert(!Unchanged(r, c, 256, 256));
    // A newly requested block cannot be trusted after a smaller refresh.
    c = {Stamp(r, 0, 16), 0, true, 16};
    assert(Unchanged(r, c, 0, 16));
    assert(!Unchanged(r, c, 0, 32));
    // All of the rounded final block matters, not just named constants.
    r.Write(gpu::kConstantBaseAlu + 15 * 4 + 3, 99);
    assert(!Unchanged(r, c, 0, Covered(1)));
}
