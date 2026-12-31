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
#include <iostream>
#include <filesystem>

#include "raylib.h"
#include "constants.h"
#include "engine.h"
#include "ui.h"
#include "ai.h"
#include "replay.h"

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

ResolveResult commit_placement(
    GameState& state,
    GameState& opponentState,
    uint8_t colourBoard[Constants::BOARD_ROW][Constants::BOARD_COL],
    int dropY,
    SpinResult spin,
    int currentFrame
) {
    bool aboveClutchY = is_completely_above_visible(state, dropY);

    ui_lock_piece(state, colourBoard, dropY);
    lock_piece(state);
    state.canHold = true;

    ui_clear_lines(state, colourBoard);
    int prevGarbage = state.garbageCleared;
    int cleared = clear_lines(state);
    bool clearedGarbage = (state.garbageCleared - prevGarbage) > 0;
    bool allClear = is_board_empty(state.board);

    if (aboveClutchY && cleared == 0) {
        state.isGameOver = true;
    }

    int attack = calculate_attack(state, cleared, spin, allClear, clearedGarbage);
    state.totalAttack += attack;

    int qBefore = state.garbageQueue.size();


    ResolveResult res = resolve_garbage_and_attack(state, opponentState, cleared, attack, currentFrame);
    ui_push_garbage(state, colourBoard, res.tanked);

    if (state.bag.size() <= 7) {
        fill_bag_tetrio(state);
    }
    state.currentPiece = state.bag.front();
    state.bag.pop_front();
    state.pieceX = 3;
    state.pieceY = 18;
    state.rotation = 0;
    state.lastMoveRotate = false;

    if (is_colliding(state.board, state.currentPiece, state.rotation, state.pieceX, state.pieceY)) {
        state.isGameOver = true;
    }

    printf("[P%d f=%d] clr=%d spin=(%d,%d) gc=%d ac=%d b2b=%d cmb=%d atk=%d qBefore=%d sent=%d tnk=%d\n",
    state.gameId == 3726 ? 1 : 2, currentFrame, cleared,
    (int)spin.isSpin, (int)spin.isMini, (int)clearedGarbage, (int)allClear,
    state.attackState.b2bChain, state.attackState.combo, attack,
    qBefore, res.sent, res.tanked);

    return res;
    // return {};
}

void run_bot_turn(
    GameState& self,
    GameState& opp,
    uint8_t selfColourBoard[Constants::BOARD_ROW][Constants::BOARD_COL],
    PlayerReplayLog& selfLog,
    PlayerReplayLog& oppLog,
    int senderGameId, // Pass 3726 for p1, 3725 for p2 (matching ttrm.txt!)
    int frameCounter,
    int beamWidth,
    int depth
) {
    BotDecision dec = beamSearch(self, beamWidth, depth, frameCounter);
    if (!dec.found) {
        self.isGameOver = true;
        return;
    }

    if (dec.useHold) {
        if (self.holdPiece == PieceType::PIECE_N) {
            self.holdPiece = self.currentPiece;
            self.currentPiece = self.bag.front();
            self.bag.pop_front();
        } else {
            std::swap(self.currentPiece, self.holdPiece);
        }
        self.canHold = false;
    }

    std::vector<std::string> keys = find_input_path(self.board, self.currentPiece, dec.move);
    int safeStartFrame = std::max(frameCounter, selfLog.lastFrame + 1);
    selfLog.record_turn(safeStartFrame, dec.useHold, keys);

    printf("[P%d f=%d] piece=%d hold=%d target=(%d,%d,%d) spin=(%d,%d) keys:",
        (senderGameId == 3726 ? 1 : 2), safeStartFrame,
        (int)self.currentPiece, (int)dec.useHold,
        dec.move.x, dec.move.y, dec.move.r,
        (int)dec.move.spin.isSpin, (int)dec.move.spin.isMini);
    for (const auto& k : keys) printf(" %s", k.c_str());
    printf("\n");


    self.pieceX = dec.move.x;
    self.pieceY = dec.move.y;
    self.rotation = dec.move.r;

    int sendFrame = std::max(0, selfLog.lastFrame - 1);
    ResolveResult res = commit_placement(self, opp, selfColourBoard, self.pieceY, dec.move.spin, sendFrame);
    if (res.sent > 0) {
        // Use (selfLog.lastFrame - 1) so sendFrame matches the exact hardDrop frame!
        oppLog.record_incoming_garbage(sendFrame, self.gameId, res.sent, res.sentCid);
    }
}

