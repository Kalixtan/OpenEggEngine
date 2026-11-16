#pragma once

#include "sound_memory_pool.h"
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>
#include <vector>

// Pool allocations for inserted middleware metadata tags. Value size excludes
// any string terminator; the type determines the space reserved for it.
class AudioTagMemory {
public:
    explicit AudioTagMemory(SoundMemoryPool& pool) : pool_(pool) {}
    AudioTagMemory(const AudioTagMemory&) = delete;
    AudioTagMemory& operator=(const AudioTagMemory&) = delete;
    ~AudioTagMemory() { Clear(); }

    bool Add(std::string_view name, std::uint32_t valueBytes, int type) {
        const std::uint64_t extra = type == 3 ? 1 : (type == 4 || type == 5 ? 2 : 0);
        const auto max = std::numeric_limits<std::uint32_t>::max();
        if (name.size() > max - 9u || std::uint64_t(valueBytes) + extra + 8 > max) return false;
        const bool newList = !list_;
        if (newList) {
            list_ = pool_.Allocate(0x2c + 8);
            if (!list_) return false;
        }
        Tag tag;
        tag.entry = pool_.Allocate(0x2c + 8);
        if (tag.entry) tag.name = pool_.Allocate(static_cast<std::uint32_t>(name.size()) + 1 + 8);
        if (tag.name) tag.value = pool_.Allocate(static_cast<std::uint32_t>(valueBytes + extra + 8));
        if (!tag.value) {
            Release(tag);
            if (newList) { pool_.Release(*list_); list_.reset(); }
            return false;
        }
        tags_.push_back(tag);
        return true;
    }

    void Clear() {
        for (const auto& tag : tags_) Release(tag);
        tags_.clear();
        if (list_) { pool_.Release(*list_); list_.reset(); }
    }

private:
    struct Tag { std::optional<std::uint32_t> entry, name, value; };
    void Release(const Tag& tag) {
        if (tag.name) pool_.Release(*tag.name);
        if (tag.value) pool_.Release(*tag.value);
        if (tag.entry) pool_.Release(*tag.entry);
    }
    SoundMemoryPool& pool_;
    std::optional<std::uint32_t> list_;
    std::vector<Tag> tags_;
};
