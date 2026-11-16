#pragma once

#include "audio_middleware_memory.h"
#include "sound_memory_pool.h"
#include <cstdint>
#include <optional>
#include <string_view>
#include <unordered_map>

// Accounts for channel-group objects and their lazily allocated child lists.
class AudioGroupMemory {
public:
    explicit AudioGroupMemory(SoundMemoryPool& pool) : pool_(pool) {}
    AudioGroupMemory(const AudioGroupMemory&) = delete;
    AudioGroupMemory& operator=(const AudioGroupMemory&) = delete;
    ~AudioGroupMemory() {
        for (auto& entry : groups_) ReleaseBlocks(entry.second);
    }

    bool RegisterRoot(std::uint32_t id) {
        return groups_.try_emplace(id).second;
    }

    bool Create(std::uint32_t id, std::uint32_t parentId, std::string_view name) {
        auto parent = groups_.find(parentId);
        if (parent == groups_.end() || groups_.count(id)) return false;
        auto requests = AudioChildGroupRequests(name, parent->second.children.has_value());
        if (!requests) return false;
        Group group;
        group.parent = parentId;
        group.object = pool_.Allocate((*requests)[0]);
        if (!group.object) return false;
        group.name = pool_.Allocate((*requests)[1]);
        if (!group.name) {
            ReleaseBlocks(group);
            return false;
        }
        if (requests->size() == 3) {
            parent->second.children = pool_.Allocate((*requests)[2]);
            if (!parent->second.children) {
                ReleaseBlocks(group);
                return false;
            }
        }
        groups_.emplace(id, group);
        return true;
    }

    bool Destroy(std::uint32_t id) {
        auto it = groups_.find(id);
        if (it == groups_.end() || !it->second.object) return false;
        ReleaseBlocks(it->second);
        groups_.erase(it);
        return true;
    }

    bool Reparent(std::uint32_t id, std::uint32_t parentId) {
        auto child = groups_.find(id);
        auto parent = groups_.find(parentId);
        if (child == groups_.end() || parent == groups_.end() || !child->second.object)
            return false;
        auto ancestor = parent;
        for (std::size_t visited = 0; ancestor != groups_.end() && visited < groups_.size(); ++visited) {
            if (ancestor->first == id) return false;
            if (!ancestor->second.parent) break;
            ancestor = groups_.find(*ancestor->second.parent);
        }
        if (!parent->second.children) {
            parent->second.children = pool_.Allocate(100 + 8);
            if (!parent->second.children) return false;
        }
        child->second.parent = parentId;
        return true;
    }

    bool AddFilter(std::uint32_t id) {
        auto it = groups_.find(id);
        if (it == groups_.end()) return false;
        ++it->second.filterCount;
        return true;
    }

    void RemoveFilter(std::uint32_t id) {
        auto it = groups_.find(id);
        if (it != groups_.end() && it->second.filterCount) --it->second.filterCount;
    }

    // The default retail output graph occupies depths 0 through 3.
    unsigned MaxDepth() const {
        unsigned maximum = 3;
        for (const auto& entry : groups_) {
            unsigned depth = 3;
            auto current = groups_.find(entry.first);
            for (std::size_t visited = 0; current != groups_.end() && visited < groups_.size(); ++visited) {
                if (current->second.filterCount) depth += current->second.filterCount + 1;
                if (!current->second.parent) break;
                ++depth;
                current = groups_.find(*current->second.parent);
            }
            if (depth > maximum) maximum = depth;
        }
        return maximum;
    }

private:
    struct Group {
        std::optional<std::uint32_t> object, name, children;
        std::optional<std::uint32_t> parent;
        unsigned filterCount = 0;
    };
    void ReleaseBlocks(Group& group) {
        if (group.name) pool_.Release(*group.name);
        if (group.children) pool_.Release(*group.children);
        if (group.object) pool_.Release(*group.object);
    }
    SoundMemoryPool& pool_;
    std::unordered_map<std::uint32_t, Group> groups_;
};
