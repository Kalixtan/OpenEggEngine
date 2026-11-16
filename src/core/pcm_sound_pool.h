#pragma once

#include "pcm_sound_memory.h"
#include "sound_memory_pool.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// Accounts for the traced PCM sample and codec allocations. Other middleware
// allocations are owned by the caller and can share the same pool.
class PcmSoundPool {
public:
    PcmSoundPool(SoundMemoryPool& pool, unsigned codecCount)
        : pool_(pool), codecCount_(codecCount) {}
    PcmSoundPool(const PcmSoundPool&) = delete;
    PcmSoundPool& operator=(const PcmSoundPool&) = delete;

    ~PcmSoundPool() {
        UnloadAll();
        ReleaseBlocks(codecs_);
    }

    bool EnsureCodecs() {
        if (!codecs_.empty()) return true;
        auto requests = PcmCodecPoolRequests(codecCount_);
        std::vector<std::uint32_t> blocks;
        if (!requests || !AllocateAll(*requests, blocks)) return false;
        codecs_ = std::move(blocks);
        return true;
    }

    bool Load(const std::string& name, std::uint64_t frames, unsigned channels) {
        if (samples_.find(name) != samples_.end()) return true;
        auto requests = PcmSoundPoolRequests(frames, channels);
        if (!requests) return false;
        std::vector<std::uint32_t> sample;
        std::vector<std::uint32_t> newCodecs;
        // Retail creates the shared codecs between the header and sample data.
        for (std::size_t i = 0; i < requests->size(); ++i) {
            if (i == 3 && codecs_.empty()) {
                auto codecRequests = PcmCodecPoolRequests(codecCount_);
                if (!codecRequests || !AllocateAll(*codecRequests, newCodecs)) {
                    ReleaseBlocks(sample);
                    return false;
                }
            }
            auto block = pool_.Allocate((*requests)[i]);
            if (!block) {
                ReleaseBlocks(sample);
                ReleaseBlocks(newCodecs);
                return false;
            }
            sample.push_back(*block);
        }
        if (!newCodecs.empty()) codecs_ = std::move(newCodecs);
        samples_.emplace(name, std::move(sample));
        return true;
    }

    bool LoadVag(const std::string& name, std::uint64_t frames) {
        if (samples_.find(name) != samples_.end()) return true;
        auto requests = PcmSoundPoolRequests(frames, 1);
        if (!requests) return false;
        auto temporary = pool_.Allocate(0x398);
        if (!temporary) return false;
        std::vector<std::uint32_t> sample;
        bool ok = true;
        // The VAG parser tries several codec descriptors before selecting one.
        for (auto bytes : {0x120u, 0x194u, 0x1a8u}) {
            auto probe = pool_.Allocate(bytes);
            if (!probe) { ok = false; break; }
            pool_.Release(*probe);
        }
        if (ok) {
            auto descriptor = pool_.Allocate(0x310);
            if (descriptor) sample.push_back(*descriptor);
            else ok = false;
        }
        if (ok) ok = EnsureCodecs();
        for (auto bytes : {0x138u, (*requests)[requests->size() - 2], 0x108u}) {
            if (!ok) break;
            auto block = pool_.Allocate(bytes);
            if (block) sample.push_back(*block);
            else ok = false;
        }
        pool_.Release(*temporary);
        if (!ok) { ReleaseBlocks(sample); return false; }
        samples_.emplace(name, std::move(sample));
        return true;
    }

    void Unload(const std::string& name) {
        auto sample = samples_.find(name);
        if (sample == samples_.end()) return;
        ReleaseSample(sample->second);
        samples_.erase(sample);
    }

    void UnloadAll() {
        for (auto& sample : samples_) ReleaseSample(sample.second);
        samples_.clear();
    }

private:
    bool AllocateAll(const std::vector<std::uint32_t>& requests,
                     std::vector<std::uint32_t>& blocks) {
        for (auto bytes : requests) {
            auto block = pool_.Allocate(bytes);
            if (!block) {
                ReleaseBlocks(blocks);
                return false;
            }
            blocks.push_back(*block);
        }
        return true;
    }

    void ReleaseBlocks(std::vector<std::uint32_t>& blocks) {
        for (auto block : blocks) pool_.Release(block);
        blocks.clear();
    }

    void ReleaseSample(std::vector<std::uint32_t>& blocks) {
        // Sample data, optional channel array, then the remaining objects.
        pool_.Release(blocks[blocks.size() - 2]);
        if (blocks.size() == 7) pool_.Release(blocks[4]);
        for (auto index : {2u, 1u, 0u}) pool_.Release(blocks[index]);
        pool_.Release(blocks.back());
        pool_.Release(blocks[3]);
        blocks.clear();
    }

    SoundMemoryPool& pool_;
    unsigned codecCount_;
    std::vector<std::uint32_t> codecs_;
    std::unordered_map<std::string, std::vector<std::uint32_t>> samples_;
};
