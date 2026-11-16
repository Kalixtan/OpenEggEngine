#pragma once

// PPC fsel selects its second operand for either zero and its third for NaN.
inline float RetailFsel(float selector, float nonnegative, float negative) {
    return selector >= 0.0f ? nonnegative : negative;
}

// Two PPC fadds instructions round each intermediate result to single precision.
inline float RetailAdd3Left(float a, float b, float c) {
    const float first = static_cast<float>(static_cast<double>(a) + b);
    return static_cast<float>(static_cast<double>(first) + c);
}

inline float RetailAdd3Right(float a, float b, float c) {
    const float last = static_cast<float>(static_cast<double>(b) + c);
    return static_cast<float>(static_cast<double>(a) + last);
}
