#pragma once
#include <string>
#include <chrono>
#include <array>
#include <cstddef>
#include <cstdint>
#include "gmVariable.h"

struct GameSystemState {
    std::array<uint32_t, 624> randomState{};
    // Retail MT19937 twists before its first draw (index 624).
    uint32_t randomIndex = 624;

    GameSystemState() {
        randomState[0] = 1;
        for (uint32_t i = 1; i < randomState.size(); ++i) {
            const uint32_t previous = randomState[i - 1];
            randomState[i] = 0x6c078965u * (previous ^ (previous >> 30)) + i;
        }
    }

    uint32_t NextRandomUInt() {
        if (randomIndex >= randomState.size()) {
            // Retail twists the array in place. In the second loop and the
            // final word, the offset source has already been updated.
            constexpr std::size_t kM = 397;
            constexpr std::size_t kN = 624;
            constexpr uint32_t kUpper = 0x80000000u;
            constexpr uint32_t kLower = 0x7fffffffu;
            constexpr uint32_t kMatrix = 0x9908b0dfu;
            for (std::size_t i = 0; i < kN - kM; ++i) {
                const uint32_t joined = (randomState[i] & kUpper) |
                    (randomState[i + 1] & kLower);
                randomState[i] = randomState[i + kM] ^ (joined >> 1) ^
                    ((joined & 1u) ? kMatrix : 0u);
            }
            for (std::size_t i = kN - kM; i < kN - 1; ++i) {
                const uint32_t joined = (randomState[i] & kUpper) |
                    (randomState[i + 1] & kLower);
                randomState[i] = randomState[i - (kN - kM)] ^ (joined >> 1) ^
                    ((joined & 1u) ? kMatrix : 0u);
            }
            const uint32_t joined = (randomState[kN - 1] & kUpper) |
                (randomState[0] & kLower);
            randomState[kN - 1] = randomState[kM - 1] ^ (joined >> 1) ^
                ((joined & 1u) ? kMatrix : 0u);
            randomIndex = 0;
        }

        uint32_t value = randomState[randomIndex++];
        value ^= value >> 11;
        value ^= (value << 7) & 0x9d2c5680u;
        value ^= (value << 15) & 0xefc60000u;
        value ^= value >> 18;
        return value;
    }

    float NextRandom01() {
        constexpr float kUInt32ToUnit = 2.3283064365386962890625e-10f;
        return static_cast<float>(NextRandomUInt()) * kUInt32ToUnit;
    }

    int NextRandomInteger(int minValue, int maxValue) {
        const uint32_t rangeWord = static_cast<uint32_t>(maxValue) -
            static_cast<uint32_t>(minValue) + 1u;
        const float range = static_cast<float>(static_cast<int32_t>(rangeWord));
        const int32_t offset = static_cast<int32_t>(range * NextRandom01());
        return static_cast<int32_t>(static_cast<uint32_t>(minValue) +
                                    static_cast<uint32_t>(offset));
    }

    // isBeingNice/setIsBeingNice - only draws the "BEING NICE" debug overlay text when this is true, unknown use.
    bool isBeingNice = false;

    int currentTick = 0;

    // isShouldUpdateEntities/setIsShouldUpdateEntities -- retail manager
    // byte +0xda2, checked by the native entity update dispatchers. The
    // PhysicsManager call site does not test this byte; its regular-loop
    // gates are pause (+0x48), loading (+0xf3c), and a separate +0x350 byte
    // whose only startup setter branch is dormant in the traced launch path.
    bool shouldUpdateEntities = true;
    bool nativeFireGroundUpdateSuppressed = false;

    bool isALevelLoaded = false;

    bool isLoadingFlag = false;

    bool debugStopped = false;

    // Retail stores the raw-argument truth value in a global flag.
    bool checkingInfiniteLoops = false;

    bool isInputEnabled = true;

    float simulationSpeed = 1.0f;

    // isAutoLoadLevel/getAutoLoadLevel/getAutoLoadPath/getAutoLoadMode/
    // getAutoLoadArea -- debug "jump straight into a level" getters
    bool isAutoLoadLevel = false;
    std::string autoLoadLevel = "editorTutorial";
    std::string autoLoadPath = "Platformer/levels";
    std::string autoLoadMode;
    int autoLoadArea = 0;

    std::chrono::steady_clock::time_point engineStartTime = std::chrono::steady_clock::now();
    // Retail play time advances by the fixed simulation interval and freezes
    // while GameSystem is paused; it is not wall-clock time.
    float msSincePlayStart = 0.0f;

    float GetMsAlive() const {
        return std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - engineStartTime).count();
    }
    float GetMsSincePlayStart() const {
        return msSincePlayStart;
    }
    void ResetPlayTimer() { msSincePlayStart = 0.0f; }
    void AdvancePlayTimer(float a_deltaMs) {
        // Retail adds the float interval to the float counter in double, then
        // stores the rounded float result.
        msSincePlayStart = static_cast<float>(
            static_cast<double>(msSincePlayStart) + a_deltaMs);
    }

    gmVariable temporaryStorage = gmVariable::s_null;
};
