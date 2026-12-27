#pragma once

#include "constants.h"
#include "engine.h"

#include <vector>

struct Movement {
    int x;
    int y;
    int r;
};

void to_col_major(const std::array<uint16_t, Constants::BOARD_ROW>& rows, std::array<uint32_t, Constants::BOARD_COL>& cols);

int max_height(const std::array<uint32_t, Constants::BOARD_COL> cols);

std::vector<Movement> moveSearch(GameState& state);

float evaluate_move(const GameState& afterLock, int linesCleared, int garbageClearedNow);
