#pragma once

#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

// The type-6 codec pool is created on first use and retained until shutdown.
// Requests include middleware headers; SoundMemoryPool adds its own header.
inline std::optional<std::vector<std::uint32_t>> PcmCodecPoolRequests(unsigned count) {
    if (count == 0 || count >= 256) return std::nullopt;

    constexpr std::uint32_t kCodecBytes = 0x4da0 + 16 + 8;
    constexpr std::uint32_t kAuxiliaryBytes = 0x50 + 8;
    std::vector<std::uint32_t> requests;
    requests.reserve(1 + count * 2);
    requests.push_back(count * 4 + 8);
    for (unsigned i = 0; i < count; ++i) {
        requests.push_back(kCodecBytes);
        requests.push_back(kAuxiliaryBytes);
    }
    return requests;
}

// Pool requests retained by the retail middleware for a decoded PCM sample.
// The caller owns the requests and must handle the separate codec pool.
inline std::optional<std::vector<std::uint32_t>> PcmSoundPoolRequests(
    std::uint64_t frames, unsigned channels) {
    if (frames == 0 || channels == 0 || channels > 8) return std::nullopt;

    // The sample buffer holds 16-bit frames and per-channel padding. These
    // sizes include the middleware's allocation header, but not the pool's.
    const std::uint64_t overhead = 24 + 16 * channels;
    const std::uint64_t max = std::numeric_limits<std::uint32_t>::max();
    if (frames > (max - overhead) / (2 * channels)) return std::nullopt;
    const auto bufferBytes = static_cast<std::uint32_t>(frames * 2 * channels + overhead);

    std::vector<std::uint32_t> requests{384, 304, 48, 312};
    if (channels > 1) requests.push_back(8 * (channels + 1));
    requests.push_back(bufferBytes);
    requests.push_back(264);
    return requests;
}
