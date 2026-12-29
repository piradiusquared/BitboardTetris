#include "ui.h"
#include "constants.h"
#include "raylib.h"

void draw_preview_piece(PieceType type, int centerX, int centerY, int cellSize, Color color) {
    const PieceData &data = PIECES[type];

    // Find the tight bounding box of the piece in spawn rotation (0°)
    int minC = 4, maxC = -1, minR = 4, maxR = -1;
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (data.shape[0][r] & (1 << c)) {
                if (c < minC) minC = c;
                if (c > maxC) maxC = c;
                if (r < minR) minR = r;
                if (r > maxR) maxR = r;
            }
        }
    }

    // Calculate pixel width/height and top-left start position
    int widthPx  = (maxC - minC + 1) * cellSize;
    int heightPx = (maxR - minR + 1) * cellSize;
    int startX   = centerX - (widthPx / 2);
    int startY   = centerY - (heightPx / 2);

    // Draw minos
    for (int r = minR; r <= maxR; r++) {
        for (int c = minC; c <= maxC; c++) {
            if (data.shape[0][r] & (1 << c)) {
                int px = startX + (c - minC) * cellSize;
                int py = startY + (r - minR) * cellSize;
                DrawRectangle(px + 1, py + 1, cellSize - 2, cellSize - 2, color);
            }
        }
    }
}

void draw_hold_box(PieceType holdPiece, int boardLeft, int boardTop, const Color colors[], bool canHold) {
    int x = boardLeft - BOX_WIDTH - BOX_GAP;
    int y = boardTop;
    int bodyH = 86;
    int totalH = HEADER_H + bodyH;

    // Background & White Header
    DrawRectangle(x, y, BOX_WIDTH, totalH, BLACK);
    DrawRectangle(x, y, BOX_WIDTH, HEADER_H, WHITE);
    DrawText("HOLD", x + 8, y + 4, 18, BLACK);

    // White Border
    DrawRectangleLinesEx(Rectangle{ (float)x, (float)y, (float)BOX_WIDTH, (float)totalH }, 2.0f, WHITE);

    // Draw held piece if one exists (-1 means empty)
    if (holdPiece >= 0 && holdPiece < 7) {
        int centerX = x + (BOX_WIDTH / 2);
        int centerY = y + HEADER_H + (bodyH / 2);
        if (canHold) {
            draw_preview_piece(holdPiece, centerX, centerY, PREVIEW_CELL_SIZE, colors[holdPiece]);
        } else {
            draw_preview_piece(holdPiece, centerX, centerY, PREVIEW_CELL_SIZE, colors[8]);
        }
    }
}

void draw_next_box(std::deque<PieceType> nextQueue, int boardRight, int boardTop, const Color colors[]) {
    int x = boardRight + BOX_GAP;
    int y = boardTop;
    int slotH  = 80; // Vertical height per preview piece
    int totalH = HEADER_H + (slotH * 5);

    // Background & White Header
    DrawRectangle(x, y, BOX_WIDTH, totalH, BLACK);
    DrawRectangle(x, y, BOX_WIDTH, HEADER_H, WHITE);
    DrawText("NEXT", x + 8, y + 4, 18, BLACK);

    // White Border
    DrawRectangleLinesEx(Rectangle{ (float)x, (float)y, (float)BOX_WIDTH, (float)totalH }, 2.0f, WHITE);

    // Draw all 5 upcoming pieces
    int centerX = x + (BOX_WIDTH / 2);
    for (int i = 0; i < 5 && i < (int)nextQueue.size(); i++) {
        int centerY = y + HEADER_H + (i * slotH) + (slotH / 2);
        draw_preview_piece(nextQueue[i], centerX, centerY, PREVIEW_CELL_SIZE, colors[nextQueue[i]]);
    }
}

void draw_garbage_meter(const GameState& state, int currentFrame, int boardLeft, int boardTop) {
    int barW = 8;
    int barX = boardLeft - barW - 4; // Sits 4px to the left of the board border
    int boardBottom = boardTop + (20 * CELL_SIZE);

    // Draw dark background track for the meter
    DrawRectangle(barX, boardTop, barW, 20 * CELL_SIZE, GetColor(0x181818FF));

    // Draw packets stacking from bottom to top
    int currentY = boardBottom;
    for (const auto& packet : state.garbageQueue.queue) {
        int packetHeight = packet.amount * CELL_SIZE;

        // Clamp so the bar doesn't draw above the top of the board
        if (currentY - packetHeight < boardTop) {
            packetHeight = currentY - boardTop;
        }
        if (packetHeight <= 0) break;

        // Traveling garbage = dim Orange/Red; Ready to enter = bright Red
        Color barColor = (packet.frame + state.garbageQueue.options.garbageSpeed > currentFrame) ? Fade(ORANGE, 0.7f) : RED;

        DrawRectangle(barX, currentY - packetHeight, barW, packetHeight - 2, barColor);
        currentY -= packetHeight;
    }
}

