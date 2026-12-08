#include "input_ps4.h"
#include "../log.h"
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <chrono>
#include <mutex>

namespace ps4input
{
    namespace
    {
        std::mutex lock;
        int handle = -1;
        bool initialized = false, connected = false, saidStart = false, saidRumble = false;
        uint8_t lastLarge = 0, lastSmall = 0; // motors as last sent; a new pad starts still
        bool motorsKnown = false;
        std::chrono::steady_clock::time_point retry;
    }

    bool Poll(uint32_t user, Pad& pad)
    {
        pad = {};
        if (user != 0) return false;
        std::lock_guard guard(lock);
        const auto now = std::chrono::steady_clock::now();
        if (handle < 0)
        {
            if (now < retry) return false;
            retry = now + std::chrono::seconds(1);
            if (!initialized)
            {
                // UserService may already be initialized by the shell/kit.
                const int users = sceUserServiceInitialize(nullptr);
                const int result = scePadInit();
                LOGI("ps4 input: UserService init=%08X, Pad init=%08X", unsigned(users), unsigned(result));
                initialized = true;
            }
            int32_t id = -1;
            const int result = sceUserServiceGetInitialUser(&id);
            if (result < 0) { LOGW("ps4 input: initial user failed %08X", unsigned(result)); return false; }
            handle = scePadOpen(id, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
            LOGI("ps4 input: opening initial user %d, handle=%08X", id, unsigned(handle));
            if (handle < 0) return false;
        }
        OrbisPadData data{};
        const int result = scePadReadState(handle, &data);
        const bool present = result >= 0 && data.connected;
        if (present != connected)
        {
            LOGI("ps4 input: player 1 %s (read=%08X); OPTIONS=Start, touchpad=Back, cross=A", present ? "connected" : "disconnected", unsigned(result));
            connected = present;
            lastLarge = lastSmall = 0;
            motorsKnown = false;
        }
        if (result < 0)
        {
            OrbisPadVibeParam stop{};
            scePadSetVibration(handle, &stop);
            scePadClose(handle);
            handle = -1;
            lastLarge = lastSmall = 0;
            motorsKnown = false;
            retry = now + std::chrono::seconds(1);
        }
        if (!present) return false;
        // Reconnection must establish a stopped state even if the cached
        // requested values were already zero. Never revive an old pulse.
        if (!motorsKnown)
        {
            OrbisPadVibeParam stop{};
            if (scePadSetVibration(handle, &stop) >= 0)
            {
                lastLarge = lastSmall = 0;
                motorsKnown = true;
            }
        }
        pad.buttons = Buttons(data.buttons);
        if ((pad.buttons & 0x10) && !saidStart)
        {
            LOGI("ps4 input: OPTIONS received and mapped to guest Start");
            saidStart = true;
        }
        pad.leftTrigger = data.analogButtons.l2;
        pad.rightTrigger = data.analogButtons.r2;
        pad.leftX = Axis(data.leftStick.x);
        pad.leftY = Axis(data.leftStick.y, true);
        pad.rightX = Axis(data.rightStick.x);
        pad.rightY = Axis(data.rightStick.y, true);
        return true;
    }

    bool Connected(uint32_t user)
    {
        Pad pad;
        return Poll(user, pad);
    }

    bool Rumble(uint32_t user, uint16_t left, uint16_t right)
    {
        if (user != 0) return false;
        std::lock_guard guard(lock);
        if (handle < 0 || !connected) return false;
        // The left motor is the heavy one, as in XInput.
        const uint8_t large = Motor(left), small = Motor(right);
        if (motorsKnown && large == lastLarge && small == lastSmall) return true;
        OrbisPadVibeParam param{};
        param.lgMotor = large;
        param.smMotor = small;
        const int result = scePadSetVibration(handle, &param);
        if (result < 0)
        {
            motorsKnown = false;
            if (!saidRumble)
            {
                LOGW("ps4 input: scePadSetVibration failed (%08X)", unsigned(result));
                saidRumble = true;
            }
            return false;
        }
        lastLarge = large;
        lastSmall = small;
        motorsKnown = true;
        if ((large || small) && !saidRumble)
        {
            LOGI("ps4 input: DualShock 4 rumble active (large=%u, small=%u)", unsigned(large), unsigned(small));
            saidRumble = true;
        }
        return true;
    }
}
