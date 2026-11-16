#pragma once

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <limits>
#include <optional>

// Retail's MP3 decoder uses the Xing count when present. Otherwise it
// estimates a frame count from the encoded length and first frame size.
inline std::optional<std::uint64_t> RetailMp3EstimatedFrames(
    std::uint64_t encodedBytes, std::uint32_t firstFrameBytes,
    std::optional<std::uint32_t> xingFrames) {
    if (xingFrames) return std::uint64_t(*xingFrames) * 1152;
    if (!firstFrameBytes || !encodedBytes || encodedBytes > std::numeric_limits<std::uint32_t>::max())
        return std::nullopt;
    const std::uint64_t evenFrameBytes = (std::uint64_t(firstFrameBytes) + 1) & ~std::uint64_t(1);
    const std::uint64_t count = (encodedBytes + evenFrameBytes - 1) / evenFrameBytes + 1;
    return count * 1152;
}

// The caller supplies the first complete MPEG frame and the encoded byte
// count beginning at that frame. Retail recognizes Xing, but not Info here.
inline std::optional<std::uint64_t> RetailMp3FramesFromHeader(
    const std::uint8_t* frame, std::size_t frameBytes, std::uint64_t encodedBytes) {
    if (!frame || frameBytes < 4 || frame[0] != 0xff || (frame[1] & 0xe0) != 0xe0 ||
        frameBytes > std::numeric_limits<std::uint32_t>::max()) return std::nullopt;
    const bool mpeg1 = (frame[1] & 8) != 0;
    const bool mono = (frame[3] >> 6) == 3;
    const std::size_t tagOffset = mpeg1 ? (mono ? 0x15 : 0x24) : (mono ? 0x0d : 0x15);
    if (tagOffset + 4 <= frameBytes && std::memcmp(frame + tagOffset, "Xing", 4) == 0) {
        if (tagOffset + 8 > frameBytes) return std::nullopt;
        if ((frame[tagOffset + 7] & 1) != 0) {
            if (tagOffset + 12 > frameBytes) return std::nullopt;
            const auto* count = frame + tagOffset + 8;
            const std::uint32_t value = (std::uint32_t(count[0]) << 24) |
                (std::uint32_t(count[1]) << 16) | (std::uint32_t(count[2]) << 8) | count[3];
            return RetailMp3EstimatedFrames(encodedBytes, static_cast<std::uint32_t>(frameBytes), value);
        }
    }
    return RetailMp3EstimatedFrames(encodedBytes, static_cast<std::uint32_t>(frameBytes), std::nullopt);
}
