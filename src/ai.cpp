
#include "constants.h"
#include "ai.h"
#include "engine.h"

#include <queue>
#include <list>
#include <iostream>
#include <bit>
#include <cmath>
#include <algorithm>

void to_col_major(const std::array<uint16_t, Constants::BOARD_ROW>& rows, std::array<uint32_t, Constants::BOARD_COL>& cols)
{
    cols.fill(0);
    for (int r = 0; r < 40; r++) {
        uint16_t row = rows[r];
        if (row == 0) continue; // skip emtpy rows

        int bitPos = 39 - r;    // row 39 to 0

        // bit shifts
        for (int c = 0; c < 10; c++) {
            cols[c] |= static_cast<uint64_t>((row >> c) & 1) << bitPos;
        }
    }
}

int max_height(const std::array<uint32_t, Constants::BOARD_COL> cols)
{
    int height = -1;
    for (int c = 0; c < Constants::BOARD_COL; c++) {
        if (std::__bit_width(cols[c]) > height) {
            height = std::__bit_width(cols[c]);
        }
    }
    return height;
}

int top_row(const std::array<uint16_t, Constants::BOARD_ROW>& rows)
{
    // start at 0 (hidden row) for now
    for (int r = 0; r < Constants::BOARD_ROW; r++) {
        if (rows[r] != 0) {
            return r;
        }
    }
    return (Constants::BOARD_ROW - 1); // 0 indexed
}

std::array<Movement, 6> getAdjSearches(Movement curr)
{
    return {{
        {curr.x + 1, curr.y,     curr.r},
        {curr.x - 1, curr.y,     curr.r},
        {curr.x,     curr.y + 1, curr.r},
        {curr.x,     curr.y,     (curr.r + 1) % 4}, // CW
        {curr.x,     curr.y,     (curr.r + 3) % 4}, // CCW
        {curr.x,     curr.y,     (curr.r + 2) % 4}  // 180
    }};
}

std::vector<Movement> moveSearch(GameState& state)
{
    std::vector<Movement> legalMoves;
    if (state.currentPiece == PIECE_N) return legalMoves;

    Movement start = {3, 18, 0};
    if (is_colliding(state.board, state.currentPiece, start.r, start.x, start.y)) {
        return legalMoves; // top out or spawn blocked
    }

    bool visited[12][40][4] = {false}; // x, y, rotation array
    std::queue<Movement> toTest;

    visited[start.x + 2][start.y][start.r] = true;
    toTest.push(start);

    while (!toTest.empty()) {
        Movement curr = toTest.front();
        toTest.pop();

        // printf("X: %d, Y: %d, R: %d\n", curr.x, curr.y, curr.r);

        if (is_colliding(state.board, state.currentPiece, curr.r, curr.x, curr.y + 1)) {
            legalMoves.push_back(curr);
        }

        std::array<Movement, 6> adj = getAdjSearches(curr);
        for (int i = 0; i < 6; i++) {
            int nx = adj[i].x;
            int ny = adj[i].y;
            int nr = adj[i].r;

            if (i < 3) {
                // Translation (Right, Left, Down)
                if (nx < -2 || nx > 9 || ny < 0 || ny >= Constants::BOARD_ROW) continue;
                if (!visited[nx + 2][ny][nr] &&
                    !is_colliding(state.board, state.currentPiece, nr, nx, ny)) {
                    visited[nx + 2][ny][nr] = true;
                    toTest.push({nx, ny, nr});
                }
            } else {
                // Rotation (try_rotate updates nx, ny by reference if a kick is used!)
                if (try_rotate(state.board, state.currentPiece, curr.r, nx, ny, nr)) {
                    if (nx >= -2 && nx <= 9 && ny >= 0 && ny < Constants::BOARD_ROW &&
                        !visited[nx + 2][ny][nr]) {
                        visited[nx + 2][ny][nr] = true;
                        toTest.push({nx, ny, nr});
                    }
                }
            }
        }
    }

    return legalMoves;
}

float evaluate_move(const GameState& afterLock, int linesCleared) {
    int colHeights[Constants::BOARD_COL] = {0};
    uint16_t covered = 0;
    int holes = 0;

    // extract column heights & count all holes
    for (int r = 0; r < Constants::BOARD_ROW; r++) {
        uint16_t row = afterLock.board.rows[r] & Constants::ROW_MASK;
        if (row == 0 && covered == 0) continue; // Skip empty sky

        // newly hit column has its top block at row 'r' -> height = 40 - r
        uint16_t newTops = row & ~covered;
        if (newTops) {
            for (int c = 0; c < Constants::BOARD_COL; c++) {
                if (newTops & (1 << c)) {
                    colHeights[c] = Constants::BOARD_ROW - r;
                }
            }
        }

        // empty cells under seen blocks are holes
        holes += std::__popcount<uint16_t>(covered & ~row);
        covered |= row;
    }

    // get height, max height, and bumpiness
    int aggHeight = 0;
    int maxHeight = 0;
    int bumpiness = 0;

    float score = 0.0f;

    for (int c = 0; c < Constants::BOARD_COL; c++) {
        aggHeight += colHeights[c];
        maxHeight = std::max(maxHeight, colHeights[c]);
        int wellDepth = std::max(0, colHeights[8] - colHeights[9]);
        score += 1.5f * std::min(wellDepth, 4);
        if (c < Constants::BOARD_COL - 2) {
            bumpiness += std::abs(colHeights[c] - colHeights[c + 1]);
        }
    }

    // initial weighted sum (basic weights)
    score -= 0.51f * aggHeight;
    score -= 0.18f * bumpiness;
    score -= 7.50f * holes;


    if (linesCleared == 4) {
        score += 8.00f;
        if (afterLock.attackState.b2bChain > 1) {
            score += 4.00f;
        }
    } else {
        if (afterLock.garbageCleared < 0 && maxHeight <= 12) {
            score -= 4.0f;
        }
    }
    // score += 0.76f * (linesCleared * linesCleared); // reward quads more than singles for now

    // penalty to hopefully avoid topout
    if (maxHeight > 16) {
        score -= 2.0f * (maxHeight - 16) * (maxHeight - 16);
    }

    return score;
}