#pragma once

#include "audio_filter.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <optional>

namespace OpenEggAudio {

class FilterMixer {
public:
    static constexpr uint32_t NoChain = 0xffffffffu;

    void AddChain(uint32_t handle) { chains_.try_emplace(handle); }
    void SetParent(uint32_t handle, uint32_t parent) {
        if (auto it = chains_.find(handle); it != chains_.end())
            it->second.parent = parent;
    }
    void RemoveChain(uint32_t handle) { chains_.erase(handle); }

    void AddFilter(uint32_t handle, int slot, FilterType type, int sampleRate) {
        if (auto* effect = Slot(handle, slot)) effect->emplace(type, sampleRate);
    }
    void RemoveFilter(uint32_t handle, int slot) {
        if (auto* effect = Slot(handle, slot)) effect->reset();
    }
    Filter* GetFilter(uint32_t handle, int slot) {
        auto* effect = Slot(handle, slot);
        return effect && *effect ? &effect->value() : nullptr;
    }

    void Begin(size_t sampleCount) {
        active_ = std::any_of(chains_.begin(), chains_.end(), [](const auto& entry) {
            const auto& effects = entry.second.effects;
            return std::any_of(effects.begin(), effects.end(),
                               [](const auto& filter) { return filter.has_value(); });
        });
        if (!active_) return;
        for (auto& [_, chain] : chains_) {
            chain.samples.assign(sampleCount, 0.0f);
            chain.visit = Visit::New;
        }
    }

    std::vector<float>& Input(uint32_t handle, std::vector<float>& output) {
        if (active_) {
            auto it = chains_.find(handle);
            if (it != chains_.end()) return it->second.samples;
        }
        return output;
    }

    void Finish(std::vector<float>& output) {
        if (!active_) return;
        for (auto& [handle, chain] : chains_) {
            if (chain.visit != Visit::New) continue;
            MixChildren(handle, chain);
            if (!chains_.count(chain.parent)) Sum(chain.samples, output);
        }
    }

private:
    enum class Visit { New, Mixing, Done };
    struct Chain {
        uint32_t parent = NoChain;
        std::array<std::optional<Filter>, 8> effects;
        std::vector<float> samples;
        Visit visit = Visit::New;
    };

    std::optional<Filter>* Slot(uint32_t handle, int slot) {
        auto it = chains_.find(handle);
        if (it == chains_.end() || slot < 0 ||
            static_cast<size_t>(slot) >= it->second.effects.size()) return nullptr;
        return &it->second.effects[static_cast<size_t>(slot)];
    }

    static void Sum(const std::vector<float>& input, std::vector<float>& output) {
        for (size_t i = 0; i < input.size(); ++i) output[i] += input[i];
    }

    void MixChildren(uint32_t handle, Chain& chain) {
        chain.visit = Visit::Mixing;
        for (auto& [childHandle, child] : chains_) {
            if (child.parent != handle || child.visit == Visit::Mixing) continue;
            if (child.visit == Visit::New) MixChildren(childHandle, child);
            Sum(child.samples, chain.samples);
        }
        for (auto& effect : chain.effects)
            if (effect) effect->Apply(chain.samples);
        chain.visit = Visit::Done;
    }

    std::map<uint32_t, Chain> chains_;
    bool active_ = false;
};

} // namespace OpenEggAudio
