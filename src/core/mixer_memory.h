#pragma once

#include "sound_memory_pool.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <optional>

// A retail mixer scratch buffer holds floats for the larger channel count.
// The request includes middleware alignment space and its allocation header;
// SoundMemoryPool adds the pool header separately.
inline std::optional<std::uint32_t> MixerScratchRequest(
    std::uint32_t inputChannels, std::uint32_t outputChannels, std::uint32_t frames) {
    constexpr std::uint64_t kOverhead = 16 + 8;
    const std::uint64_t channels = std::max(inputChannels, outputChannels);
    const auto max = std::numeric_limits<std::uint32_t>::max();
    if (channels && frames > (max - kOverhead) / 4 / channels) return std::nullopt;
    return static_cast<std::uint32_t>(frames * channels * 4 + kOverhead);
}

// Retail keeps one scratch buffer per graph depth until the mixer shuts down.
class MixerScratchPool {
public:
    MixerScratchPool(SoundMemoryPool& pool, std::uint32_t inputChannels,
                     std::uint32_t outputChannels, std::uint32_t frames)
        : pool_(pool), inputChannels_(inputChannels), outputChannels_(outputChannels),
          frames_(frames) {}
    MixerScratchPool(const MixerScratchPool&) = delete;
    MixerScratchPool& operator=(const MixerScratchPool&) = delete;
    ~MixerScratchPool() {
        for (auto block : blocks_) if (block) pool_.Release(*block);
    }

    bool EnsureDepth(unsigned depth) {
        if (depth >= blocks_.size()) return false;
        if (blocks_[depth]) return true;
        auto size = MixerScratchRequest(inputChannels_, outputChannels_, frames_);
        if (!size) return false;
        blocks_[depth] = pool_.Allocate(*size);
        return blocks_[depth].has_value();
    }

private:
    SoundMemoryPool& pool_;
    std::uint32_t inputChannels_, outputChannels_, frames_;
    std::array<std::optional<std::uint32_t>, 128> blocks_{};
};
