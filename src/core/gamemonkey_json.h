#pragma once
#include "gmVariable.h"
#include <string_view>

enum class GameMonkeyJsonMode { Save, Network, Leaderboard };

struct GameMonkeyJsonResult {
    gmVariable table;
    bool parseError;
};

GameMonkeyJsonResult ParseGameMonkeyJson(gmMachine& machine, std::string_view bytes, GameMonkeyJsonMode mode);
