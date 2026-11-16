#pragma once

#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

// Account for the two retail audio-worker work areas and their entry table.
// This models sizes only; it does not allocate or run any worker code.
inline std::optional<std::vector<std::uint32_t>> AudioWorkerPoolRequests(
    unsigned entries, unsigned workers, bool sharedScratch) {
    if (!entries || entries > 255 || workers > 16) return std::nullopt;
    auto align = [](std::uint64_t value, std::uint64_t boundary) {
        return (value + boundary - 1) / boundary * boundary;
    };
    const std::uint64_t indexBytes = ((entries + 31u) >> 3) & ~std::uint64_t(3);

    std::uint64_t control = align(indexBytes + align(entries * 112ull + 240, 16), 128);
    control = align(control + 0xcc000, 128);
    control = align(control + 0x10000, 4) + workers * 24ull;
    for (unsigned i = 0; i < entries; ++i) control = align(control, 128) + 128;
    for (unsigned i = 0; i <= workers; ++i)
        control = align(align(align(control, 128) + 0x1c000, 16) + 0x2000, 128) + 0x4000;
    control = align(control + 128, 128);

    // Two processing channels, each with an input and output scratch area.
    std::uint64_t perEntry = 0x8000 * 2ull * 2 + 0x400;
    for (unsigned i = 0; i < 2; ++i)
        perEntry = align(perEntry, 128) + (sharedScratch ? 0x8000 : 0xc000);
    perEntry = align(perEntry + 128, 128);
    std::uint64_t buffers = align(indexBytes + align(indexBytes + entries * 128ull + 128, 16), 128);
    buffers = align(buffers + perEntry * entries + 128, 128);
    const auto limit = std::numeric_limits<std::uint32_t>::max();
    if (control > limit - 16 || buffers > limit - 16) return std::nullopt;
    return std::vector<std::uint32_t>{entries * 36u + 16u,
        static_cast<std::uint32_t>(control + 16),
        static_cast<std::uint32_t>(buffers + 16)};
}
