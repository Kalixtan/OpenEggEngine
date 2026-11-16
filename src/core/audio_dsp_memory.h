#pragma once

#include "audio_middleware_memory.h"
#include "sound_memory_pool.h"
#include <cstdint>
#include <unordered_map>
#include <vector>

// Each chain shares one middleware graph node among its DSP effects.
class AudioDspMemory {
public:
    explicit AudioDspMemory(SoundMemoryPool& pool) : pool_(pool) {}
    AudioDspMemory(const AudioDspMemory&) = delete;
    AudioDspMemory& operator=(const AudioDspMemory&) = delete;
    ~AudioDspMemory() {
        for (const auto& entry : effects_) pool_.Release(entry.second.block);
        for (const auto& entry : chains_) pool_.Release(entry.second.node);
        Collect();
    }
    bool Create(std::uintptr_t id, std::uint32_t chain, std::uint32_t effectWorkSize) {
        if (effects_.count(id)) return false;
        auto effectRequest = AudioDspObjectRequest(effectWorkSize);
        auto nodeRequest = AudioDspObjectRequest(0x180);
        if (!effectRequest || !nodeRequest) return false;
        auto effect = pool_.Allocate(*effectRequest);
        if (!effect) return false;
        auto it = chains_.find(chain);
        if (it == chains_.end()) {
            auto node = pool_.Allocate(*nodeRequest);
            if (!node) {
                pool_.Release(*effect);
                return false;
            }
            it = chains_.emplace(chain, Chain{*node, 0}).first;
        }
        ++it->second.count;
        effects_.emplace(id, Effect{*effect, chain});
        return true;
    }
    bool Destroy(std::uintptr_t id) {
        auto it = effects_.find(id);
        if (it == effects_.end()) return false;
        pool_.Release(it->second.block);
        auto chain = chains_.find(it->second.chain);
        if (chain != chains_.end()) --chain->second.count;
        effects_.erase(it);
        return true;
    }
    bool ReleaseChain(std::uint32_t id) {
        auto it = chains_.find(id);
        if (it == chains_.end() || it->second.count != 0) return false;
        pending_.push_back(it->second.node);
        chains_.erase(it);
        return true;
    }
    void Collect() {
        for (auto block : pending_) pool_.Release(block);
        pending_.clear();
    }
private:
    struct Effect { std::uint32_t block, chain; };
    struct Chain { std::uint32_t node; unsigned count; };
    SoundMemoryPool& pool_;
    std::unordered_map<std::uintptr_t, Effect> effects_;
    std::unordered_map<std::uint32_t, Chain> chains_;
    std::vector<std::uint32_t> pending_;
};
