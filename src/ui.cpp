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

void draw_hold_box(PieceType holdPiece, int boardLeft, int boardTop, const Color colors[]) {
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
        draw_preview_piece(holdPiece, centerX, centerY, PREVIEW_CELL_SIZE, colors[holdPiece]);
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
    for (int i = 0; i < 5; i++) {
        int centerY = y + HEADER_H + (i * slotH) + (slotH / 2);
        draw_preview_piece(nextQueue[i], centerX, centerY, PREVIEW_CELL_SIZE, colors[nextQueue[i]]);
    }
}

void draw_garbage_meter(const std::deque<GarbagePacket> incGarbage, int boardLeft, int boardTop) {
    int barW = 8;
    int barX = boardLeft - barW - 4; // Sits 4px to the left of the board border
    int boardBottom = boardTop + (20 * CELL_SIZE);

    // Draw dark background track for the meter
    DrawRectangle(barX, boardTop, barW, 20 * CELL_SIZE, GetColor(0x181818FF));

    // Draw packets stacking from bottom to top
    int currentY = boardBottom;
    for (const auto& packet : incGarbage) {
        int packetHeight = packet.lines * CELL_SIZE;

        // Clamp so the bar doesn't draw above the top of the board
        if (currentY - packetHeight < boardTop) {
            packetHeight = currentY - boardTop;
        }
        if (packetHeight <= 0) break;

        // Traveling garbage = dim Orange/Red; Ready to enter = bright Red
        Color barColor = (packet.delayTimer > 0.0f) ? Fade(ORANGE, 0.7f) : RED;

        DrawRectangle(barX, currentY - packetHeight, barW, packetHeight - 2, barColor);
        currentY -= packetHeight;
    }
}