// Draws Hold, Garbage Meter, 10x20 Grid, Active/Ghost Piece, Next Queue, and Stats for ANY boardLeft
void draw_player_panel(
    const GameState& s,
    int currentFrame,
    const uint8_t colourBoard[Constants::BOARD_ROW][Constants::BOARD_COL],
    int boardLeft,
    int boardTop,
    const char* label,
    const Color colors[]
) {
    int boardRight = boardLeft + (Constants::BOARD_COL * CELL_SIZE);

    draw_hold_box(s.holdPiece, boardLeft, boardTop, colors, s.canHold);
    draw_next_box(s.bag, boardRight, boardTop, colors);
    draw_garbage_meter(s, currentFrame, boardLeft, boardTop); // (Or pass s if yours takes GameState&)

    // 1. Draw locked blocks (rows 18..39 so high stacks poke above ceiling) and visible grid (20..39)
    for (int row = 18; row < Constants::BOARD_ROW; row++) {
        for (int col = 0; col < Constants::BOARD_COL; col++) {
            int px = boardLeft + col * CELL_SIZE;
            int py = boardTop + (row - 20) * CELL_SIZE;
            uint8_t cid = colourBoard[row][col];

            if (cid != EMPTY_COLOR_ID) {
                DrawRectangle(px + 1, py + 1, CELL_SIZE - 2, CELL_SIZE - 2, colors[cid]);
            } else if (row >= 20) {
                DrawRectangleLines(px, py, CELL_SIZE, CELL_SIZE, GetColor(0x1F1F1FFF));
            }
        }
    }

    // 2. Board Border
    DrawRectangleLinesEx(
        Rectangle{ (float)boardLeft, (float)boardTop, (float)(Constants::BOARD_COL * CELL_SIZE), (float)(20 * CELL_SIZE) },
        2.0f, WHITE
    );

    // 3. Ghost + Active Falling Piece
    if (!s.isGameOver && s.currentPiece != PIECE_N) {
        const PieceData& activeData = PIECES[s.currentPiece];
        int ghostY = get_drop_y(s);

        for (int r = 0; r < 4; r++) {
            uint16_t row_mask = activeData.shape[s.rotation][r];
            for (int c = 0; c < 4; c++) {
                if (row_mask & (1 << c)) {
                    int drawX = boardLeft + (s.pieceX + c) * CELL_SIZE;
                    int drawGhostY = boardTop + (ghostY + r - 20) * CELL_SIZE;
                    int drawY = boardTop + (s.pieceY + r - 20) * CELL_SIZE;

                    DrawRectangle(drawX + 1, drawGhostY + 1, CELL_SIZE - 2, CELL_SIZE - 2, Fade(colors[s.currentPiece], 0.25f));
                    DrawRectangle(drawX + 1, drawY + 1, CELL_SIZE - 2, CELL_SIZE - 2, colors[s.currentPiece]);
                }
            }
        }
    }

    // 4. Label & Stats under Hold box
    DrawText(label, boardLeft, boardTop - 50, 18, WHITE);

    int statX = boardLeft - BOX_WIDTH - BOX_GAP;
    int statY = boardTop + 135;
    float safeTime = std::max(s.matchTime, 0.001f);
    float pps = s.piecesPlaced / safeTime;
    float apm = (s.totalAttack / safeTime) * 60.0f;
    float vs  = ((s.totalAttack + s.garbageCleared) / safeTime) * 100.0f;
    float app = float(s.totalAttack) / float(std::max(s.piecesPlaced, 1));

    DrawText(TextFormat("COMBO: %d", std::max(0, s.attackState.combo)), statX, statY, 16, WHITE);
    DrawText(TextFormat("B2B: %d", s.attackState.b2bChain), statX, statY + 22, 16, GOLD);
    DrawText(TextFormat("SENT: %d", s.totalAttack), statX, statY + 44, 16, SKYBLUE);
    DrawText(TextFormat("PPS: %.2f", pps), statX, statY + 72, 15, LIGHTGRAY);
    DrawText(TextFormat("APM: %.1f", apm), statX, statY + 92, 15, LIGHTGRAY);
    DrawText(TextFormat("VS: %.1f", vs), statX, statY + 112, 15, LIGHTGRAY);
    DrawText(TextFormat("APP: %.3f", app), statX, statY + 132, 15, LIGHTGRAY);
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

    const int screenWidth = 1240;
    const int screenHeight = 700;
    const int p1BoardLeft = 160;
    const int p2BoardLeft = 780;

    InitWindow(screenWidth, screenHeight, "Bitboard tetris");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    uint64_t seed = 1 + (rand() % (INT32_MAX - 1));

    GameState p1 = init_state(seed);
    GameState p2 = init_state(seed);
    p1.gameId = 3726;
    p2.gameId = 3725;
    uint8_t p1Colours[Constants::BOARD_ROW][Constants::BOARD_COL];
    uint8_t p2Colours[Constants::BOARD_ROW][Constants::BOARD_COL];

    for (int r = 0; r < BOARD_ROW; r++) { // init colour board
        for (int c = 0; c < BOARD_COL; c++) {
            p1Colours[r][c] = EMPTY_COLOR_ID;
            p2Colours[r][c] = EMPTY_COLOR_ID;
        }
    }

    bool p1IsBot = false; // Press TAB to toggle P1 between HUMAN and BOT!
    float botPPS = 2.5f;  // Press [ / ] to slow down or speed up bots
    float p1BotTimer = 0.0f;
    float p2BotTimer = -0.5f / botPPS;

    int frameCounter = 0;
    PlayerReplayLog p1Log;
    PlayerReplayLog p2Log;

    bool isPaused = false;

    while (!WindowShouldClose()) {

        if (IsKeyPressed(KEY_ESCAPE)) isPaused = !isPaused;

        if (IsKeyPressed(KEY_TAB)) {
            p1IsBot = !p1IsBot;
            p1BotTimer = 0.0f;
        }
        if (IsKeyPressed(KEY_LEFT_BRACKET))  botPPS = std::max(0.5f, botPPS - 0.5f);
        if (IsKeyPressed(KEY_RIGHT_BRACKET)) botPPS = std::min(15.0f, botPPS + 0.5f);

        if (IsKeyPressed(KEY_R)) {
            seed = 1 + (rand() % (INT32_MAX - 1));
            reset_state(p1, seed);
            reset_state(p2, seed);
            p1.gameId = 3726;
            p2.gameId = 3725;
            // Wipe both p1Colours & p2Colours to EMPTY_COLOR_ID (7)...
            p1BotTimer = 0.0f;
            p2BotTimer = -0.5f / botPPS;

            dasTimer = 0.0f; arrTimer = 0.0f; heldDir = 0;

            sync_color_board_from_bitboard(p1.board, p1Colours);
            sync_color_board_from_bitboard(p2.board, p2Colours);

            frameCounter = 0;
            p1Log.clear();
            p2Log.clear();
            
        }

        if (IsKeyPressed(KEY_P)) {
            std::cout << "Working dir: " << std::filesystem::current_path() << "\n";
            if (save_ttrm_from_template("ttrm.txt", "bot_vs_bot.ttrm", seed, p1Log, p2Log, !p1.isGameOver)) {
                printf("Saved bot_vs_bot.ttrm!\n");
            }
        }

        bool matchOver = p1.isGameOver || p2.isGameOver;

        if (!isPaused && !matchOver) {
            float dt = std::min(GetFrameTime(), 0.05f);
            float botInterval = 1.0f / botPPS;

            p1.matchTime += dt;
            p2.matchTime += dt;

            frameCounter++;

            if (!p1.isGameOver) {
                p2BotTimer += dt;
                if (p2BotTimer >= botInterval) {
                    p2BotTimer -= botInterval;
                    run_bot_turn(p2, p1, p2Colours, p2Log, p1Log, 3725, frameCounter, 20, 4);
                }
            }

            if (p1IsBot && !p2.isGameOver) {
                p1BotTimer += dt;
                if (p1BotTimer >= botInterval) {
                    p1BotTimer -= botInterval;
                    run_bot_turn(p1, p2, p1Colours, p1Log, p2Log, 3726, frameCounter, 50, 4);
                }
            } else { // human keys
                bool leftPress = IsKeyPressed(KEY_LEFT);
                bool rightPress = IsKeyPressed(KEY_RIGHT);
                bool leftHeld = IsKeyDown(KEY_LEFT);
                bool rightHeld = IsKeyDown(KEY_RIGHT);

                if (leftPress) {
                    if (!is_colliding(p1.board, p1.currentPiece, 
                        p1.rotation, p1.pieceX - 1, p1.pieceY)) {
                            p1.pieceX--;
                        }
                    heldDir = -1;
                    dasTimer = 0.0f;
                    arrTimer = 0.0f;

                    p1.lastMoveRotate = false;
                } else if (rightPress) {
                    if (!is_colliding(p1.board, p1.currentPiece, 
                        p1.rotation, p1.pieceX + 1, p1.pieceY)) {
                            p1.pieceX++;
                        }
                    heldDir = 1;
                    dasTimer = 0.0f;
                    arrTimer = 0.0f;

                    p1.lastMoveRotate = false;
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
                            while (!is_colliding(p1.board, p1.currentPiece, p1.rotation, p1.pieceX + heldDir, p1.pieceY)) {
                                p1.pieceX += heldDir;
                            }
                        } else {
                            arrTimer += dt;
                            while (arrTimer >= ARR) {
                                arrTimer -= ARR;
                                if (!is_colliding(p1.board, p1.currentPiece, p1.rotation, p1.pieceX + heldDir, p1.pieceY)) {
                                    p1.pieceX += heldDir;
                                }
                            }
                        }
                    }
                }

                if (IsKeyDown(KEY_DOWN) && SDF == 0.0f) {
                    int newY = get_drop_y(p1);
                    if (newY != p1.pieceY) {
                        p1.lastMoveRotate = false;
                    }
                    p1.pieceY = newY;
                }

                if (IsKeyPressed(KEY_UP)) {
                    int nextRot = (p1.rotation + 1) % 4;
                    try_rotate(p1, nextRot);
                }
                if (IsKeyPressed(KEY_LEFT_SHIFT)) {
                    int r = (p1.rotation - 1) % 4;
                    int nextRot = (r < 0) ? (r + 4) : r;
                    try_rotate(p1, nextRot);
                }
                if (IsKeyPressed(KEY_W)) {
                    int nextRot = (p1.rotation + 2) % 4;
                    try_rotate(p1, nextRot);
                }

                if (IsKeyPressed(KEY_SPACE)) {
                    int dropY = get_drop_y(p1);

                    if (dropY > p1.pieceY) {
                        p1.lastMoveRotate = false;
                    }

                    SpinResult spin;

                    if (p1.lastMoveRotate && p1.currentPiece != PIECE_O) {
                        if (p1.currentPiece == PIECE_T) {
                            spin = check_tspin(p1, dropY);
                            // Put your 3-corner T-Spin check here using (pieceX, dropY)
                        } else {
                            // All-Spin (All-Mini+) immobile check at (pieceX, dropY)
                            spin = check_allspin(p1, dropY);
                        }
                    }
                    p1.pieceY = dropY;

                    commit_placement(p1, p2, p1Colours, dropY, spin, frameCounter);
                }

                if (IsKeyPressed(KEY_A)) {
                    if (p1.canHold) {
                        if (p1.holdPiece == PieceType::PIECE_N) {
                            p1.holdPiece = p1.currentPiece;
                            p1.currentPiece = p1.bag.front();
                            p1.bag.pop_front();
                        } else {
                            PieceType temp = p1.currentPiece;
                            p1.currentPiece = p1.holdPiece;
                            p1.holdPiece = temp;
                        }
                        p1.pieceX = 3;
                        p1.pieceY = 18;
                        p1.rotation = 0;
                        p1.canHold = false;
                        p1.lastMoveRotate = false;
                    }
                }

                // garbage testing

                if (IsKeyPressed(KEY_G)) { // 4 line garbage
                    p1.garbageQueue.receive({ frameCounter + 10, 4, 1, 999, 0, true });
                }

                if (IsKeyPressed(KEY_H)) {
                    p1.garbageQueue.receive({ frameCounter + 10, 10, 1, 999, 0, true });
                }

            }


        }

        // raylib rendering
        BeginDrawing();
        ClearBackground(GetColor(0x0C0C0CFF)); // background color (make constant)

        draw_player_panel(p1, frameCounter, p1Colours, p1BoardLeft, MARGIN_TOP, p1IsBot ? "P1 (BOT)" : "P1 (HUMAN)", PIECE_COLORS);
        draw_player_panel(p2, frameCounter, p2Colours, p2BoardLeft, MARGIN_TOP, "P2 (BOT)", PIECE_COLORS);

        DrawLine(620, 40, 620, screenHeight - 40, GetColor(0x2A2A2AFF));
        DrawText(TextFormat("TAB: Toggle P1 Mode | [ / ]: Bot Speed (%.1f PPS) | R: Restart", botPPS),
                340, screenHeight - 28, 16, LIGHTGRAY);

        if (matchOver) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.65f));
            const char* msg = p1.isGameOver ? "PLAYER 2 (BOT) WINS!" : (p1IsBot ? "PLAYER 1 (BOT) WINS!" : "YOU WIN!");
            int w = MeasureText(msg, 30);
            DrawText(msg, (screenWidth - w) / 2, screenHeight / 2 + 50, 30, WHITE);
            int subW = MeasureText("Press R to Restart", 20);
            DrawText("Press R to Restart", (screenWidth - subW) / 2, screenHeight / 2 + 80, 20, LIGHTGRAY);
        }
    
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
    return (0);
}
