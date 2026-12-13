/**
 * All gamestate modifying functions and general game logic (no frontend ui)
 * 
 */

#include "constants.h"
#include "engine.h"

// is colliding


bool is_colliding(const GameState& state)
{
    return is_colliding(state.board, state.currentPiece, state.rotation, state.pieceX, state.pieceY);
}
/**
 * Checks for collisions
 */
bool is_colliding(const BitBoard& board, PieceType currentPiece, int rotation, int pieceX, int pieceY) 
{
    const PieceData& data = PIECES[currentPiece];

    for (int r = 0; r < 4; r++) {
        uint16_t row_mask = data.shape[rotation][r];
        if (row_mask == 0) continue; // Skip empty piece rows

        int boardY = pieceY + r;

        // Vertical Out-of-Bounds Check (Floor / Upper Ceiling)
        if (boardY < 0 || boardY >= Constants::BOARD_ROW) return true;

        // Left Wall Collision Check (pieceX < 0)
        if (pieceX < 0) {
            // Mask out bits that spill past Column 0 to the left
            // e.g. if pieceX = -1, check if bit 0 is set: ((1 << 1) - 1) = 0b0001
            uint16_t left_overflow_mask = (1 << (-pieceX)) - 1;
            if (row_mask & left_overflow_mask) return true; // Collision!
        }

        // Shift Piece Row to Board Column Position
        uint16_t shifted = (pieceX >= 0) ? (row_mask << pieceX) : (row_mask >> (-pieceX));

        // Right Wall Collision Check (bits spilled past Column 9)
        if (shifted & ~Constants::ROW_MASK) return true;

        // Placed Minos Overlap Check
        if (board.rows[boardY] & shifted) return true;
    }

    return false; // Valid placement
}

int get_rotate_idx(int from, int to) 
{
    if (from == 0 && to == 1) return 0; // 0 -> R
    if (from == 1 && to == 0) return 1; // R -> 0
    if (from == 1 && to == 2) return 2; // R -> 2
    if (from == 2 && to == 1) return 3; // 2 -> R
    if (from == 2 && to == 3) return 4; // 2 -> L
    if (from == 3 && to == 2) return 5; // L -> 2
    if (from == 3 && to == 0) return 6; // L -> 0
    if (from == 0 && to == 3) return 7; // 0 -> L

    if (from == 0 && to == 2) return 8; // 0 -> 2
    if (from == 1 && to == 3) return 9; // R -> L
    if (from == 2 && to == 0) return 10; // 2 -> 0
    if (from == 3 && to == 1) return 11; // L -> R

    return -1; // shouldnt happen
}

bool try_rotate(GameState& state, int direction)
{
    if (state.currentPiece == PIECE_O) { // o cannot rotate
        return false;
    }

    int rotateIdx = get_rotate_idx(state.rotation, direction);
    if (rotateIdx < 8) {
        for (int i = 0; i < 5; i++) {
            RotationVec kick = (state.currentPiece == PIECE_I) ? KICKS_I[rotateIdx][i] : KICKS_STD[rotateIdx][i];

            int testX = state.pieceX + kick.x;
            int testY = state.pieceY + kick.y;

            if (!is_colliding(state)) {
                state.pieceX = testX;
                state.pieceY = testY;
                state.rotation = direction;
                state.lastMoveRotate = true;
                state.lastKickIdx = i;
                return true;
            }
        }
    } else {
        rotateIdx -= 8;
        int testLimit = 2; // for S, Z, I
        if (state.currentPiece == PIECE_L || state.currentPiece == PIECE_J || state.currentPiece == PIECE_T) {
            testLimit = 6;
        }

        for (int i = 0; i < testLimit; i++) {
            RotationVec kick = KICKS_OE[rotateIdx][i];

            int testX = state.pieceX + kick.x;
            int testY = state.pieceY + kick.y;
            if (state.currentPiece == PIECE_I && i == 1) {
                testX = state.pieceX + 1; // minor detail in 180 kick table for I piece
            }

            if (!is_colliding(state.board, state.currentPiece, state.rotation, testX, testY)) {
                state.pieceX = testX;
                state.pieceY = testY;
                state.rotation = direction;
                state.lastMoveRotate = true;
                state.lastKickIdx = i;
                return true;
            }
        }
    }
    return false;
}

int get_drop_y(const GameState& state)
{
    int test_y = state.pieceY;
    while (!is_colliding(state.board, state.currentPiece, state.rotation, state.pieceX, test_y + 1)) {
        test_y++;
    }
    return test_y;
}

/**
 * Locks piece into bitboard
 * 
 * Must sync with colourboard after function call
 */
void lock_piece(GameState& state)
{
    const PieceData &data = PIECES[state.currentPiece];

    int test_y = get_drop_y(state);

    for (int r = 0; r < 4; r++) {
        uint16_t row_mask = data.shape[state.rotation][r];
        if (row_mask == 0) continue;

        int boardY = test_y + r;
        if (boardY < 0 || boardY >= Constants::BOARD_ROW) continue;

        // Write to BitBoard using Bitwise OR (|=)
        uint16_t shifted = (state.pieceX >= 0) ? (row_mask << state.pieceX) : (row_mask >> (-state.pieceX));
        state.board.rows[boardY] |= shifted;

        // Write to Color Grid
        // for (int c = 0; c < 4; c++) {
        //     if (row_mask & (1 << c)) {
        //         int boardX = state.pieceX + c;
        //         if (boardX >= 0 && boardX < Constants::BOARD_COL) {
        //             color_board[boardY][boardX] = (uint8_t)(type);
        //         }
        //     }
        // }
    }
    state.piecesPlaced += 1;
}
