#pragma once
#include <string_view>

namespace ps4reload
{
    inline bool Contains(std::string_view name, std::string_view token)
    {
        if (name.size() > 128) return false;
        for (size_t i = 0; i + token.size() <= name.size(); ++i)
        {
            bool match = true;
            for (size_t j = 0; j < token.size(); ++j)
            {
                const char c = name[i + j];
                if ((c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c) != token[j])
                { match = false; break; }
            }
            if (match) return true;
        }
        return false;
    }
    // Discovery candidate only: names do not prove player ownership or PCM
    // format. Never use this alone to mute MAIN or select decoder output.
    inline bool Candidate(std::string_view name)
    {
        if (name.size() > 128) return false;
        return Contains(name, "reload") || Contains(name, "magout") ||
               Contains(name, "magin");
    }
    inline bool WeaponCandidate(std::string_view name)
    {
        return Candidate(name) || Contains(name, "ak47") || Contains(name, "ak_47") ||
               Contains(name, "mag_") || Contains(name, "bolt") || Contains(name, "clip");
    }
}
