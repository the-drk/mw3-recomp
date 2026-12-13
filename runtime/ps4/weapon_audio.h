#pragma once
#include "reload_playback.h"
#include "../env.h"
#include "../log.h"
#include <algorithm>
#include <cmath>
#include <string_view>
#include <unistd.h>

namespace ps4weapon
{
    // Reuse only the generation-checked ticket tracker. No speaker worker,
    // copied-audio queue, delayed layer, or whole-mix processing is involved.
    inline ps4reload::Playback shots;
    inline bool Enabled()
    {
        static const bool enabled = [] {
            const bool on = access("/data/mw3-ps4/disable-weapon-audio", F_OK) != 0 &&
                (access("/data/mw3-ps4/enhanced-weapon-audio", F_OK) == 0 || env::Flag("MW2_WEAPON_AUDIO"));
            shots.enabled.store(on);
            shots.ready.store(on);
            LOGI("weapon audio: experimental MAIN player-shot processing %s; reload speaker unchanged", on ? "enabled" : "disabled (opt in with enhanced-weapon-audio)");
            return on;
        }();
        return enabled;
    }
    inline bool Candidate(unsigned channel, std::string_view alias)
    {
        if (channel == 23 || channel == 24 || alias.size() > 128 ||
            !alias.starts_with("weap_") || !alias.ends_with("_plr")) return false;
        for (const auto word : {"reload", "clip", "mag", "bolt", "chamber", "raise", "lower", "switch", "dry", "melee"})
            if (alias.find(word) != std::string_view::npos) return false;
        return alias.find("_fire_") != std::string_view::npos ||
               alias.find("_shot_") != std::string_view::npos;
    }
    struct Punch
    {
        float previous[2]{};
        void Reset() { previous[0] = previous[1] = 0; }
        float Process(float sample, unsigned channel)
        {
            if (channel > 1 || !std::isfinite(sample)) return 0;
            sample = std::clamp(sample, -1.0f, 1.0f);
            const float attack = sample - previous[channel];
            previous[channel] = sample;
            // Small presence/attack lift with a continuous peak knee. Never
            // wrap integer PCM or change timing, spatialisation or pitch.
            const float value = sample * 1.06f + attack * 0.04f;
            const float magnitude = std::abs(value);
            const float peak = magnitude <= 0.85f ? magnitude :
                0.85f + (magnitude - 0.85f) / (1.0f + (magnitude - 0.85f) / 0.15f);
            return std::copysign(std::min(peak, 1.0f), value);
        }
    };
}
