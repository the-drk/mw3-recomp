#pragma once
#include <cstdint>

namespace ps4input
{
    struct Pad
    {
        uint16_t buttons = 0;
        uint8_t leftTrigger = 0, rightTrigger = 0;
        int16_t leftX = 0, leftY = 0, rightX = 0, rightY = 0;
    };

    // DS4's unsigned axes have their neutral at 128; XInput points up on Y.
    constexpr int16_t Axis(uint8_t value, bool invert = false)
    {
        const int delta = int(value) - 128;
        const int axis = delta < 0 ? delta * 256 : delta * 32767 / 127;
        return int16_t(invert ? (axis == -32768 ? 32767 : -axis) : axis);
    }

    constexpr uint16_t Buttons(uint32_t b)
    {
        return uint16_t(((b & 0x10) ? 0x0001 : 0) | ((b & 0x40) ? 0x0002 : 0) |
            ((b & 0x80) ? 0x0004 : 0) | ((b & 0x20) ? 0x0008 : 0) |
            ((b & 0x08) ? 0x0010 : 0) | ((b & 0x100000) ? 0x0020 : 0) |
            ((b & 0x02) ? 0x0040 : 0) | ((b & 0x04) ? 0x0080 : 0) |
            ((b & 0x400) ? 0x0100 : 0) | ((b & 0x800) ? 0x0200 : 0) |
            ((b & 0x4000) ? 0x1000 : 0) | ((b & 0x2000) ? 0x2000 : 0) |
            ((b & 0x8000) ? 0x4000 : 0) | ((b & 0x1000) ? 0x8000 : 0));
    }

    bool Poll(uint32_t user, Pad& pad);
    bool Connected(uint32_t user);
}
