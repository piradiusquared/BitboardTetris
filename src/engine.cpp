/**
 * All gamestate modifying functions and general game logic (no frontend ui)
 * 
 */

#include <stdio.h>
#include <math.h>
#include <algorithm>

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

            if (!is_colliding(state.board, state.currentPiece, direction, testX, testY)) {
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

            if (!is_colliding(state.board, state.currentPiece, direction, testX, testY)) {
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

bool try_rotate(const BitBoard& board, PieceType currentPiece, int rotation, int& pieceX, int& pieceY, int direction)
{
    if (currentPiece == PIECE_O) { // o cannot rotate
        return false;
    }

    int rotateIdx = get_rotate_idx(rotation, direction);
    if (rotateIdx < 8) {
        for (int i = 0; i < 5; i++) {
            RotationVec kick = (currentPiece == PIECE_I) ? KICKS_I[rotateIdx][i] : KICKS_STD[rotateIdx][i];

            int testX = pieceX + kick.x;
            int testY = pieceY + kick.y;

            if (!is_colliding(board, currentPiece, direction, testX, testY)) {
                pieceX = testX;
                pieceY = testY;
                rotation = direction;
                // lastMoveRotate = true;
                // lastKickIdx = i;
                return true;
            }
        }
    } else {
        rotateIdx -= 8;
        int testLimit = 2; // for S, Z, I
        if (currentPiece == PIECE_L || currentPiece == PIECE_J || currentPiece == PIECE_T) {
            testLimit = 6;
        }

        for (int i = 0; i < testLimit; i++) {
            RotationVec kick = KICKS_OE[rotateIdx][i];

            int testX = pieceX + kick.x;
            int testY = pieceY + kick.y;
            if (currentPiece == PIECE_I && i == 1) {
                testX = pieceX + 1; // minor detail in 180 kick table for I piece
            }

            if (!is_colliding(board, currentPiece, direction, testX, testY)) {
                pieceX = testX;
                pieceY = testY;
                rotation = direction;
                // lastMoveRotate = true;
                // lastKickIdx = i;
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

int get_drop_y(const BitBoard& board, PieceType piece, int rot, int x, int y)
{
    int test_y = y;
    while (!is_colliding(board, piece, rot, x, test_y + 1)) {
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

    }
    state.piecesPlaced += 1;
}

void lock_piece_overload(BitBoard& board, PieceType piece, int rot, int x, int y)
{
    const PieceData &data = PIECES[piece];

    int test_y = get_drop_y(board, piece, rot, x, y);

    for (int r = 0; r < 4; r++) {
        uint16_t row_mask = data.shape[rot][r];
        if (row_mask == 0) continue;

        int boardY = test_y + r;
        if (boardY < 0 || boardY >= Constants::BOARD_ROW) continue;

        uint16_t shifted = (x >= 0) ? (row_mask << x) : (row_mask >> (-x));
        board.rows[boardY] |= shifted;

    }
}


int clear_lines(GameState& state)
{
    int lines_cleared = 0;

    // Scan from bottom row (21) up to top row (0)
    for (int r = Constants::BOARD_ROW - 1; r >= 0; r--) {
        if (state.board.is_row_full(r)) {
            if (state.board.garbageRowMask & (1ULL << r)) {
                state.garbageCleared++;
            }
            lines_cleared++;

            // Shift all rows above 'r' down by 1
            for (int y = r; y > 0; y--) {
                // Shift BitBoard row
                state.board.rows[y] = state.board.rows[y - 1];
            }

            uint64_t above = state.board.garbageRowMask & ((1ULL << r) - 1);
            uint64_t below = state.board.garbageRowMask & ~((1ULL << (r + 1)) - 1);
            state.board.garbageRowMask = below | (above << 1);

            // Clear top row (row 0)
            state.board.rows[0] = 0;

            // Re-check current row index (since a new row shifted down into index 'r')
            r++; 
        }
    }
    return lines_cleared;
}

int clear_lines_overload(BitBoard& board, int& garbageCleared)
{
    int lines_cleared = 0;

    // Scan from bottom row (21) up to top row (0)
    for (int r = Constants::BOARD_ROW - 1; r >= 0; r--) {
        if (board.is_row_full(r)) {
            if (board.garbageRowMask & (1ULL << r)) {
                garbageCleared++;
            }
            lines_cleared++;

            // Shift all rows above 'r' down by 1
            for (int y = r; y > 0; y--) {
                // Shift BitBoard row
                board.rows[y] = board.rows[y - 1];
            }

            uint64_t above = board.garbageRowMask & ((1ULL << r) - 1);
            uint64_t below = board.garbageRowMask & ~((1ULL << (r + 1)) - 1);
            board.garbageRowMask = below | (above << 1);

            // Clear top row (row 0)
            board.rows[0] = 0;

            // Re-check current row index (since a new row shifted down into index 'r')
            r++; 
        }
    }
    return lines_cleared;
}

SpinResult check_tspin(const GameState& state, int dropY)
{
    SpinResult res;

    // T-piece center in our 4x4 grid is always (+1, +1)
    int cx = state.pieceX + 1;
    int cy = dropY + 1;

    // 4 diagonal corners ordered clockwise:
    // 0: Top-Left, 1: Top-Right, 2: Bottom-Right, 3: Bottom-Left
    const int dx[4] = { -1,  1,  1, -1 };
    const int dy[4] = { -1, -1,  1,  1 };

    bool cornerOccupied[4] = { false, false, false, false };
    int occupiedCount = 0;

    for (int i = 0; i < 4; i++) {
        int x = cx + dx[i];
        int y = cy + dy[i];

        // Left/Right walls and Floor count as occupied! (Open air above row 0 does not)
        bool outOfBounds = (x < 0 || x >= Constants::BOARD_COL || y >= Constants::BOARD_ROW);
        bool filled      = (y >= 0) && state.board.is_filled(x, y);

        if (outOfBounds || filled) {
            cornerOccupied[i] = true;
            occupiedCount++;
        }
    }

    if (occupiedCount >= 3) {
        res.isSpin = true;

        // Front corners (the 2 corners on the side the T-stem points toward)
        bool front1 = cornerOccupied[state.rotation];
        bool front2 = cornerOccupied[(state.rotation + 1) % 4];

        // Full T-Spin if BOTH front corners are filled, OR if SRS Kick Test #5 (index 4) was used!
        if ((front1 && front2) || state.lastKickIdx == 4) {
            res.isMini = false; // Full T-Spin (TSS / TSD / TST)
        } else {
            res.isMini = true;  // T-Spin Mini
        }
    } else {
        // All-Mini+ / T-Spins+ edge case:
        // If a T-piece has < 3 corners filled but is completely immobile, it counts as a Mini!
        bool immobile =
            is_colliding(state.board, PIECE_T, state.rotation, state.pieceX - 1, dropY) &&
            is_colliding(state.board, PIECE_T, state.rotation, state.pieceX + 1, dropY) &&
            is_colliding(state.board, PIECE_T, state.rotation, state.pieceX, dropY - 1) &&
            is_colliding(state.board, PIECE_T, state.rotation, state.pieceX, dropY + 1);

        if (immobile) {
            res.isSpin = true;
            res.isMini = true;
        }
    }

    return res;
}

SpinResult check_allspin(const GameState& state, int dropY)
{
    SpinResult res;
     bool immobile = // can make this modular
        is_colliding(state.board, state.currentPiece, state.rotation, state.pieceX - 1, dropY) &&
        is_colliding(state.board, state.currentPiece, state.rotation, state.pieceX + 1, dropY) &&
        is_colliding(state.board, state.currentPiece, state.rotation, state.pieceX, dropY - 1) &&
        is_colliding(state.board, state.currentPiece, state.rotation, state.pieceX, dropY + 1);

    if (immobile) {
        res.isSpin = true;
        res.isMini = true;
    }
    return res;
}

int calculate_attack(GameState& state, int linesCleared, SpinResult spinResult, bool isAllClear, bool clearedGarbage)
{
    if (linesCleared == 0) {
        // only breaks combo
        state.attackState.combo = -1;
        return 0;
    }

    state.attackState.combo++;
    bool b2bEligible = (linesCleared == 4) || spinResult.isSpin || isAllClear;

    // Base Attack Table
    int base = 0;
    if (spinResult.isSpin) {
        if (spinResult.isMini) {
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
        state.attackState.b2bChain++;
        if (state.attackState.b2bChain >= 2) {
            base += 1; // Standard +1 B2B bonus
        }
    } else {
        // Normal Single/Double/Triple breaks B2B (release TETR.IO S2 Surge if chain >= 3)
        if (state.attackState.b2bChain >= 4) {
            surgeBonus = state.attackState.b2bChain;
        }
        state.attackState.b2bChain = 0;
    }

    // Combo Multiplier
    int totalAttack = 0;
    if (base == 0) {
        // Singles use a gentle logarithmic scale during combos
        totalAttack = (int)floor(log1p(1.25 * state.attackState.combo));
    } else {
        float multiplier = 1.0f + (0.25f * state.attackState.combo);
        totalAttack = (int)floor(base * multiplier);
    }

    bool isQuadOrSpin = (linesCleared == 4) || spinResult.isSpin;

    if (clearedGarbage && isQuadOrSpin) {
        totalAttack += 1;
    }

    // Add Surge & Perfect Clear Bonus
    totalAttack += surgeBonus;
    if (isAllClear) {
        totalAttack += 5; // S2 all clear
    }

    return totalAttack;    
}

int calculate_attack_overload(AttackState& attackState, int linesCleared, SpinResult spinResult, bool isAllClear, bool clearedGarbage) // add cleared garbage later
{
    if (linesCleared == 0) {
        // only breaks combo
        attackState.combo = -1;
        return 0;
    }

    attackState.combo++;
    bool b2bEligible = (linesCleared == 4) || spinResult.isSpin || isAllClear;

    // Base Attack Table
    int base = 0;
    if (spinResult.isSpin) {
        if (spinResult.isMini) {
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
        attackState.b2bChain++;
        if (attackState.b2bChain >= 2) {
            base += 1; // Standard +1 B2B bonus
        }
    } else {
        // Normal Single/Double/Triple breaks B2B (release TETR.IO S2 Surge if chain >= 3)
        if (attackState.b2bChain >= 4) {
            surgeBonus = attackState.b2bChain;
        }
        attackState.b2bChain = 0;
    }

    // Combo Multiplier
    int totalAttack = 0;
    if (base == 0) {
        // Singles use a gentle logarithmic scale during combos
        totalAttack = (int)floor(log1p(1.25 * attackState.combo));
    } else {
        float multiplier = 1.0f + (0.25f * attackState.combo);
        totalAttack = (int)floor(base * multiplier);
    }

    bool isQuadOrSpin = (linesCleared == 4) || spinResult.isSpin;

    if (clearedGarbage && isQuadOrSpin) {
        totalAttack += 1;
    }

    // Add Surge & Perfect Clear Bonus
    totalAttack += surgeBonus;
    if (isAllClear) {
        totalAttack += 5; // S2 all clear
    }

    return totalAttack;    
}


/**
 * Must sync colour board after use
 */
int push_garbage_lines(GameState& state, int count, int hole_col)
{
    for (int i = 0; i < count; i++) {
        if (state.board.rows[0] != 0) { // prevent buffer overflow (i.e. side blocks pushed beyond row 40)
            state.isGameOver = true;
            return i;
        }
        // Shift all rows UPWARDS (towards row 0 ceiling)
        for (int r = 0; r < Constants::BOARD_ROW - 1; r++) {
            state.board.rows[r] = state.board.rows[r + 1];
        }
        state.board.garbageRowMask = (state.board.garbageRowMask >> 1) | (1ULL << (Constants::BOARD_ROW - 1));

        // Generate Bitmask for 9 filled blocks + 1 hole at hole_col
        uint16_t garbage_mask = Constants::ROW_MASK & ~(1 << hole_col);
        state.board.rows[Constants::BOARD_ROW - 1] = garbage_mask;
    }

    return count;
}


ResolveResult resolve_garbage_and_attack(GameState& state, GameState& opponentState, int linesCleared, int attackSent) {
    ResolveResult res;

    if (linesCleared > 0) {
        // Season 2 Opener Phase: first 14 placed pieces cancel at 2x power!
        bool inOpenerPhase = (state.piecesPlaced <= 14);
        int cancelRemaining = inOpenerPhase ? (attackSent * 2) : attackSent;
        int cancelledTotal = 0;

        while (cancelRemaining > 0 && !state.incGarbage.empty()) {
            GarbagePacket& front = state.incGarbage.front();
            if (cancelRemaining >= front.lines) {
                cancelRemaining -= front.lines;
                cancelledTotal += front.lines;
                state.incGarbage.pop_front();
            } else {
                front.lines -= cancelRemaining;
                cancelledTotal += cancelRemaining;
                cancelRemaining = 0;
            }
        }

        // Subtract only the actual attack spent cancelling (ceil(cancelled / 2) in opener phase)
        int attackUsed = inOpenerPhase ? ((cancelledTotal + 1) / 2) : cancelledTotal;
        int leftover = std::max(0, attackSent - attackUsed);

        if (leftover > 0) {
            int hole = pick_garbage_column(opponentState);
            opponentState.incGarbage.push_back({ leftover, hole, 0.5f });
            res.sent = leftover;
        }
        return res;
    } else {
        // Dynamic garbage cap: starts at 4, ramps up to 8 over ~2 minutes
        int capRemaining = 4 + (int)std::min(4.0f, state.matchTime / 30.0f);

        while (capRemaining > 0 && !state.incGarbage.empty()) {
            GarbagePacket& front = state.incGarbage.front();
            if (front.delayTimer > 0.0f) break;

            int linesToTank = std::min(front.lines, capRemaining);
            int pushed = push_garbage_lines(state, linesToTank, front.hole_col);

            res.tanked += pushed;
            if (state.isGameOver) break;

            front.lines -= pushed;
            capRemaining -= pushed;
            if (front.lines == 0) state.incGarbage.pop_front();
        }
        return res;
    }
}

// int resolve_garbage_and_attack(GameState& state, GameState& opponentState, int linesCleared, int attackSent)
// {
//     if (linesCleared > 0) {
//         // Cancel our own incoming garbage first (FIFO)
//         while (attackSent > 0 && !state.incGarbage.empty()) {
//             GarbagePacket& front = state.incGarbage.front();
//             if (attackSent >= front.lines) {
//                 attackSent -= front.lines;
//                 state.incGarbage.pop_front();
//             } else {
//                 front.lines -= attackSent;
//                 attackSent = 0;
//             }
//         }

//         // Send leftover lines to opponent as ONE clean packet (shared hole_col)
//         if (attackSent > 0) {
//             int hole = rand() % Constants::BOARD_COL;
//             opponentState.incGarbage.push_back({ attackSent, hole, 0.5f });
//         }
//         return 0;
//     } else {
//         // No lines cleared -> Tank ready garbage up to the 8-line per-piece cap!
//         int capRemaining = 8;
//         int totalTanked = 0;

//         while (capRemaining > 0 && !state.incGarbage.empty()) {
//             GarbagePacket& front = state.incGarbage.front();

//             // Stop if the front packet is still traveling in the buffer
//             if (front.delayTimer > 0.0f) break;

//             int linesToTank = std::min(front.lines, capRemaining);
//             int pushed = push_garbage_lines(state, linesToTank, front.hole_col);
            
//             totalTanked += pushed;
//             if (state.isGameOver) break;

//             front.lines -= pushed;
//             capRemaining -= pushed;

//             if (front.lines == 0) {
//                 state.incGarbage.pop_front();
//             }
//         }

//         return totalTanked;
//     }
// }

void update_garbage_timers(GameState& state, float dt)
{
    for (auto& packet : state.incGarbage) {
        if (packet.delayTimer > 0.0f) {
            packet.delayTimer = std::max(0.0f, packet.delayTimer - dt);
        }
    }
}

bool is_completely_above_visible(GameState& state, int dropY)
{
    const PieceData& data = PIECES[state.currentPiece];

    constexpr uint16_t CENTER_4_MASK = 0b0001111000; // check only middle 4 rows
    bool centre = false;

    for (int r = 0; r < 4; r++) {
        uint16_t row_mask = data.shape[state.rotation][r];
        if (row_mask == 0) {
            continue;
        }
        if (dropY + r >= 20) {
            return false;
        }
        
        uint16_t shifted = (state.pieceX >= 0) ? (row_mask << state.pieceX) : (row_mask >> (-state.pieceX));
        if (shifted & CENTER_4_MASK) {
            centre = true;
        }
    }

    return centre;
}

/**
 * Helper for fillBag. Randomises numbers 0 through 6
 */
void swap(int *a, int *b)
{
    int temp = *a;
    *a = *b;
    *b = temp;
}

/**
 * Fisher yates shuffle for bag randomisation.
 */
void fillBag(GameState& state)
{
    int temp[7] = {0, 1, 2, 3, 4, 5, 6};


    for (int i = 6; i > 0; i--) {
        int j = rand() % (i + 1);
        swap(&temp[i], &temp[j]);   
    }

    for (int i : temp) {
        state.bag.push_back((PieceType) i);
    }
}

bool is_board_empty(GameState& state)
{
    for (int r = 0; r < Constants::BOARD_ROW; r++) {
        if (state.board.rows[r] != 0) return false;
    }
    return true;
}

bool is_board_empty(BitBoard& board)
{
    for (int r = 0; r < Constants::BOARD_ROW; r++) {
        if (board.rows[r] != 0) return false;
    }
    return true;
}

bool BitBoard::is_filled(int col, int row) const {
    if (col < 0 || col >= Constants::BOARD_COL || row < 0 || row >= Constants::BOARD_ROW) return false;
    return (rows[row] & (1 << col)) != 0;
}

bool BitBoard::is_row_full(int r) const {
    return rows[r] == 0b1111111111;
}

void BitBoard::reset() {
    rows = {0};
    cols = {0};
}

GameState init_state(uint64_t seed)
{
    GameState state = {0};
    state.board.reset(); // reset the board
    state.rng.init(seed);

    // fillBag(state);
    // fillBag(state);
    // state.currentPiece = state.bag.front();
    // state.bag.pop_front();
    fill_bag_tetrio(state);
    fill_bag_tetrio(state);

    state.currentPiece = state.bag.front();
    state.bag.pop_front();

    state.pieceX = 3;
    state.pieceY = 18;
    state.rotation = 0;

    state.attackState = {0};

    return state;
}

void reset_state(GameState& state, uint64_t seed)
{
    state.board.reset();
    state.rng.init(seed);

    state.lastMoveRotate = false;
    state.lastKickIdx = 0;

    state.holdPiece = PieceType::PIECE_N;
    state.canHold = true;
    state.bag.clear();

    // fillBag(state);
    // fillBag(state);
    fill_bag_tetrio(state);
    fill_bag_tetrio(state);
    state.currentPiece = state.bag.front();
    state.bag.pop_front();
    state.pieceX = 3;
    state.pieceY = 18;
    state.rotation = 0;


    state.attackState = AttackState{};
    state.incGarbage.clear();

    state.piecesPlaced = 0;
    state.totalAttack = 0;
    state.garbageCleared = 0;

    state.isGameOver = false;
    state.matchTime = 0.0f;
}




// --- Overload functions ---

bool try_rotate(const BitBoard& board, PieceType currentPiece, int rotation, int& pieceX, int& pieceY, int direction, int& outKickIdx)
{
    if (currentPiece == PIECE_O) { // o cannot rotate
        return false;
    }

    int rotateIdx = get_rotate_idx(rotation, direction);
    if (rotateIdx < 8) {
        for (int i = 0; i < 5; i++) {
            RotationVec kick = (currentPiece == PIECE_I) ? KICKS_I[rotateIdx][i] : KICKS_STD[rotateIdx][i];

            int testX = pieceX + kick.x;
            int testY = pieceY + kick.y;

            if (!is_colliding(board, currentPiece, direction, testX, testY)) {
                pieceX = testX;
                pieceY = testY;
                rotation = direction;
                return true;
                outKickIdx = i;
            }
        }
    } else {
        rotateIdx -= 8;
        outKickIdx = 0;
        int testLimit = 2; // for S, Z, I
        if (currentPiece == PIECE_L || currentPiece == PIECE_J || currentPiece == PIECE_T) {
            testLimit = 6;
        }

        for (int i = 0; i < testLimit; i++) {
            RotationVec kick = KICKS_OE[rotateIdx][i];

            int testX = pieceX + kick.x;
            int testY = pieceY + kick.y;
            if (currentPiece == PIECE_I && i == 1) {
                testX = pieceX + 1; // minor detail in 180 kick table for I piece
            }

            if (!is_colliding(board, currentPiece, direction, testX, testY)) {
                pieceX = testX;
                pieceY = testY;
                rotation = direction;
                return true;
            }
        }
    }
    return false;
}

SpinResult check_tspin_overload(const BitBoard& board, int rotation, int pieceX, int dropY, int lastKickIdx)
{
    SpinResult res;

    // T-piece center in our 4x4 grid is always (+1, +1)
    int cx = pieceX + 1;
    int cy = dropY + 1;

    // 4 diagonal corners ordered clockwise:
    // 0: Top-Left, 1: Top-Right, 2: Bottom-Right, 3: Bottom-Left
    const int dx[4] = { -1,  1,  1, -1 };
    const int dy[4] = { -1, -1,  1,  1 };

    bool cornerOccupied[4] = { false, false, false, false };
    int occupiedCount = 0;

    for (int i = 0; i < 4; i++) {
        int x = cx + dx[i];
        int y = cy + dy[i];

        // Left/Right walls and Floor count as occupied! (Open air above row 0 does not)
        bool outOfBounds = (x < 0 || x >= Constants::BOARD_COL || y >= Constants::BOARD_ROW);
        bool filled      = (y >= 0) && board.is_filled(x, y);

        if (outOfBounds || filled) {
            cornerOccupied[i] = true;
            occupiedCount++;
        }
    }

    if (occupiedCount >= 3) {
        res.isSpin = true;

        // Front corners (the 2 corners on the side the T-stem points toward)
        bool front1 = cornerOccupied[rotation];
        bool front2 = cornerOccupied[(rotation + 1) % 4];

        // Full T-Spin if BOTH front corners are filled, OR if SRS Kick Test #5 (index 4) was used!
        if ((front1 && front2) || lastKickIdx == 4) {
            res.isMini = false; // Full T-Spin (TSS / TSD / TST)
        } else {
            res.isMini = true;  // T-Spin Mini
        }
    } else {
        // All-Mini+ / T-Spins+ edge case:
        // If a T-piece has < 3 corners filled but is completely immobile, it counts as a Mini!
        bool immobile =
            is_colliding(board, PIECE_T, rotation, pieceX - 1, dropY) &&
            is_colliding(board, PIECE_T, rotation, pieceX + 1, dropY) &&
            is_colliding(board, PIECE_T, rotation, pieceX, dropY - 1) &&
            is_colliding(board, PIECE_T, rotation, pieceX, dropY + 1);

        if (immobile) {
            res.isSpin = true;
            res.isMini = true;
        }
    }

    return res;
}

SpinResult check_allspin_overload(const BitBoard& board, PieceType currentPiece, int rotation, int pieceX, int dropY)
{
    SpinResult res;
     bool immobile = // can make this modular
        is_colliding(board, currentPiece, rotation, pieceX - 1, dropY) &&
        is_colliding(board, currentPiece, rotation, pieceX + 1, dropY) &&
        is_colliding(board, currentPiece, rotation, pieceX, dropY - 1) &&
        is_colliding(board, currentPiece, rotation, pieceX, dropY + 1);

    if (immobile) {
        res.isSpin = true;
        res.isMini = true;
    }
    return res;
}


// --- TETRIO exporting ---

void TetrioRNG::init(int64_t seed) {
    int64_t s = seed % 2147483647LL;
    if (s <= 0) s += 2147483646LL;
    t = (uint64_t)s;
}

uint64_t TetrioRNG::next() {
    t = (16807ULL * t) % 2147483647ULL;
    return t;
}

double TetrioRNG::next_float() {
    return double(next() - 1) / 2147483646.0;
}

void fill_bag_tetrio( GameState& state) {
    PieceType pieces[7] = {
        PIECE_Z, PIECE_L, PIECE_O, PIECE_S, PIECE_I, PIECE_J, PIECE_T
    };
    for (int i = 6; i > 0; i--) {
        int r = (int)(state.rng.next_float() * (i + 1));
        std::swap(pieces[i], pieces[r]);
    }
    for (int i = 0; i < 7; i++) {
        state.bag.push_back(pieces[i]);
    }
}


int pick_garbage_column(GameState& receiver) {
    if (receiver.lastGarbageCol < 0) {
        receiver.lastGarbageCol = (int)(receiver.garbageRng.next_float() * Constants::BOARD_COL);
        return receiver.lastGarbageCol;
    }

    // Pick uniformly from the other 9 columns (0..8, shifting past lastGarbageCol)
    int col = (int)(receiver.garbageRng.next_float() * (Constants::BOARD_COL - 1));
    if (col >= receiver.lastGarbageCol) {
        col++;
    }
    receiver.lastGarbageCol = col;
    return col;
}