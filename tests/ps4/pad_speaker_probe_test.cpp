#include "../../runtime/ps4/pad_speaker_probe.h"
#include <cassert>
#include <cstdlib>
int main()
{
    using namespace ps4speaker;
    int peak = 0;
    for (uint32_t b = 0; b < kBlocks; ++b)
        for (auto value : ProbeBlock(b))
        {
            assert(std::abs(int(value)) <= 1000);
            if (std::abs(int(value)) > peak) peak = std::abs(int(value));
        }
    assert(peak > 900);
    assert(ProbeBlock(0).front() == 0);
    assert(ProbeBlock(kBlocks - 1).back() == 0);
    for (auto value : ProbeBlock(kBlocks)) assert(value == 0);
}
