#pragma once

#include <cmath>

// Retail rounds the two products before the final fused multiply-add.
inline float PlayerAuraStretch(float radius, float speedRatio, float stickyStretch) {
    const float radialPart = radius * 0.3f;
    const float stickyPart = stickyStretch * 0.061f;
    return std::fma(radialPart, speedRatio, stickyPart);
}
