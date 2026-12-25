
#include "constants.h"
#include "board.h"

#include <cmath>
#include <iostream>

using namespace Constants;

int calculate_attack(AttackStatePlayer& state, int linesCleared, bool isSpin, bool isMini, bool isAllClear) {
    if (linesCleared == 0) {
        // only breaks combo
        state.combo = -1;
        return 0;
    }

    state.combo++;
    bool b2bEligible = (linesCleared == 4) || isSpin || isAllClear;

    // Base Attack Table
    int base = 0;
    if (isSpin) {
        if (isMini) {
            base = (linesCleared == 2) ? 1 : 0; // Mini Single=0, Mini Double=1
        } else {
            if (linesCleared == 1) base = 2;      // TSS
            else if (linesCleared == 2) base = 4; // TSD
            else if (linesCleared == 3) base = 6; // TST
        }
    } else {
        if (linesCleared == 1) base = 0;      // Single
        else if (linesCleared == 2) base = 1; // Double
        else if (linesCleared == 3) base = 2; // Triple
        else if (linesCleared == 4) base = 4; // Quad
    }

    // Back-to-Back Bonus (+1 when chaining)
    int surgeBonus = 0;
    if (b2bEligible) {
        state.b2bCount++;
        if (state.b2bCount >= 2) {
            base += 1; // Standard +1 B2B bonus
        }
    } else {
        // Normal Single/Double/Triple breaks B2B (release TETR.IO S2 Surge if chain >= 3)
        if (state.b2bCount >= 4) {
            surgeBonus = state.b2bCount;
        }
        state.b2bCount = 0;
    }

    // Combo Multiplier
    int totalAttack = 0;
    if (base == 0) {
        // Singles use a gentle logarithmic scale during combos
        totalAttack = (int)floor(log1p(1.25 * state.combo));
    } else {
        float multiplier = 1.0f + (0.25f * state.combo);
        totalAttack = (int)floor(base * multiplier);
    }

    // Add Surge & Perfect Clear Bonus
    totalAttack += surgeBonus;
    if (isAllClear) {
        totalAttack += 5; // TETR.IO S2 All Clear bonus
    }

    return totalAttack;
}

void push_garbage_lines(
    BitBoard& board, 
    uint8_t color_board[BOARD_ROW][BOARD_COL], 
    int count, 
    int hole_col, 
    uint8_t garbage_color_id = TEST_COLOR_ID //TODO: change test colour id
) {
    if (board.rows[0] != 0) { // prevent buffer overflow (i.e. side blocks pushed beyond row 40)
        printf("game over\n");
        exit(1);
    }
    for (int i = 0; i < count; i++) {
        // Shift all rows UPWARDS (towards row 0 ceiling)
        for (int r = 0; r < BOARD_ROW - 1; r++) {
            board.rows[r] = board.rows[r + 1];
            for (int c = 0; c < BOARD_COL; c++) {
                color_board[r][c] = color_board[r + 1][c];
            }
        }

        // Generate Bitmask for 9 filled blocks + 1 hole at hole_col
        uint16_t garbage_mask = ROW_MASK & ~(1 << hole_col);
        board.rows[BOARD_ROW - 1] = garbage_mask;

        // Assign GRAY color to garbage row (leaving hole_col empty)
        for (int c = 0; c < BOARD_COL; c++) {
            if (c == hole_col) {
                color_board[BOARD_ROW - 1][c] = EMPTY_COLOR_ID; // 7 (Black)
            } else {
                color_board[BOARD_ROW - 1][c] = garbage_color_id; // GRAY
            }
        }
    }
}

void resolve_garbage_and_attack(
    BitBoard& myBoard,
    uint8_t myColors[BOARD_ROW][BOARD_COL],
    AttackStatePlayer& myState,
    AttackStatePlayer& opponentState,
    int linesCleared,
    int attackGenerated
) {
    if (linesCleared > 0) {
        // Cancel our own incoming garbage first (FIFO)
        while (attackGenerated > 0 && !myState.incGarbage.empty()) {
            GarbagePacket& front = myState.incGarbage.front();
            if (attackGenerated >= front.lines) {
                attackGenerated -= front.lines;
                myState.incGarbage.pop_front();
            } else {
                front.lines -= attackGenerated;
                attackGenerated = 0;
            }
        }

        // 2. Send leftover lines to opponent as ONE clean packet (shared hole_col)
        if (attackGenerated > 0) {
            int hole = rand() % BOARD_COL;
            opponentState.incGarbage.push_back({ attackGenerated, hole, 0.5f });
        }
    } else {
        // No lines cleared -> Tank ready garbage up to the 8-line per-piece cap!
        int capRemaining = 8;

        while (capRemaining > 0 && !myState.incGarbage.empty()) {
            GarbagePacket& front = myState.incGarbage.front();

            // Stop if the front packet is still traveling in the buffer
            if (front.delayTimer > 0.0f) break;

            int linesToTank = min(front.lines, capRemaining);
            push_garbage_lines(myBoard, myColors, linesToTank, front.hole_col);

            front.lines -= linesToTank;
            capRemaining -= linesToTank;

            if (front.lines == 0) {
                myState.incGarbage.pop_front();
            }
        }
    }
}