#pragma once

#include <cstddef>
#include <cstdint>

inline void ConvertRetailPaletteToRGBA(const uint8_t* source, uint8_t* target,
                                       size_t entries) {
    for (size_t i = 0; i < entries; ++i) {
        const size_t p = i * 4;
        target[p] = source[p + 3];
        target[p + 1] = source[p + 2];
        target[p + 2] = source[p + 1];
        target[p + 3] = source[p];
    }
}
