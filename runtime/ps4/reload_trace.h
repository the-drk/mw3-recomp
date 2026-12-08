#pragma once
#include <string_view>

namespace ps4reload
{
    // Discovery candidate only: names do not prove player ownership or PCM
    // format. Never use this alone to mute MAIN or select decoder output.
    inline bool Candidate(std::string_view name)
    {
        if (name.size() > 128) return false;
        return name.find("reload") != std::string_view::npos ||
               name.find("magout") != std::string_view::npos ||
               name.find("magin") != std::string_view::npos;
    }
}
