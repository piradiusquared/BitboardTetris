/**
 * Drawing logic, colourboard, sync_colour_board, ispaused, das/arr timers, keyboard polling
 * 
 * 
 */

//  Main loop
#include <stdio.h> // NULL, printf
#include <stdlib.h> // srand
#include <time.h> // time
#include <vector>

#include "raylib.h"
#include "constants.h"
#include "engine.h"
#include "ui.h"
#include "ai.h"

using namespace std;
using namespace Constants;

void sync_color_board_from_bitboard(
    const BitBoard& board, 
    uint8_t color_board[BOARD_ROW][BOARD_COL],
    int default_block_color = TEST_COLOR_ID,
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

void commit_placement(GameState& state, GameState& opponentState,
    uint8_t colourBoard[Constants::BOARD_ROW][Constants::BOARD_COL], 
    int dropY, SpinResult spin)
{
    bool aboveClutchY = is_completely_above_visible(state, dropY);
    ui_lock_piece(state, colourBoard, dropY);
    lock_piece(state);

    state.canHold = true;
    ui_clear_lines(state, colourBoard);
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
    int totalTanked = resolve_garbage_and_attack(state, opponentState, cleared, attack);
    ui_push_garbage(state, colourBoard, totalTanked);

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

    // printf("Gamestate:\npiecex: %d\npiecey: %d\nrotation: %d\nlastmoverotate: %d\n", state.pieceX, state.pieceY, state.rotation, state.lastMoveRotate);
    // printf("lastkickidx: %d\nholdpiece: %d\ncanhold: %d\ncurrenpiece: %d\n", state.lastKickIdx, state.holdPiece, state.canHold, state.currentPiece);

    // printf("piecesplaced: %d\ntotalattack: %d\ngarbageclear: %d\ngameover: %d\nmatchtime: %.1f\n", state.piecesPlaced, state.totalAttack, state.garbageCleared, state.isGameOver, state.matchTime);
    

    const int screenWidth = MARGIN_LEFT + (BOARD_COL * CELL_SIZE) + BOX_GAP + BOX_WIDTH + 32;
    const int screenHeight = MARGIN_TOP + (20 * CELL_SIZE) + 40; // 20 visible rows + margins

    InitWindow(screenWidth, screenHeight, "Bitboard tetris");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    uint8_t colourBoard[BOARD_ROW][BOARD_COL];
    for (int r = 0; r < BOARD_ROW; r++) { // init colour board
        for (int c = 0; c < BOARD_COL; c++) {
            colourBoard[r][c] = EMPTY_COLOR_ID;
        }
    }

    bool isPaused = false;

    while (!WindowShouldClose()) {

        if (IsKeyPressed(KEY_ESCAPE)) {
            isPaused = !isPaused;
        }
        if (IsKeyPressed(KEY_R)) { //test 
            reset_state(state);
            reset_state(opponentState);

            sync_color_board_from_bitboard(state.board, colourBoard);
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
                        state.lastMoveRotate = false; // test this
                    }
                heldDir = -1;
                dasTimer = 0.0f;
                arrTimer = 0.0f;

                state.lastMoveRotate = false;
            } else if (rightPress) {
                if (!is_colliding(state.board, state.currentPiece, 
                    state.rotation, state.pieceX + 1, state.pieceY)) {
                        state.pieceX++;
                        state.lastMoveRotate = false;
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
                state.pieceY = dropY;

                commit_placement(state, opponentState, colourBoard, dropY, spin);

                // std::array<uint32_t, Constants::BOARD_COL> columns = {};
                // to_col_major(state.board.rows, columns);
                // for (int i = 0; i < 10; i++) {
                //     printf("%b\n", columns[i]);
                // }
                // printf("Max length: %d\n", max_height(columns));
                // std::vector<Movement> validMoves = moveSearch(state);
                
                // printf("Total moves: %ld\n", validMoves.size());
                // printf("Printing first 8 moves:\n");
                // for (int i = 0; i < 8; i++) {
                //     printf("X: %d, Y: %d, R: %d\n", validMoves[i].x, validMoves[i].y, validMoves[i].r);
                // }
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

            // garbage testing

            if (IsKeyPressed(KEY_G)) { // 4 line garbage
                state.incGarbage.push_back({ 4, rand() % BOARD_COL, 0.5f });
            }

            if (IsKeyPressed(KEY_H)) {
                state.incGarbage.push_back({ 10, rand() % BOARD_COL, 0.5f });
            }

            // if (IsKeyPressed(KEY_B)) { // movegen testing (single)
            if (IsKeyDown(KEY_B)) { // movegen testing (stress test)
                std::vector<Movement> validMoves = moveSearch(state);
                GameState holdSim = state;
                std::vector<Movement> holdMoves;
                if (state.canHold) {

                    if (holdSim.holdPiece == PIECE_N) {
                        holdSim.holdPiece = holdSim.currentPiece;
                        holdSim.currentPiece = holdSim.bag.front();
                        holdSim.bag.pop_front();
                    } else {
                        PieceType temp = holdSim.currentPiece;
                        holdSim.currentPiece = holdSim.holdPiece;
                        holdSim.holdPiece = temp;
                    }
                    holdMoves = moveSearch(holdSim);
                }

                if (!validMoves.empty() || !holdMoves.empty()) {
                    SpinResult noSpin;
                    Movement chosen{};
                    bool useHold = false;
                    float topScore = -1e9f;

                    for (const Movement& m : validMoves) {
                        GameState sim = state;
                        sim.pieceX = m.x;
                        sim.pieceY = m.y;
                        sim.rotation = m.r;

                        int prevGarbage = sim.garbageCleared;
                        lock_piece(sim);
                        int cleared = clear_lines(sim);

                        float score = evaluate_move(sim, cleared, sim.garbageCleared - prevGarbage);
                        if (score > topScore) {
                            topScore = score;
                            chosen = m;
                            useHold = false;
                        }
                    }

                    for (const Movement& h : holdMoves) {
                        GameState sim = holdSim; // <-- Copy holdSim, NOT state!
                        sim.pieceX = h.x;
                        sim.pieceY = h.y;
                        sim.rotation = h.r;

                        int prevGarbage = sim.garbageCleared;
                        lock_piece(sim);
                        int cleared = clear_lines(sim);

                        float score = evaluate_move(sim, cleared, sim.garbageCleared - prevGarbage);
                        if (score > topScore) {
                            topScore = score;
                            chosen = h;
                            useHold = true;
                        }
                    }

                    // Apply Hold first if chosen, then snap and commit...
                    if (useHold) {
                        if (state.holdPiece == PieceType::PIECE_N) {
                            state.holdPiece = state.currentPiece;
                            state.currentPiece = state.bag.front();
                            state.bag.pop_front();
                        } else {
                            std::swap(state.currentPiece, state.holdPiece);
                        }
                        state.canHold = false;
                    }

                    state.pieceX = chosen.x;
                    state.pieceY = chosen.y;
                    state.rotation = chosen.r;
                    commit_placement(state, opponentState, colourBoard, state.pieceY, noSpin);
                }
            }

            // if (IsKeyPressed(KEY_K)) { // clutch testing
            //     state.board.reset();
            //     // Row 19 (above ceiling): cols 0..2 and 7..9 filled, middle 3..6 open
            //     state.board.rows[19] = 0b1110000111;
            //     // Row 20 (top visible row): support blocks under cols 3..6 so I-piece stops at row 19!
            //     state.board.rows[20] = 0b0001111000;

            //     // Sync colourBoard to match (wipe to 7 first, then sync)
            //     for (int r = 0; r < Constants::BOARD_ROW; r++)
            //         for (int c = 0; c < Constants::BOARD_COL; c++) colourBoard[r][c] = 7;
            //     sync_color_board_from_bitboard(state.board, colourBoard);

            //     // Spawn a horizontal I-piece right above the gap
            //     state.currentPiece = PIECE_I;
            //     state.pieceX = 3;
            //     state.pieceY = 18;
            //     state.rotation = 0;
            // }
        }


        // raylib rendering
        BeginDrawing();
        ClearBackground(GetColor(0x0C0C0CFF)); // background color (make constant)
        int boardRight = MARGIN_LEFT + (BOARD_COL * CELL_SIZE);

        draw_hold_box(state.holdPiece, MARGIN_LEFT, MARGIN_TOP, PIECE_COLORS, state.canHold);
        draw_next_box(state.bag, boardRight, MARGIN_TOP, PIECE_COLORS);
        draw_garbage_meter(state.incGarbage, MARGIN_LEFT, MARGIN_TOP);

    
        // outline and placed blocks
        for (int row = 2; row < BOARD_ROW; row++) {
            for (int col = 0; col < BOARD_COL; col++) {
                int px = col_to_px(col);
                int py = row_to_py(row);

                uint8_t color_id = colourBoard[row][col];

                if (color_id >= 0) {
                    // draw placed blocks
                    DrawRectangle(px + 1, py + 1, CELL_SIZE - 2, CELL_SIZE - 2, PIECE_COLORS[color_id]);
                } else {
                    // otherwise draw the outline
                    DrawRectangleLines(px, py, CELL_SIZE, CELL_SIZE, GetColor(0x1F1F1FFF));
                }
            }
        }

        DrawRectangleLinesEx(
            Rectangle{ (float)MARGIN_LEFT, (float)MARGIN_TOP, (float)(BOARD_COL * CELL_SIZE), (float)(20 * CELL_SIZE) },
            2.0f, WHITE
        );

        draw_ghost_piece(state);

        display_stats(state, opponentState);
    
        if (isPaused) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.75f));

            const char* title = "PAUSED";
            int titleWidth = MeasureText(title, 40);
            DrawText(title, (screenWidth - titleWidth) / 2, (screenHeight / 2) - 30, 40, WHITE);

            const char* hint = "Press ESC to Resume";
            int hintWidth = MeasureText(hint, 18);
            DrawText(hint, (screenWidth - hintWidth) / 2, (screenHeight / 2) + 20, 18, LIGHTGRAY);
        }

        if (state.isGameOver) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.75f));

            const char* title = "GAME OVER";
            int titleWidth = MeasureText(title, 40);
            DrawText(title, (screenWidth - titleWidth) / 2, (screenHeight / 2) - 30, 40, WHITE);

            const char* hint = "Press R to Restart";
            int hintWidth = MeasureText(hint, 18);
            DrawText(hint, (screenWidth - hintWidth) / 2, (screenHeight / 2) + 20, 18, LIGHTGRAY);
        }

        EndDrawing();
    }
    
    CloseWindow();
    return (0);
}
