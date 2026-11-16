#pragma once

#include <cmath>

struct DistanceRenderAttributes {
    float discardLevel;
    float smoothLevel;
};

// The PS3 helper at 0x3e040 uses fsel, fadds and fmuls in this order.
inline DistanceRenderAttributes RetailDistanceRenderAttributes(float first,
                                                               float second) {
    const float sum = second + std::fabs(first);
    return {first >= 0.0f ? 0.5f : 0.25f, sum * 0.5f};
}
