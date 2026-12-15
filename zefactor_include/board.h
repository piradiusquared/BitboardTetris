#pragma once

#include "constants.h"

#include <array>

using namespace std;

struct BitBoard {
    // Row 0..19: Hidden above ceiling
    // Row 20..21: Visible 10x20 board
    array<uint16_t, Constants::BOARD_ROW> rows = {0};
    array<uint16_t, Constants::BOARD_COL> cols = {0};

    bool is_filled(int col, int row) const;

    bool is_row_full(int r) const;

    void reset();
};