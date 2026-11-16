#pragma once

#include "sound_memory_pool.h"
#include <array>
#include <cstdint>
#include <optional>
#include <unordered_set>

// Built-in DSP descriptors registered during retail audio initialization.
enum class RetailBuiltinDsp {
    Oscillator, Lowpass, ItLowpass, SimpleLowpass, Highpass, SimpleHighpass,
    Echo, Delay, Flange, Tremolo, Distortion, Normalize, ParamEq, PitchShift,
    Chorus, ItEcho, Compressor, SfxReverb
};
constexpr std::array kRetailBuiltinDsps{
    RetailBuiltinDsp::Oscillator, RetailBuiltinDsp::Lowpass,
    RetailBuiltinDsp::ItLowpass, RetailBuiltinDsp::SimpleLowpass,
    RetailBuiltinDsp::Highpass, RetailBuiltinDsp::SimpleHighpass,
    RetailBuiltinDsp::Echo, RetailBuiltinDsp::Delay, RetailBuiltinDsp::Flange,
    RetailBuiltinDsp::Tremolo, RetailBuiltinDsp::Distortion,
    RetailBuiltinDsp::Normalize, RetailBuiltinDsp::ParamEq,
    RetailBuiltinDsp::PitchShift, RetailBuiltinDsp::Chorus,
    RetailBuiltinDsp::ItEcho, RetailBuiltinDsp::Compressor,
    RetailBuiltinDsp::SfxReverb
};

enum class RetailBuiltinCodec {
    TagReader, Fsb5, Fsb, Vag, Wave, Vorbis, Aiff, Mod, S3m, Xm, It, Midi,
    Dls, Mpeg, Playlist, Raw, UserReader
};
constexpr std::array kRetailBuiltinCodecs{
    RetailBuiltinCodec::TagReader, RetailBuiltinCodec::Fsb5, RetailBuiltinCodec::Fsb,
    RetailBuiltinCodec::Vag, RetailBuiltinCodec::Wave, RetailBuiltinCodec::Vorbis,
    RetailBuiltinCodec::Aiff, RetailBuiltinCodec::Mod, RetailBuiltinCodec::S3m,
    RetailBuiltinCodec::Xm, RetailBuiltinCodec::It, RetailBuiltinCodec::Midi,
    RetailBuiltinCodec::Dls, RetailBuiltinCodec::Mpeg, RetailBuiltinCodec::Playlist,
    RetailBuiltinCodec::Raw, RetailBuiltinCodec::UserReader
};

enum class RetailBuiltinOutput { Ps3, NoSound, NoSoundNonRealtime };
constexpr std::array kRetailBuiltinOutputs{
    RetailBuiltinOutput::Ps3, RetailBuiltinOutput::NoSound,
    RetailBuiltinOutput::NoSoundNonRealtime
};

// Accounting for middleware descriptor registrations. The registry itself
// owns plugin selection; this class only tracks its sound-pool allocations.
class AudioRegistryMemory {
public:
    enum class Kind { Dsp, Codec, Output };

    explicit AudioRegistryMemory(SoundMemoryPool& pool) : pool_(pool) {}
    AudioRegistryMemory(const AudioRegistryMemory&) = delete;
    AudioRegistryMemory& operator=(const AudioRegistryMemory&) = delete;
    ~AudioRegistryMemory() {
        for (auto block : blocks_) pool_.Release(block);
        if (manager_) pool_.Release(*manager_);
    }

    bool Initialize() {
        if (!manager_) manager_ = pool_.Allocate(0x2c0 + 8);
        return manager_.has_value();
    }

    std::optional<std::uint32_t> Register(Kind kind) {
        if (!manager_) return std::nullopt;
        std::uint32_t bytes = 0;
        switch (kind) {
        case Kind::Dsp: bytes = 0x8c + 8; break;
        case Kind::Codec: bytes = 0x84 + 8; break;
        case Kind::Output: bytes = 0xa4 + 8; break;
        }
        auto block = pool_.Allocate(bytes);
        if (block) blocks_.insert(*block);
        return block;
    }

    bool Unregister(std::uint32_t block) {
        if (blocks_.erase(block) != 1) return false;
        return pool_.Release(block);
    }

private:
    SoundMemoryPool& pool_;
    std::optional<std::uint32_t> manager_;
    std::unordered_set<std::uint32_t> blocks_;
};
