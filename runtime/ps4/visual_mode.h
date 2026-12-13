#pragma once

// First clarity pass only: no shadow, lighting, pacing or memory-policy changes.
namespace ps4visual
{
    struct Profile
    {
        bool enabled;
        const char* anisotropy;
        const char* sharpen;
    };

    constexpr Profile Select(bool disabled, bool switchEnabled)
    {
        return (!disabled && switchEnabled) ? Profile{ true, "4", "35" }
                                            : Profile{ false, "1", "0" };
    }
}
