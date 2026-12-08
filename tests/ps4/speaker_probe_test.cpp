#include "../../runtime/ps4/speaker_probe.h"
#include <cassert>
#include <cstdlib>

struct Fake
{
    bool initialized = false, failUser = false, failOpen = false, failVolume = false;
    int failBlock = -1, users = 0, opens = 0, outputs = 0, drains = 0, closes = 0, noUser = 0;
    void Initialize() { initialized = true; }
    bool User(int32_t& id) { assert(initialized); ++users; id = 42; return !failUser; }
    void NoUser() { ++noUser; }
    void Wait(unsigned) {}
    int Open(int32_t id) { assert(id == 42); ++opens; return failOpen ? -1 : 7; }
    int Volume(int) { return failVolume ? -1 : 0; }
    void Begin(int) {}
    int Output(int port, const int16_t* pcm, unsigned block)
    {
        assert(port == 7 && pcm); ++outputs;
        return int(block) == failBlock ? -1 : 0;
    }
    void Drain(int) { ++drains; }
    void Close(int) { ++closes; }
};

int main()
{
    using namespace ps4speaker;
    int peak = 0;
    for (unsigned block = 0; block < kBlocks + 10; ++block)
        for (const auto sample : Tone(block))
        {
            const int value = std::abs(int(sample));
            assert(value <= 2000);
            if (value > peak) peak = value;
            if ((block >= kToneBlocks && block < kToneBlocks + kGapBlocks) ||
                block >= 2 * kToneBlocks + kGapBlocks) assert(sample == 0);
        }
    assert(peak > 1900);
    assert(Tone(0).front() == 0 && Tone(kToneBlocks - 1).back() == 0);
    assert(Tone(kToneBlocks + kGapBlocks).front() == 0);
    assert(Tone(2 * kToneBlocks + kGapBlocks - 1).back() == 0);
    Fake normal; Run(normal);
    assert(normal.outputs == int(kBlocks) && normal.closes == 1 && normal.drains == 1);
    Fake user; user.failUser = true; Run(user);
    assert(user.users == 10 && user.opens == 0 && user.noUser == 1);
    Fake open; open.failOpen = true; Run(open);
    assert(open.outputs == 0 && open.closes == 0);
    Fake volume; volume.failVolume = true; Run(volume);
    assert(volume.outputs == 0 && volume.closes == 1);
    Fake output; output.failBlock = 3; Run(output);
    assert(output.outputs == 4 && output.closes == 1 && output.drains == 1);
}
