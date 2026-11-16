#pragma once

#include <cstdint>
#include <iterator>
#include <map>
#include <optional>

// Offset-only accounting for the retail sound pool. Audio data lives elsewhere.
class SoundMemoryPool {
public:
    explicit SoundMemoryPool(std::uint32_t capacity) : capacity_(capacity) {
        if (capacity) free_.emplace(0, capacity);
    }

    std::optional<std::uint32_t> Allocate(std::uint32_t bytes) {
        if (bytes == 0) return std::nullopt;
        const std::uint64_t total = ((std::uint64_t(bytes) + 7) & ~std::uint64_t(7)) + 8;
        if (total > capacity_) return std::nullopt;
        for (auto it = free_.begin(); it != free_.end(); ++it) {
            if (it->second < total) continue;
            const auto offset = it->first;
            const auto available = it->second;
            const auto needed = static_cast<std::uint32_t>(total);
            const auto consumed = available - needed < 20 ? available : needed;
            free_.erase(it);
            if (consumed != available) free_.emplace(offset + consumed, available - consumed);
            used_.emplace(offset, consumed);
            return offset + 8;
        }
        return std::nullopt;
    }

    bool Release(std::uint32_t dataOffset) {
        if (dataOffset < 8) return false;
        auto used = used_.find(dataOffset - 8);
        if (used == used_.end()) return false;
        auto start = used->first;
        auto size = used->second;
        used_.erase(used);
        auto next = free_.lower_bound(start);
        if (next != free_.end() && start + size == next->first) {
            size += next->second;
            next = free_.erase(next);
        }
        if (next != free_.begin()) {
            auto prev = std::prev(next);
            if (prev->first + prev->second == start) {
                start = prev->first;
                size += prev->second;
                free_.erase(prev);
            }
        }
        free_.emplace(start, size);
        return true;
    }

    std::uint64_t FreeBytes() const {
        std::uint64_t total = 0;
        for (const auto& block : free_) total += block.second;
        return total;
    }

    std::optional<std::uint32_t> FirstFreeOffset() const {
        if (free_.empty()) return std::nullopt;
        return free_.begin()->first;
    }

private:
    std::uint32_t capacity_;
    std::map<std::uint32_t, std::uint32_t> free_;
    std::map<std::uint32_t, std::uint32_t> used_;
};
