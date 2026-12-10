#include <iostream>
#include <cstdlib>
#include <cstdint>
#include <array>
#include <deque>
#include <time.h>
#include <algorithm>
#include <cmath>

#include "raylib.h"

#include "constants.h"
#include "board.h"
#include "render.h"
#include "attack.h"

using namespace std;
using namespace Constants;

/**
 * 1: R
 * 2: 2
 * 3: L
 * 0: 0
 */

int get_rotate_idx(int from, int to) {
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

// Collision check and rotation bs
bool is_colliding(const BitBoard& board, PieceType type, int rot, int pieceX, int pieceY) {
    const PieceData& data = PIECES[type];

    for (int r = 0; r < 4; r++) {
        uint16_t row_mask = data.shape[rot][r];
        if (row_mask == 0) continue; // Skip empty piece rows

        int boardY = pieceY + r;

        // Vertical Out-of-Bounds Check (Floor / Upper Ceiling)
        if (boardY < 0 || boardY >= BOARD_ROW) return true;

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
        if (shifted & ~ROW_MASK) return true;

        // Placed Minos Overlap Check
        if (board.rows[boardY] & shifted) return true;
    }

    return false; // Valid placement
}

bool try_rotate(const BitBoard& board, PieceType type, int& rotation, int rotationNext, int& pieceX, int& pieceY, bool& lastMoveRotate, int& lastKickIdx) {
    // O cannot rotate
    if (type == PIECE_O) {
        return false;
    }
    int rotateIdx = get_rotate_idx(rotation, rotationNext);
    if (rotateIdx < 8) {
        for (int i = 0; i < 5; i++) {
            RotationVec kick = (type == PIECE_I) ? KICKS_I[rotateIdx][i] : KICKS_STD[rotateIdx][i];
            
            int testX = pieceX + kick.x;
            int testY = pieceY + kick.y;

            if (!is_colliding(board, type, rotationNext, testX, testY)) {
                pieceX = testX;
                pieceY = testY;
                rotation = rotationNext;
                lastMoveRotate = true;
                lastKickIdx = i;
                return true;
            }
        }
    } else {
        rotateIdx -= 8;
        int testLimit = 2; // for S, Z, I
        if (type == PIECE_L || type == PIECE_J || type == PIECE_T) {
            testLimit = 6;
        }
        for (int i = 0; i < testLimit; i++) {
            RotationVec kick = KICKS_OE[rotateIdx][i];

            int testX = pieceX + kick.x;
            int testY = pieceY + kick.y;
            if (type == PIECE_I && i == 1) {
                testX = pieceX + 1; // minor detail in 180 kick table for I piece
            }

            if (!is_colliding(board, type, rotationNext, testX, testY)) {
                pieceX = testX;
                pieceY = testY;
                rotation = rotationNext;
                lastMoveRotate = true;
                lastKickIdx = i;
                return true;
            }
        }
    }


    return false; // cannot rotate
}

int get_drop_y(BitBoard& board, PieceType type, int rot, int pieceX, int pieceY) {
    int test_y = pieceY;
    while (!is_colliding(board, type, rot, pieceX, test_y + 1)) {
        test_y++;
    }

    return test_y;
}

void lock_piece(BitBoard &board, uint8_t color_board[BOARD_ROW][BOARD_COL], PieceType type, int rot, int pieceX, int pieceY, int *piecesPlaced) {
    const PieceData &data = PIECES[type];

    int test_y = get_drop_y(board, type, rot, pieceX, pieceY);

    for (int r = 0; r < 4; r++) {
        uint16_t row_mask = data.shape[rot][r];
        if (row_mask == 0) continue;

        int boardY = test_y + r;
        if (boardY < 0 || boardY >= BOARD_ROW) continue;

        // Write to BitBoard using Bitwise OR (|=)
        uint16_t shifted = (pieceX >= 0) ? (row_mask << pieceX) : (row_mask >> (-pieceX));
        board.rows[boardY] |= shifted;

        // Write to Color Grid
        for (int c = 0; c < 4; c++) {
            if (row_mask & (1 << c)) {
                int boardX = pieceX + c;
                if (boardX >= 0 && boardX < BOARD_COL) {
                    color_board[boardY][boardX] = (uint8_t)(type);
                }
            }
        }
    }
    *piecesPlaced += 1;
}

int clear_lines(BitBoard& board, uint8_t color_board[BOARD_ROW][BOARD_COL], int& garbageCleared) {
    int lines_cleared = 0;

    // Scan from bottom row (21) up to top row (0)
    for (int r = BOARD_ROW - 1; r >= 0; r--) {
        if (board.is_row_full(r)) {
            if (color_board[r][0] == TEST_COLOR_ID) {
                garbageCleared++;
            }
            lines_cleared++;

            // Shift all rows above 'r' down by 1
            for (int y = r; y > 0; y--) {
                // Shift BitBoard row
                board.rows[y] = board.rows[y - 1];

                // Shift Color Grid row
                for (int x = 0; x < BOARD_COL; x++) {
                    color_board[y][x] = color_board[y - 1][x];
                }
            }

            // Clear top row (row 0)
            board.rows[0] = 0;
            for (int x = 0; x < BOARD_COL; x++) {
                color_board[0][x] = 7; //empty colour
            }

            // Re-check current row index (since a new row shifted down into index 'r')
            r++; 
        }
    }

    return lines_cleared;
}



void sync_color_board_from_bitboard(
    const BitBoard& board, 
    uint8_t color_board[BOARD_ROW][BOARD_COL],
    uint8_t default_block_color = TEST_COLOR_ID,
    uint8_t empty_color = EMPTY_COLOR_ID
) {
    for (int r = 0; r < BOARD_ROW; r++) {
        for (int c = 0; c < BOARD_COL; c++) {
            if (board.is_filled(c, r)) {
                // If the bit is filled but has no piece color assigned, set to default block color
                if (color_board[r][c] == empty_color) {
                    color_board[r][c] = default_block_color;
                }
            } else {
                // If bit is 0, clear the color to EMPTY
                color_board[r][c] = empty_color;
            }
        }
    }
}


void swap(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

void fillBag(deque<PieceType> *bag) {
    int temp[7] = {0, 1, 2, 3, 4, 5, 6};


    for (int i = 6; i > 0; i--) {
        int j = rand() % (i + 1);
        swap(&temp[i], &temp[j]);   
    }

    for (int i : temp) {
        bag->push_back((PieceType) i);
    }
}


// garbage logic
void update_garbage_timers(AttackStatePlayer& state, float dt) {
    for (auto& packet : state.incGarbage) {
        if (packet.delayTimer > 0.0f) {
            packet.delayTimer = max(0.0f, packet.delayTimer - dt);
        }
    }
}

//
// Handling
//

constexpr float DAS = 0.11f; // in ms
constexpr float ARR = 0.0f; // <= 0 for instant 
constexpr float SDF = 0.0f; // <= 0 for instant
constexpr float GRAVITY = 1.0f;
int heldDir = 0; // for das holding. -1 left, 1 right, 0 none


float dasTimer = 0.0f;
float arrTimer = 0.0f;
float gravTimer = 0.0f;

float matchTime = 0.0f;
int piecesPlaced = 0;
int totalAttack = 0;
int garbageCleared = 0;

// rotation logic
bool lastMoveRotate = false;
int lastKickIdx = -1;

struct SpinResult {
    bool isSpin = false;
    bool isMini = false;
};

SpinResult check_tspin(const BitBoard& board, int pieceX, int dropY, int rot, int lastKickIndex) {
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
        bool outOfBounds = (x < 0 || x >= BOARD_COL || y >= BOARD_ROW);
        bool filled      = (y >= 0) && board.is_filled(x, y);

        if (outOfBounds || filled) {
            cornerOccupied[i] = true;
            occupiedCount++;
        }
    }

    if (occupiedCount >= 3) {
        res.isSpin = true;

        // Front corners (the 2 corners on the side the T-stem points toward)
        bool front1 = cornerOccupied[rot];
        bool front2 = cornerOccupied[(rot + 1) % 4];

        // Full T-Spin if BOTH front corners are filled, OR if SRS Kick Test #5 (index 4) was used!
        if ((front1 && front2) || lastKickIndex == 4) {
            res.isMini = false; // Full T-Spin (TSS / TSD / TST)
        } else {
            res.isMini = true;  // T-Spin Mini
        }
    } else {
        // Optional TETR.IO (All-Mini+ / T-Spins+) edge case:
        // If a T-piece has < 3 corners filled but is completely immobile, it counts as a Mini!
        bool immobile =
            is_colliding(board, PIECE_T, rot, pieceX - 1, dropY) &&
            is_colliding(board, PIECE_T, rot, pieceX + 1, dropY) &&
            is_colliding(board, PIECE_T, rot, pieceX, dropY - 1) &&
            is_colliding(board, PIECE_T, rot, pieceX, dropY + 1);

        if (immobile) {
            res.isSpin = true;
            res.isMini = true;
        }
    }

    return res;
}

bool is_completely_above_visible(PieceType type, int rot, int dropY, int pieceX) {
    const PieceData& data = PIECES[type];

    constexpr uint16_t CENTER_4_MASK = 0b0001111000; // check only middle 4 rows
    bool centre = false;

    for (int r = 0; r < 4; r++) {
        uint16_t row_mask = data.shape[rot][r];
        if (row_mask == 0) {
            continue;
        }
        if (dropY + r >= 20) {
            return false;
        }
        
        uint16_t shifted = (pieceX >= 0) ? (row_mask << pieceX) : (row_mask >> (-pieceX));
        if (shifted & CENTER_4_MASK) {
            centre = true;
        }
    }

    return centre;
}

// Convert BitBoard row/col to screen coordinates
int col_to_px(int col) { return MARGIN_LEFT + (col * CELL_SIZE); }
int row_to_py(int row) { return MARGIN_TOP + ((row - 20) * CELL_SIZE); }

bool is_board_empty(const BitBoard& board) {
    for (int r = 0; r < BOARD_ROW; r++) {
        if (board.rows[r] != 0) return false;
    }
    return true;
}

int main() {
    srand(time(NULL)); // random needed for bag


    const int screenWidth = MARGIN_LEFT + (BOARD_COL * CELL_SIZE) + BOX_GAP + BOX_WIDTH + 32;
    const int screenHeight = MARGIN_TOP + (20 * CELL_SIZE) + 40; // 20 visible rows + margins

    // Raylib config

    InitWindow(screenWidth, screenHeight, "Bitboard Tetris");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    bool isPaused = false;
    
    // Tetris setup

    BitBoard board;
    uint8_t color_board[BOARD_ROW][BOARD_COL];
    // Fill whole color board with 7 (EMPTY / BLACK)
    for (int r = 0; r < BOARD_ROW; r++) {
        for (int c = 0; c < BOARD_COL; c++) color_board[r][c] = EMPTY_COLOR_ID;
    }

    PieceType holdPiece = PIECE_N; // use int now for negatives
    bool canHold = true;

    deque<PieceType> bag;
    fillBag(&bag);
    fillBag(&bag);

    PieceType currentPiece = bag.front();
    bag.pop_front();

    int pieceX = 3;
    int pieceY = 18; 
    int rotation = 0;

    AttackStatePlayer playerState = {0};
    AttackStatePlayer opponentState = {0};

    while (!WindowShouldClose()) {
        // ---------------------------------------------------------------------
        // 1. INPUTS
        // ---------------------------------------------------------------------
        // testing 1 to 7 for specific pieces
        // if (IsKeyPressed(KEY_ONE))   { currentPiece = PIECE_I; pieceX = 3; pieceY = 0; rotation = 0; }
        // if (IsKeyPressed(KEY_TWO))   { currentPiece = PIECE_J; pieceX = 3; pieceY = 0; rotation = 0; }
        // if (IsKeyPressed(KEY_THREE)) { currentPiece = PIECE_L; pieceX = 3; pieceY = 0; rotation = 0; }
        // if (IsKeyPressed(KEY_FOUR))  { currentPiece = PIECE_O; pieceX = 3; pieceY = 0; rotation = 0; }
        // if (IsKeyPressed(KEY_FIVE))  { currentPiece = PIECE_S; pieceX = 3; pieceY = 0; rotation = 0; }
        // if (IsKeyPressed(KEY_SIX))   { currentPiece = PIECE_T; pieceX = 3; pieceY = 0; rotation = 0; }
        // if (IsKeyPressed(KEY_SEVEN)) { currentPiece = PIECE_Z; pieceX = 3; pieceY = 0; rotation = 0; }

        if (IsKeyPressed(KEY_ESCAPE)) {
            isPaused = !isPaused;
        }

        if (!isPaused) {
            // garbage testing
            float dt = min(GetFrameTime(), 0.05f);
            update_garbage_timers(playerState, dt);
            matchTime += dt;

            if (IsKeyPressed(KEY_G)) {
                playerState.incGarbage.push_back({ 4, rand() % BOARD_COL, 0.5f});
            }
            if (IsKeyPressed(KEY_H)) {
                // Send 10 clean lines (great for testing the 8-line per-piece cap!)
                playerState.incGarbage.push_back({ 10, rand() % BOARD_COL, 0.5f });
            }
            if (IsKeyPressed(KEY_R)) {
                // Quick board & state reset if you top out while testing
                board.rows.fill(0);
                for (int r = 0; r < BOARD_ROW; r++)
                    for (int c = 0; c < BOARD_COL; c++) {
                        color_board[r][c] = EMPTY_COLOR_ID;
                    }
                // reset logic
                holdPiece = PIECE_N; // use int now for negatives
                canHold = true;

                bag.clear();
                fillBag(&bag);
                fillBag(&bag);

                currentPiece = bag.front();
                bag.pop_front();

                pieceX = 3;
                pieceY = 18; 
                rotation = 0;

                playerState = {0};
                opponentState = {0};

                dasTimer = 0.0f;
                arrTimer = 0.0f;
                // gravTimer = 0.0f;

                matchTime = 0.0f;
                piecesPlaced = 0;
                totalAttack = 0;
                garbageCleared = 0;

                lastMoveRotate = false;
                lastKickIdx = -1;
            }

            // das and arr
            bool leftPress = IsKeyPressed(KEY_LEFT);
            bool rightPress = IsKeyPressed(KEY_RIGHT);
            bool leftDown = IsKeyDown(KEY_LEFT);
            bool rightDown = IsKeyDown(KEY_RIGHT);

            if (leftPress) {
                if (!is_colliding(board, currentPiece, rotation, pieceX - 1, pieceY)) pieceX--;
                heldDir = -1;
                dasTimer = 0.0f;
                arrTimer = 0.0f;

                lastMoveRotate = false;
            } else if (rightPress) {
                if (!is_colliding(board, currentPiece, rotation, pieceX + 1, pieceY)) pieceX++;
                heldDir = 1;
                dasTimer = 0.0f;
                arrTimer = 0.0f;

                lastMoveRotate = false;
            }

            if (heldDir == -1 && !leftDown)  heldDir = rightDown ? 1 : 0;
            if (heldDir ==  1 && !rightDown) heldDir = leftDown ? -1 : 0;

            if (heldDir == 0) {
                dasTimer = 0.0f;
                arrTimer = 0.0f;
            } else {
                dasTimer += dt;
                if (dasTimer >= DAS) {
                    if (ARR <= 0.0f) {
                        // 0 ARR: Instant snap to wall
                        while (!is_colliding(board, currentPiece, rotation, pieceX + heldDir, pieceY)) {
                            pieceX += heldDir;
                        }
                    } else {
                        arrTimer += dt;
                        while (arrTimer >= ARR) {
                            arrTimer -= ARR;
                            if (!is_colliding(board, currentPiece, rotation, pieceX + heldDir, pieceY)) {
                                pieceX += heldDir;
                            }
                        }
                    }
                }
            }

            // sdf and gravity logic
            if (IsKeyDown(KEY_DOWN) && SDF == 0.0f) {
                int newY = get_drop_y(board, currentPiece, rotation, pieceX, pieceY);
                if (newY != pieceY) {
                    lastMoveRotate = false;
                }
                pieceY = newY;
                // gravTimer = 0.0f;

            } 
            // } else {
                // float sdfRate = IsKeyDown(KEY_DOWN) ? SDF : 1.0f;
                // gravTimer += dt * sdfRate;

                // while (gravTimer >= GRAVITY) {
                //     gravTimer -= gravTimer;
                //     if (!is_colliding(board, currentPiece, rotation, pieceX, pieceY + 1)) {
                //         pieceY++;
                //     } else {
                //         // add piece lock logic here
                //         break;
                //     }
                // }
            // }

            if (IsKeyPressed(KEY_UP)) {
                int nextRot = (rotation + 1) % 4;
                try_rotate(board, currentPiece, rotation, nextRot, pieceX, pieceY, lastMoveRotate, lastKickIdx);
            }
            if (IsKeyPressed(KEY_LEFT_SHIFT)) {
                int r = (rotation - 1) % 4;
                int nextRot = (r < 0) ? (r + 4) : r;
                try_rotate(board, currentPiece, rotation, nextRot, pieceX, pieceY, lastMoveRotate, lastKickIdx);
            }
            if (IsKeyPressed(KEY_W)) {
                int nextRot = (rotation + 2) % 4;
                try_rotate(board, currentPiece, rotation, nextRot, pieceX, pieceY, lastMoveRotate, lastKickIdx);
            }
            if (IsKeyPressed(KEY_SPACE)) {
                int dropY = get_drop_y(board, currentPiece, rotation, pieceX, pieceY);

                // Falling 1+ rows during a hard drop cancels spin status
                if (dropY > pieceY) {
                    lastMoveRotate = false;
                }

                SpinResult spin;

                if (lastMoveRotate && currentPiece != PIECE_O) {
                    if (currentPiece == PIECE_T) {
                        spin = check_tspin(board, pieceX, dropY, rotation, lastKickIdx);
                        // Put your 3-corner T-Spin check here using (pieceX, dropY)
                    } else {
                        // All-Spin (All-Mini+) immobile check at (pieceX, dropY)
                        bool immobile =
                            is_colliding(board, currentPiece, rotation, pieceX - 1, dropY) &&
                            is_colliding(board, currentPiece, rotation, pieceX + 1, dropY) &&
                            is_colliding(board, currentPiece, rotation, pieceX, dropY - 1) &&
                            is_colliding(board, currentPiece, rotation, pieceX, dropY + 1);

                        if (immobile) {
                            spin.isSpin = true;
                            spin.isMini = true;
                        }
                    }
                }

                // check clutch, lock pieces, then clear lines
                bool aboveClutchY = is_completely_above_visible(currentPiece, rotation, dropY, pieceX);
                lock_piece(board, color_board, currentPiece, rotation, pieceX, dropY, &piecesPlaced);
                canHold = true;

                int cleared = clear_lines(board, color_board, garbageCleared);
                bool allClear = is_board_empty(board);

                if (aboveClutchY) {
                    if (cleared == 0) {
                        cout << "game over topped out\n";
                        exit(1);
                    } else {
                        printf("clutch\n");
                        //clutch notice
                    }
                }

                // Calculate & route attack
                int attack = calculate_attack(playerState, cleared, spin.isSpin, spin.isMini, allClear);
                totalAttack += attack;
                resolve_garbage_and_attack(board, color_board, playerState, opponentState, cleared, attack);

                if (bag.size() <= 7) {
                    fillBag(&bag);
                }
                currentPiece = bag.front();
                bag.pop_front();
                pieceX = 3; pieceY = 18; rotation = 0;
                if (is_colliding(board, currentPiece, rotation, pieceX, pieceY)) {
                    cout << "Game over topped out" << "\n";
                    exit(1);
                }
                lastMoveRotate = false;
            }

            if (IsKeyPressed(KEY_A)) {
                if (canHold) {
                    if (holdPiece == PIECE_N) {
                        holdPiece = currentPiece;
                        currentPiece = bag.front();
                        bag.pop_front();
                    } else {
                        PieceType temp = currentPiece;
                        currentPiece = holdPiece;
                        holdPiece = temp;
                    }
                    pieceX = 3; pieceY = 18; rotation = 0;
                    canHold = false;
                }
                lastMoveRotate = false;
            }

        }


        // ---------------------------------------------------------------------
        // 2. RENDERING
        // ---------------------------------------------------------------------
        BeginDrawing();
        ClearBackground(GetColor(0x0C0C0CFF)); // Dark background

        int boardRight = MARGIN_LEFT + (BOARD_COL * CELL_SIZE);

        draw_hold_box(holdPiece, MARGIN_LEFT, MARGIN_TOP, PIECE_COLORS);
        draw_next_box(bag, boardRight, MARGIN_TOP, PIECE_COLORS);
        draw_garbage_meter(playerState, MARGIN_LEFT, MARGIN_TOP);

        for (int row = 2; row < BOARD_ROW; row++) {
            for (int col = 0; col < BOARD_COL; col++) {
                int px = col_to_px(col);
                int py = row_to_py(row);

                uint8_t color_id = color_board[row][col];

                if (color_id >= 0) { // 0 is the i piece colour
                    // Draw locked colored block!
                    DrawRectangle(px + 1, py + 1, CELL_SIZE - 2, CELL_SIZE - 2, PIECE_COLORS[color_id]);
                } else {
                    // Empty grid outline
                    DrawRectangleLines(px, py, CELL_SIZE, CELL_SIZE, GetColor(0x1F1F1FFF));
                }
            }
        }

        // Draw Board Outer Border Line (Around the 20 visible rows)
        DrawRectangleLinesEx(
            Rectangle{ (float)MARGIN_LEFT, (float)MARGIN_TOP, (float)(BOARD_COL * CELL_SIZE), (float)(20 * CELL_SIZE) },
            2.0f, WHITE
        );

        // Draw Active Falling Piece
        const PieceData& activeData = PIECES[currentPiece];
        int ghostY = get_drop_y(board, currentPiece, rotation, pieceX, pieceY);
        for (int r = 0; r < 4; r++) {
            uint16_t row_mask = activeData.shape[rotation][r];
            for (int c = 0; c < 4; c++) {
                if (row_mask & (1 << c)) {
                    int drawX = col_to_px(pieceX + c);
                    int drawY = row_to_py(pieceY + r);
                    int drawGhost = row_to_py(ghostY + r);

                    // Draw piece mino (will render above MARGIN_TOP if pieceY + r < 2)
                    DrawRectangle(drawX + 1, drawY + 1, CELL_SIZE - 2, CELL_SIZE - 2, PIECE_COLORS[currentPiece]);
                    DrawRectangle(drawX + 1, drawGhost + 1, CELL_SIZE - 2, CELL_SIZE - 2, Fade(PIECE_COLORS[currentPiece], 0.25f));
                }
            }
        }


        // DrawText("1-7: Switch Piece", MARGIN_LEFT + (BOARD_COL * CELL_SIZE) + 20, 60, 14, LIGHTGRAY);
        int totalSent = 0;
        for (const auto& p : opponentState.incGarbage) totalSent += p.lines;

        // Draw live stats below the Hold box
        int statX = MARGIN_LEFT - BOX_WIDTH - BOX_GAP;
        int statY = MARGIN_TOP + 140;
        DrawText(TextFormat("COMBO: %d", max(0, playerState.combo)), statX, statY, 16, WHITE);
        DrawText(TextFormat("B2B: %d", playerState.b2bCount), statX, statY + 25, 16, GOLD);
        DrawText(TextFormat("SENT: %d", totalSent), statX, statY + 50, 16, SKYBLUE);

        float safeTime = max(0.001f, matchTime);
        float pps = piecesPlaced / safeTime;
        float apm = (totalAttack / safeTime) * 60.0f;
        float vs = ((totalAttack + garbageCleared) / safeTime) * 100.0f;
        float app = float(totalAttack) / float(max(piecesPlaced, 1)); // float point exception

        DrawText(TextFormat("%d, %.1f/S", piecesPlaced, pps), statX, statY + 75, 16, WHITE);
        DrawText(TextFormat("%d, %.1f/M", totalAttack, apm), statX, statY + 95, 16, WHITE);
        DrawText(TextFormat("%.1f", vs), statX, statY + 115, 16, WHITE);
        DrawText(TextFormat("%.1f APP", app), statX, statY + 135, 16, WHITE);
        DrawText(TextFormat("%d lastmoverotate", lastMoveRotate), statX, statY + 150, 16, WHITE);
        

        if (isPaused) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.75f));

            const char* title = "PAUSED";
            int titleWidth = MeasureText(title, 40);
            DrawText(title, (screenWidth - titleWidth) / 2, (screenHeight / 2) - 30, 40, WHITE);

            const char* hint = "Press ESC to Resume";
            int hintWidth = MeasureText(hint, 18);
            DrawText(hint, (screenWidth - hintWidth) / 2, (screenHeight / 2) + 20, 18, LIGHTGRAY);
        }
        
        EndDrawing();
    }

    CloseWindow();
    return 0;
}