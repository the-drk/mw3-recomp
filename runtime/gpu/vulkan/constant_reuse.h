#pragma once
#include "../registers.h"

namespace vk::constantreuse
{
    constexpr uint32_t Covered(uint32_t needed) { return (needed + 15) / 16 * 16; }
    inline uint64_t Stamp(const gpu::RegisterFile& r, uint32_t base, uint32_t count)
    {
        return count ? r.StampOf(gpu::kConstantBaseAlu + base * 4, count * 4) : 0;
    }
    template <class Cache>
    bool Unchanged(const gpu::RegisterFile& r, const Cache& table, uint32_t base, uint32_t covered)
    {
        return base % 16 == 0 && table.valid && table.base == base && table.count >= covered &&
               table.stamp == Stamp(r, base, table.count);
    }
}
