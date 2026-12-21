#pragma once

#include <string_view>

inline bool IsDSBounceThingShader(std::string_view type) {
    constexpr std::string_view base = "Platformer_EntityPacks_DSBounceThing";
    if (type == base) return true;
    return type.size() == base.size() + 1 && type.substr(0, base.size()) == base &&
           type.back() >= '2' && type.back() <= '6';
}
