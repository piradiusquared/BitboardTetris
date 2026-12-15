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
#include "engine.h"
#include "constants.h"

using namespace std;
using namespace Constants;

constexpr float DAS = 0.11f; // in ms
int heldDir = 0; // for das holding. -1 left, 1 right, 0 none

constexpr float ARR = 0.0f; // <= 0 for instant 
constexpr float SDF = 0.0f; // <= 0 for instant
// constexpr float GRAVITY = 1.0f; // Disabled for now

float dasTimer = 0.0f;
float arrTimer = 0.0f;
float gravTimer = 0.0f;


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


//testing 
int main()
{
    GameState state = {0};

    printf("Gamestate:\npiecex: %d\npiecey: %d\nrotation: %d\nlastmoverotate: %d\n", state.pieceX, state.pieceY, state.rotation, state.lastMoveRotate);
    printf("lastkickidx: %d\nholdpiece: %d\ncanhold: %d\n", state.lastKickIdx, state.holdPiece, state.canHold);

    printf("piecesplaced: %d\ntotalattack: %d\ngarbageclear: %d\ngameover: %d\nmatchtime: %.1f\n", state.piecesPlaced, state.totalAttack, state.garbageCleared, state.isGameOver, state.matchTime);
    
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