int col_to_px(int col) { return MARGIN_LEFT + (col * CELL_SIZE); }
int row_to_py(int row) { return MARGIN_TOP + ((row - 20) * CELL_SIZE); }

void draw_ghost_piece(GameState state)
{
    const PieceData& activeData = PIECES[state.currentPiece];
    int ghostY = get_drop_y(state);
    for (int r = 0; r < 4; r++) {
        uint16_t row_mask = activeData.shape[state.rotation][r];
        for (int c = 0; c < 4; c++) {
            if (row_mask & (1 << c)) {
                int drawX = col_to_px(state.pieceX + c);
                int drawY = row_to_py(state.pieceY + r);
                int drawGhost = row_to_py(ghostY + r);

                // Draw piece mino (will render above MARGIN_TOP if pieceY + r < 2)
                DrawRectangle(drawX + 1, drawY + 1, CELL_SIZE - 2, CELL_SIZE - 2, PIECE_COLORS[state.currentPiece]);
                DrawRectangle(drawX + 1, drawGhost + 1, CELL_SIZE - 2, CELL_SIZE - 2, Fade(PIECE_COLORS[state.currentPiece], 0.25f));
            }
        }
    }
}


void display_stats(GameState state, GameState opponentState)
{
    int totalSent = 0;
    for (const auto& p : opponentState.garbageQueue.queue) totalSent += p.amount;

    // Draw live stats below the Hold box
    int statX = MARGIN_LEFT - BOX_WIDTH - BOX_GAP;
    int statY = MARGIN_TOP + 140;
    DrawText(TextFormat("COMBO: %d", std::max(0, state.attackState.combo)), statX, statY, 16, WHITE);
    DrawText(TextFormat("B2B: %d", state.attackState.b2bChain), statX, statY + 25, 16, GOLD);
    DrawText(TextFormat("SENT: %d", totalSent), statX, statY + 50, 16, SKYBLUE);

    float safeTime = std::max(0.001f, state.matchTime);
    float pps = state.piecesPlaced / safeTime;
    float apm = (state.totalAttack / safeTime) * 60.0f;
    float vs = ((state.totalAttack + state.garbageCleared) / safeTime) * 100.0f;
    float app = float(state.totalAttack) / float(std::max(state.piecesPlaced, 1)); // float point exception

    DrawText(TextFormat("%d, %.1f/S", state.piecesPlaced, pps), statX, statY + 75, 16, WHITE);
    DrawText(TextFormat("%d, %.1f/M", state.totalAttack, apm), statX, statY + 95, 16, WHITE);
    DrawText(TextFormat("%.1f", vs), statX, statY + 115, 16, WHITE);
    DrawText(TextFormat("%.3f APP", app), statX, statY + 135, 16, WHITE);
    DrawText(TextFormat("%d lastmoverotate", state.lastMoveRotate), statX, statY + 150, 16, WHITE);
    
}


void ui_lock_piece(const GameState& state, uint8_t color_board[Constants::BOARD_ROW][Constants::BOARD_COL], int dropY) {
    const PieceData& data = PIECES[state.currentPiece];
    for (int r = 0; r < 4; r++) {
        uint16_t row_mask = data.shape[state.rotation][r];
        int boardY = dropY + r;
        if (boardY < 0 || boardY >= Constants::BOARD_ROW) continue;

        for (int c = 0; c < 4; c++) {
            if (row_mask & (1 << c)) {
                int boardX = state.pieceX + c;
                if (boardX >= 0 && boardX < Constants::BOARD_COL) {
                    color_board[boardY][boardX] = (uint8_t)state.currentPiece;
                }
            }
        }
    }
}

void ui_clear_lines(const GameState& state, uint8_t color_board[Constants::BOARD_ROW][Constants::BOARD_COL]) {
    for (int r = 0; r < Constants::BOARD_ROW; r++) {
        if (state.board.is_row_full(r)) {
            for (int y = r; y > 0; y--) {
                for (int x = 0; x < Constants::BOARD_COL; x++) {
                    color_board[y][x] = color_board[y - 1][x];
                }
            }
            for (int x = 0; x < Constants::BOARD_COL; x++) {
                color_board[0][x] = EMPTY_COLOR_ID;
            }
        }
    }
}

void ui_push_garbage(const GameState& state, uint8_t color_board[Constants::BOARD_ROW][Constants::BOARD_COL], int linesTanked) {
    if (linesTanked <= 0) return;

    // 1. Shift existing colors up by linesTanked
    for (int r = 0; r < Constants::BOARD_ROW - linesTanked; r++) {
        for (int c = 0; c < Constants::BOARD_COL; c++) {
            color_board[r][c] = color_board[r + linesTanked][c];
        }
    }

    // 2. Paint the new bottom rows by checking which bits are filled in state.board
    for (int r = Constants::BOARD_ROW - linesTanked; r < Constants::BOARD_ROW; r++) {
        for (int c = 0; c < Constants::BOARD_COL; c++) {
            color_board[r][c] = state.board.is_filled(c, r) ? TEST_COLOR_ID : EMPTY_COLOR_ID;
        }
    }
}