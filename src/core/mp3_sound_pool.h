#pragma once

#include "audio_tag_memory.h"
#include "id3_tag_memory.h"
#include "pcm_sound_pool.h"
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Experimental accounting for the traced MP3 decoder path. The codec pool is
// shared with PCM; caller supplies metadata already parsed from the input.
class Mp3SoundPool {
public:
    Mp3SoundPool(SoundMemoryPool& pool, PcmSoundPool& codecs) : pool_(pool), codecs_(codecs) {}
    Mp3SoundPool(const Mp3SoundPool&) = delete;
    Mp3SoundPool& operator=(const Mp3SoundPool&) = delete;

    bool Load(const std::string& name, std::uint64_t frames, unsigned channels,
              const std::vector<RetailId3Tag>& tags, bool sampleRateTag) {
        if (sounds_.count(name)) return true;
        auto requests = PcmSoundPoolRequests(frames, channels);
        if (!requests) return false;
        auto temporarySound = pool_.Allocate(0x390 + 8);
        if (!temporarySound) return false;
        auto record = std::make_unique<Sound>(pool_);
        auto probe = pool_.Allocate(0x118 + 8);
        bool ok = probe.has_value();
        for (const auto& tag : tags) {
            if (!ok) break;
            const std::uint64_t rawBytes = std::uint64_t(tag.valueBytes) + (tag.text ? 1 : 0) + 8;
            if (rawBytes > std::numeric_limits<std::uint32_t>::max()) { ok = false; break; }
            std::optional<std::uint32_t> temporaryTag;
            if (tag.temporaryValue) {
                temporaryTag = pool_.Allocate(static_cast<std::uint32_t>(rawBytes));
                if (!temporaryTag) { ok = false; break; }
            }
            ok = record->tags.Add(tag.name, tag.valueBytes, tag.type);
            if (temporaryTag) pool_.Release(*temporaryTag);
        }
        if (probe) pool_.Release(*probe);
        // Decoder descriptor, MP3 decoder state, frame header and work area.
        for (auto bytes : {0x134u + 8, 0x27b0u + 8, 0x128u + 8, 0x1210u + 8}) {
            if (ok) ok = record->Allocate(bytes);
        }
        if (ok) ok = codecs_.EnsureCodecs();
        if (ok) ok = record->Allocate(0x130 + 8);
        if (ok && channels > 1) ok = record->Allocate(8 * (channels + 1));
        if (ok) ok = record->Allocate((*requests)[requests->size() - 2]);
        if (ok) ok = record->Allocate(0x100 + 8);
        if (ok && sampleRateTag) ok = record->tags.Add("Sample Rate Change", 4, 2);
        pool_.Release(*temporarySound);
        if (!ok) return false;
        sounds_.emplace(name, std::move(record));
        return true;
    }
    void Unload(const std::string& name) { sounds_.erase(name); }
    void UnloadAll() { sounds_.clear(); }

private:
    struct Sound {
        explicit Sound(SoundMemoryPool& source) : pool(source), tags(source) {}
        ~Sound() { for (auto block : blocks) pool.Release(block); }
        bool Allocate(std::uint32_t bytes) {
            auto block = pool.Allocate(bytes);
            if (!block) return false;
            blocks.push_back(*block);
            return true;
        }
        SoundMemoryPool& pool;
        AudioTagMemory tags;
        std::vector<std::uint32_t> blocks;
    };
    SoundMemoryPool& pool_;
    PcmSoundPool& codecs_;
    std::unordered_map<std::string, std::unique_ptr<Sound>> sounds_;
};
