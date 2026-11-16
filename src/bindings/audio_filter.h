#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace OpenEggAudio {

enum class FilterType { LowPass = 3, TrackerLowPass = 4, HighPass = 5, SimpleLowPass = 18 };

class Filter {
public:
    Filter(FilterType type, int sampleRate) : type_(type), sampleRate_(sampleRate) {
        UpdateCoefficients();
    }

    void SetParameter(int id, double value) {
        if (!std::isfinite(value)) return;
        if (id == 0)
            targetCutoff_ = std::clamp(value, 10.0, 22000.0);
        else if (id == 1)
            targetResonance_ = std::clamp(value, 1.0, type_ == FilterType::TrackerLowPass ? 127.0 : 10.0);
        else
            return;
        if (type_ != FilterType::LowPass && type_ != FilterType::HighPass) {
            cutoff_ = targetCutoff_;
            resonance_ = targetResonance_;
            UpdateCoefficients();
        }
    }

    void Apply(std::vector<float>& stereo) {
        if (bypassed) return;
        if (type_ == FilterType::LowPass || type_ == FilterType::HighPass) {
            for (size_t i = 0; i + 1 < stereo.size(); i += 2) {
                AdvanceParameters();
                for (size_t channel = 0; channel < 2; ++channel) {
                    const double sample = stereo[i + channel];
                    stereo[i + channel] = static_cast<float>(type_ == FilterType::LowPass
                        ? ApplyLowPass(sample, channel) : ApplyHighPass(sample, channel));
                }
            }
            return;
        }
        const size_t stageCount = type_ == FilterType::TrackerLowPass ? 1 : 2;
        for (size_t i = 0; i < stereo.size(); ++i) {
            double sample = stereo[i];
            for (size_t j = 0; j < stageCount; ++j) {
                auto& stage = stages_[j];
                auto& delay = stage.delay[i % 2];
                const double out = stage.b0 * sample + delay[0];
                delay[0] = stage.b1 * sample - stage.a1 * out + delay[1];
                delay[1] = stage.b2 * sample - stage.a2 * out;
                sample = out;
            }
            stereo[i] = static_cast<float>(sample);
        }
    }

    bool bypassed = false;

private:
    double ApplyLowPass(double sample, size_t channel) {
        double value = sample * stages_[0].b0 * stages_[1].b0;
        for (auto& stage : stages_) {
            auto& history = stage.delay[channel];
            const double next = value - stage.a1 * history[0] - stage.a2 * history[1];
            value = next + 2 * history[0] + history[1];
            history[1] = history[0];
            history[0] = next;
        }
        return value;
    }

    double ApplyHighPass(double sample, size_t channel) {
        auto& stage = stages_[0];
        auto& input = previousInput_[channel];
        auto& output = stage.delay[channel];
        const double value = stage.b0 * (sample - 2 * input[0] + input[1])
                           - stage.a1 * output[0] - stage.a2 * output[1];
        input[1] = input[0];
        input[0] = sample;
        output[1] = output[0];
        output[0] = value;
        return value;
    }

    void AdvanceParameters() {
        if (cutoff_ == targetCutoff_ && resonance_ == targetResonance_) return;
        const double cutoffStep = 10 + cutoff_ / 100;
        cutoff_ += std::clamp(targetCutoff_ - cutoff_, -cutoffStep, cutoffStep);
        resonance_ += std::clamp(targetResonance_ - resonance_, -1.0, 1.0);

        const double firstGain = stages_[0].b0;
        const double secondGain = stages_[1].b0;
        UpdateCoefficients();
        if (type_ != FilterType::LowPass) return;
        // The input section stores its two delays in the gain units of
        // the two pole pairs. Retuning changes those units mid-stream.
        for (auto& history : stages_[0].delay) {
            history[0] *= stages_[0].b0 / firstGain;
            history[1] *= stages_[1].b0 / secondGain;
        }
    }

    void UpdateCoefficients() {
        constexpr double pi = 3.14159265358979323846;
        const double angle = 2 * pi * cutoff_ / sampleRate_;
        if (type_ == FilterType::TrackerLowPass) {
            const double r = 1 / angle;
            const double damping = std::pow(10.0, -0.009375 * resonance_);
            const double d = 2 * (r + 1) * damping - 1;
            const double e = r * r;
            const double gain = 1 / (1 + d + e);
            auto& stage = stages_[0];
            // The PS3 silences small feedforward coefficients. The cutoff
            // at which this happens therefore varies with resonance.
            stage.b0 = gain < 0.00001 ? 0 : gain;
            stage.a1 = -(d + 2 * e) * gain;
            stage.a2 = e * gain;
            // At very low cutoff and high resonance, retail makes both
            // poles coincide at 1 rather than leaving them just inside it.
            if (-stage.a1 > 1.999f && stage.a2 > 0.999f) {
                stage.a1 = -2;
                stage.a2 = 1;
            }
            return;
        }
        if (type_ == FilterType::SimpleLowPass) {
            // Two identical RC stages. Above two radians per sample, the
            // measured pole falls linearly to zero at the maximum cutoff.
            const double pole = angle <= 2 ? 1 / (1 + angle)
                : (22000 - cutoff_) / (22000 - sampleRate_ / pi) / 3;
            for (auto& stage : stages_) {
                stage.b0 = 1 - pole;
                stage.a1 = -pole;
            }
            return;
        }
        const double cosine = std::cos(angle);
        const bool lowPass = type_ == FilterType::LowPass;
        for (size_t i = 0; i < (lowPass ? 2u : 1u); ++i) {
            // Measured PS3 low-pass poles are a fourth-order Butterworth pair.
            // High-pass has one pole pair with Q equal to the supplied resonance.
            const double damping = lowPass ? std::cos((3 - 2 * i) * pi / 8) : 0.5;
            const double alpha = std::sin(angle) * damping / resonance_;
            const double scale = 1 / (1 + alpha);
            auto& stage = stages_[i];
            stage.b0 = 0.5 * (lowPass ? 1 - cosine : 1 + cosine) * scale;
            stage.b1 = (lowPass ? 2 : -2) * stage.b0;
            stage.b2 = stage.b0;
            stage.a1 = -2 * cosine * scale;
            stage.a2 = (1 - alpha) * scale;
        }
    }

    struct Stage {
        double b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        std::array<std::array<double, 2>, 2> delay{};
    };
    std::array<Stage, 2> stages_{};
    std::array<std::array<double, 2>, 2> previousInput_{};
    FilterType type_;
    int sampleRate_;
    double cutoff_ = 5000, resonance_ = 1;
    double targetCutoff_ = 5000, targetResonance_ = 1;
};

} // namespace OpenEggAudio
