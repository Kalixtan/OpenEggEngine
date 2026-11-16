#pragma once

#include <cstdint>
#include <algorithm>
#include <array>
#include <limits>
#include <optional>
#include <string_view>
#include <vector>

// Retail's MP3 decoder reports a fixed work-area size; the caller reserves
// alignment space and the middleware adds its allocation header.
constexpr std::uint32_t AudioMp3DecoderRequest() {
    return 0x18080 + 0x80 + 8;
}

constexpr std::uint32_t AudioSystemObjectRequest() { return 0x63f0 + 8; }
constexpr std::uint32_t AudioOutputWorkRequest() { return 0x2080 + 8; }
constexpr std::uint32_t AudioPs3OutputObjectRequest() { return 0x2550 + 8; }
constexpr std::uint32_t AudioChannelGroupObjectRequest() { return 0x270 + 8; }
// PS3 middleware thread startup creates a semaphore through the pool.
constexpr std::uint32_t AudioThreadSemaphoreRequest() { return 4 + 8; }
constexpr std::uint32_t AudioMutexRequest() { return 0x18 + 8; }

// System fields initialized when the software voice table is created.
constexpr std::array<std::uint32_t, 4> kSoftwareVoiceMutexFields{
    0x6cc, 0x6d0, 0x1158, 0x6d4
};
constexpr std::array<std::uint32_t, 3> kStreamWorkerMutexFields{
    0x5b38, 0x5b3c, 0x5b40
};

// Retail creates a channel group and a routing object with separate names.
inline std::optional<std::vector<std::uint32_t>> AudioMasterGroupRequests(
    std::string_view name) {
    if (name.size() > std::numeric_limits<std::uint32_t>::max() - 9u)
        return std::nullopt;
    const auto nameRequest = static_cast<std::uint32_t>(name.size()) + 1 + 8;
    return std::vector<std::uint32_t>{AudioChannelGroupObjectRequest(), nameRequest,
        0x4c + 8, nameRequest};
}

// A parent group allocates its child list when its first child is attached.
inline std::optional<std::vector<std::uint32_t>> AudioChildGroupRequests(
    std::string_view name, bool parentHasChildList) {
    if (name.size() > std::numeric_limits<std::uint32_t>::max() - 9u)
        return std::nullopt;
    std::vector<std::uint32_t> requests{AudioChannelGroupObjectRequest(),
        static_cast<std::uint32_t>(name.size()) + 1 + 8};
    if (!parentHasChildList) requests.push_back(100 + 8);
    return requests;
}

// Generic aligned DSP factory storage for the traced default object types.
inline std::optional<std::uint32_t> AudioDspObjectRequest(std::uint32_t workSize) {
    const std::uint64_t aligned = (std::max<std::uint64_t>(workSize, 0x180) + 15) & ~std::uint64_t(15);
    if (aligned > 0x1acd0) return std::nullopt;
    return static_cast<std::uint32_t>(aligned + 128 + 8);
}

inline std::optional<std::uint32_t> AudioFilterDspWorkSize(int type) {
    switch (type) {
    case 3: return 0x340;  // Low-pass
    case 4: return 0x220;  // Tracker low-pass
    case 5: return 0x330;  // High-pass
    case 18: return 0x210; // Simple low-pass
    default: return std::nullopt;
    }
}

inline std::optional<std::uint32_t> AudioChannelGroupRequest(std::uint32_t voices) {
    const std::uint64_t bytes = std::uint64_t(voices) * 0x18 + 8;
    if (!voices || bytes > std::numeric_limits<std::uint32_t>::max()) return std::nullopt;
    return static_cast<std::uint32_t>(bytes);
}

// Three configured work areas for the retail mixer graph.
inline std::optional<std::vector<std::uint32_t>> AudioMixerGraphRequests(
    std::uint32_t entries, std::uint32_t outputChannels, std::uint32_t workChannels) {
    if (entries > 65535 || !outputChannels || outputChannels > 8 ||
        !workChannels || workChannels > 8) return std::nullopt;
    const std::uint64_t banks = (std::uint64_t(entries) + 256) / 256;
    const std::uint64_t slots = banks * 256;
    const std::uint64_t scratch = slots * std::max(outputChannels, workChannels) *
        std::max(outputChannels, 2u) * 12 + 128 + 8;
    const auto max = std::numeric_limits<std::uint32_t>::max();
    if (scratch > max) return std::nullopt;
    return std::vector<std::uint32_t>{static_cast<std::uint32_t>(banks * 0xc000 + 24),
        static_cast<std::uint32_t>(slots * 12 + 8), static_cast<std::uint32_t>(scratch)};
}

// Requests for the retail middleware's software and virtual voice tables.
// Sizes include the middleware allocation header, not the pool header.
inline std::optional<std::vector<std::uint32_t>> AudioVoiceTableRequests(
    std::uint32_t softwareChannels, std::uint32_t virtualChannels) {
    if (!softwareChannels || !virtualChannels) return std::nullopt;
    const std::uint64_t software = std::uint64_t(softwareChannels) * 0x3e0 + 8;
    const std::uint64_t softwareIndex = std::uint64_t(softwareChannels) * 4 + 8;
    const std::uint64_t virtualTable = std::uint64_t(virtualChannels) * 0x1f0 + 8;
    const std::uint64_t virtualIndex = std::uint64_t(virtualChannels) * 4 + 8;
    const std::uint64_t virtualState = std::uint64_t(virtualChannels) * 0x1a8 + 8;
    const auto max = std::numeric_limits<std::uint32_t>::max();
    if (software > max || softwareIndex > max || virtualTable > max ||
        virtualIndex > max || virtualState > max) return std::nullopt;
    constexpr std::uint32_t kTableObject = 0x158 + 8;
    constexpr std::uint32_t kIndexOwner = 0x18 + 8;
    return std::vector<std::uint32_t>{kTableObject, AudioMutexRequest(), kIndexOwner,
        static_cast<std::uint32_t>(softwareIndex), static_cast<std::uint32_t>(software),
        kTableObject, AudioMutexRequest(), kIndexOwner, static_cast<std::uint32_t>(virtualIndex),
        static_cast<std::uint32_t>(virtualTable), static_cast<std::uint32_t>(virtualState)};
}
