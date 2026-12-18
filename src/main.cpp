/**
 * Drawing logic, colourboard, sync_colour_board, ispaused, das/arr timers, keyboard polling
 * 
 * 
 */

//  Main loop
#include <stdio.h> // NULL, printf
#include <stdlib.h> // srand
#include <time.h> // time

#include "raylib.h"
#include "constants.h"
#include "engine.h"

using namespace std;
using namespace Constants;

void sync_color_board_from_bitboard(
    const BitBoard& board, 
    uint8_t color_board[BOARD_ROW][BOARD_COL],
    uint8_t default_block_color = TEST_COLOR_ID,
    uint8_t empty_color = EMPTY_COLOR_ID) 
{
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

int col_to_px(int col) { return MARGIN_LEFT + (col * CELL_SIZE); }
int row_to_py(int row) { return MARGIN_TOP + ((row - 20) * CELL_SIZE); }


// local constants
constexpr float DAS = 0.11f; // in ms
int heldDir = 0; // for das holding. -1 left, 1 right, 0 none

constexpr float ARR = 0.0f; // <= 0 for instant 
constexpr float SDF = 0.0f; // <= 0 for instant
// constexpr float GRAVITY = 1.0f; // Disabled for now

float dasTimer = 0.0f;
float arrTimer = 0.0f;
float gravTimer = 0.0f;

//testing 
int main()
{
    srand(time(NULL)); // random bag seeding

    float dasTimer = 0.0f;
    float arrTimer = 0.0f;

    GameState state = init_state();
    GameState opponentState = init_state();

    printf("Gamestate:\npiecex: %d\npiecey: %d\nrotation: %d\nlastmoverotate: %d\n", state.pieceX, state.pieceY, state.rotation, state.lastMoveRotate);
    printf("lastkickidx: %d\nholdpiece: %d\ncanhold: %d\ncurrenpiece: %d\n", state.lastKickIdx, state.holdPiece, state.canHold, state.currentPiece);

    printf("piecesplaced: %d\ntotalattack: %d\ngarbageclear: %d\ngameover: %d\nmatchtime: %.1f\n", state.piecesPlaced, state.totalAttack, state.garbageCleared, state.isGameOver, state.matchTime);
    

    const int screenWidth = MARGIN_LEFT + (BOARD_COL * CELL_SIZE) + BOX_GAP + BOX_WIDTH + 32;
    const int screenHeight = MARGIN_TOP + (20 * CELL_SIZE) + 40; // 20 visible rows + margins

    InitWindow(screenWidth, screenHeight, "Bitboard tetris");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    bool isPaused = false;

    while (!WindowShouldClose()) {

        if (IsKeyPressed(KEY_ESCAPE)) {
            isPaused = !isPaused;
        }
        if (IsKeyPressed(KEY_R)) { //test 
            reset_state(state);
        }

        if (!isPaused && !state.isGameOver) {
            float dt = std::min(GetFrameTime(), 0.05f);
            update_garbage_timers(state, dt);
            state.matchTime += dt;

            bool leftPress = IsKeyPressed(KEY_LEFT);
            bool rightPress = IsKeyPressed(KEY_RIGHT);
            bool leftHeld = IsKeyDown(KEY_LEFT);
            bool rightHeld = IsKeyDown(KEY_RIGHT);

            if (leftPress) {
                if (!is_colliding(state.board, state.currentPiece, 
                    state.rotation, state.pieceX - 1, state.pieceY)) {
                        state.pieceX--;
                        // state.lastMoveRotate = false; // test this
                    }
                heldDir = -1;
                dasTimer = 0.0f;
                arrTimer = 0.0f;

                state.lastMoveRotate = false;
            } else if (rightPress) {
                if (!is_colliding(state.board, state.currentPiece, 
                    state.rotation, state.pieceX + 1, state.pieceY)) {
                        state.pieceX++;
                        // state.lastMoveRotate = false;
                    }
                heldDir = 1;
                dasTimer = 0.0f;
                arrTimer = 0.0f;

                state.lastMoveRotate = false;
            }

            if (heldDir == -1 && !leftHeld)  heldDir = rightHeld ? 1 : 0;
            if (heldDir ==  1 && !rightHeld) heldDir = leftHeld ? -1 : 0;

            if (heldDir == 0) {
                dasTimer = 0.0f;
                arrTimer = 0.0f;
            } else {
                dasTimer += dt;
                if (dasTimer >= DAS) {
                    if (ARR <= 0.0f) {
                        // 0 ARR: Instant snap to wall
                        while (!is_colliding(state.board, state.currentPiece, state.rotation, state.pieceX + heldDir, state.pieceY)) {
                            state.pieceX += heldDir;
                        }
                    } else {
                        arrTimer += dt;
                        while (arrTimer >= ARR) {
                            arrTimer -= ARR;
                            if (!is_colliding(state.board, state.currentPiece, state.rotation, state.pieceX + heldDir, state.pieceY)) {
                                state.pieceX += heldDir;
                            }
                        }
                    }
                }
            }

            if (IsKeyDown(KEY_DOWN) && SDF == 0.0f) {
                int newY = get_drop_y(state);
                if (newY != state.pieceY) {
                    state.lastMoveRotate = false;
                }
                state.pieceY = newY;
            }

            if (IsKeyPressed(KEY_UP)) {
                int nextRot = (state.rotation + 1) % 4;
                try_rotate(state, nextRot);
            }
            if (IsKeyPressed(KEY_LEFT_SHIFT)) {
                int r = (state.rotation - 1) % 4;
                int nextRot = (r < 0) ? (r + 4) : r;
                try_rotate(state, nextRot);
            }
            if (IsKeyPressed(KEY_W)) {
                int nextRot = (state.rotation + 2) % 4;
                try_rotate(state, nextRot);
            }

            if (IsKeyPressed(KEY_SPACE)) {
                int dropY = get_drop_y(state);

                if (dropY > state.pieceY) {
                    state.lastMoveRotate = false;
                }

                SpinResult spin;

                if (state.lastMoveRotate && state.currentPiece != PIECE_O) {
                    if (state.currentPiece == PIECE_T) {
                        spin = check_tspin(state, dropY);
                        // Put your 3-corner T-Spin check here using (pieceX, dropY)
                    } else {
                        // All-Spin (All-Mini+) immobile check at (pieceX, dropY)
                        spin = check_allspin(state, dropY);
                    }
                }

                bool aboveClutchY = is_completely_above_visible(state, dropY);
                lock_piece(state);
                state.canHold = true;

                int cleared = clear_lines(state);
                bool allclear = is_board_empty(state);

                if (aboveClutchY) {
                    if (cleared == 0) {
                        state.isGameOver = true;
                    } else {
                        printf("clutch\n");
                        // clutch alert
                    }
                }

                int attack = calculate_attack(state, cleared, spin, allclear);
                state.totalAttack += attack;
                resolve_garbage_and_attack(state, opponentState, cleared, attack);

                if (state.bag.size() <= 7) {
                    fillBag(state);
                }
                state.currentPiece = state.bag.front();
                state.bag.pop_front();
                state.pieceX = 3;
                state.pieceY = 18;
                state.rotation = 0;
                if (is_colliding(state)) {
                    state.isGameOver = true;
                }
                state.lastMoveRotate = false;
            }

            if (IsKeyPressed(KEY_A)) {
                if (state.canHold) {
                    if (state.holdPiece == PieceType::PIECE_N) {
                        state.holdPiece = state.currentPiece;
                        state.currentPiece = state.bag.front();
                        state.bag.pop_front();
                    } else {
                        PieceType temp = state.currentPiece;
                        state.currentPiece = state.holdPiece;
                        state.holdPiece = temp;
                    }
                    state.pieceX = 3;
                    state.pieceY = 18;
                    state.rotation = 0;
                    state.canHold = false;
                }
                state.lastMoveRotate = false;
            }
        }


        // raylib rendering
        BeginDrawing();
        ClearBackground(GetColor(0x0C0C0CFF)); // background color (make constant)
        int boardRight = MARGIN_LEFT + (BOARD_COL * CELL_SIZE);

        // draw hold box
        // draw next box
        // draw garbage meter

    
        // outline and placed blocks
        // for (int row = 2; row < BOARD_ROW; row++) {
        //     for (int col = 0; col < BOARD_COL; col++) {
        //         int px = col_to_px(col);
        //         int py = row_to_py(row);

        //         uint8_t color_id = colour_board[row][col];

        //         if (color_id >= 0) {
        //             // draw placed blocks
        //             DrawRectangle(px + 1, py + 1, CELL_SIZE - 2, CELL_SIZE - 2, PIECE_COLORS[color_id]);
        //         } else {
        //             // otherwise draw the outline
        //             DrawRectangleLines(px, py, CELL_SIZE, CELL_SIZE, GetColor(0x1F1F1FFF));
        //         }
        //     }
        // }
        EndDrawing();
    }
    
    CloseWindow();
    return (0);
}






/*
int main() 
{
    srand(time(NULL)); // random seed for bags

    const int screenWidth = MARGIN_LEFT + (BOARD_COL * CELL_SIZE) + BOX_GAP + BOX_WIDTH + 32;
    const int screenHeight = MARGIN_TOP + (20 * CELL_SIZE) + 40; // 20 visible rows + margins

    InitWindow(screenWidth, screenHeight, "Bitboard tetris");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    bool isPaused = false;

    uint8_t colour_board[BOARD_ROW][BOARD_COL];
    for (int r = 0; r < BOARD_ROW; r++) { // init colour board
        for (int c = 0; c < BOARD_COL; c++) {
            colour_board[r][c] = EMPTY_COLOR_ID;
        }
    }

    GameState state = {0};

    while (!WindowShouldClose()) {

        if (IsKeyPressed(KEY_ESCAPE)) {
            isPaused = !isPaused;
        }

        if (!isPaused) {

        }

        // raylib rendering
        BeginDrawing();
        ClearBackground(GetColor(0x0C0C0CFF)); // background color (make constant)
        int boardRight = MARGIN_LEFT + (BOARD_COL * CELL_SIZE);

        // draw hold box
        // draw next box
        // draw garbage meter

    
        // outline and placed blocks
        for (int row = 2; row < BOARD_ROW; row++) {
            for (int col = 0; col < BOARD_COL; col++) {
                int px = col_to_px(col);
                int py = row_to_py(row);

                uint8_t color_id = colour_board[row][col];

                if (color_id >= 0) {
                    // draw placed blocks
                    DrawRectangle(px + 1, py + 1, CELL_SIZE - 2, CELL_SIZE - 2, PIECE_COLORS[color_id]);
                } else {
                    // otherwise draw the outline
                    DrawRectangleLines(px, py, CELL_SIZE, CELL_SIZE, GetColor(0x1F1F1FFF));
                }
            }
        }

        // board outer border
        DrawRectangleLinesEx(
            Rectangle{ (float)MARGIN_LEFT, (float)MARGIN_TOP, (float)(BOARD_COL * CELL_SIZE), (float)(20 * CELL_SIZE) },
            2.0f, WHITE
        );

        // active falling piece
        // const PieceData& activeData = PIECES[currentPiece];
        // int ghostY = get_drop_y(board, currentPiece, rotation, pieceX, pieceY);
        // for (int r = 0; r < 4; r++) {
        //     uint16_t row_mask = activeData.shape[rotation][r];
        //     for (int c = 0; c < 4; c++) {
        //         if (row_mask & (1 << c)) {
        //             int drawX = col_to_px(pieceX + c);
        //             int drawY = row_to_py(pieceY + r);
        //             int drawGhost = row_to_py(ghostY + r);

        //             // Draw piece mino (will render above MARGIN_TOP if pieceY + r < 2)
        //             DrawRectangle(drawX + 1, drawY + 1, CELL_SIZE - 2, CELL_SIZE - 2, PIECE_COLORS[currentPiece]);
        //             DrawRectangle(drawX + 1, drawGhost + 1, CELL_SIZE - 2, CELL_SIZE - 2, Fade(PIECE_COLORS[currentPiece], 0.25f));
        //         }
        //     }
        // }

        // int totalSent = 0;
        // for (const auto& p : opponentState.incGarbage) totalSent += p.lines;

        // Draw live stats below the Hold box
        int statX = MARGIN_LEFT - BOX_WIDTH - BOX_GAP;
        int statY = MARGIN_TOP + 140;
        // DrawText(TextFormat("COMBO: %d", max(0, playerState.combo)), statX, statY, 16, WHITE);
        // DrawText(TextFormat("B2B: %d", playerState.b2bCount), statX, statY + 25, 16, GOLD);
        // DrawText(TextFormat("SENT: %d", totalSent), statX, statY + 50, 16, SKYBLUE);

        // float safeTime = max(0.001f, matchTime);
        // float pps = piecesPlaced / safeTime;
        // float apm = (totalAttack / safeTime) * 60.0f;
        // float vs = ((totalAttack + garbageCleared) / safeTime) * 100.0f;
        // float app = float(totalAttack) / float(max(piecesPlaced, 1)); // float point exception

        // DrawText(TextFormat("%d, %.1f/S", piecesPlaced, pps), statX, statY + 75, 16, WHITE);
        // DrawText(TextFormat("%d, %.1f/M", totalAttack, apm), statX, statY + 95, 16, WHITE);
        // DrawText(TextFormat("%.1f", vs), statX, statY + 115, 16, WHITE);
        // DrawText(TextFormat("%.1f APP", app), statX, statY + 135, 16, WHITE);
        // DrawText(TextFormat("%d lastmoverotate", lastMoveRotate), statX, statY + 150, 16, WHITE);
        
        // paused backgroudn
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

    CloseWindow(); // make menu later
    return (0);
}
*/