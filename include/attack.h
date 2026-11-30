#pragma once

#include "constants.h"
#include "board.h"

using namespace Constants;

int calculate_attack(AttackStatePlayer& state, int linesCleared, bool isSpin, bool isMini, bool isAllClear);

void push_garbage_lines(
    BitBoard& board, 
    uint8_t color_board[BOARD_ROW][BOARD_COL], 
    int count, 
    int hole_col, 
    uint8_t garbage_color_id = TEST_COLOR_ID
);

void resolve_garbage_and_attack(
    BitBoard& myBoard,
    uint8_t myColors[BOARD_ROW][BOARD_COL],
    AttackStatePlayer& myState,
    AttackStatePlayer& opponentState,
    int linesCleared,
    int attackGenerated
);