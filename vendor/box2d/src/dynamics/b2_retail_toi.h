#pragma once

#include "box2d/b2_math.h"
#include <cmath>

// PS3 world TOI selector at 0x159524..0x1595a8.
inline float b2RetailMapTOIFraction(float beta, float alpha0)
{
    if (beta > 0.0f && beta < 1.0f && std::fabs(beta - alpha0) > b2_epsilon)
        return b2Min(std::fma(1.0f - beta, alpha0, beta), 1.0f);
    return beta;
}

inline bool b2RetailTOIEligible(float alpha, float alpha0, float currentMinimum)
{
    return alpha > b2_epsilon && alpha < currentMinimum &&
           std::fabs(alpha - alpha0) > b2_epsilon;
}
