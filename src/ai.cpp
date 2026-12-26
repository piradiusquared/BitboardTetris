
#include "constants.h"
#include "ai.h"

#include <queue>
#include <iostream>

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



std::array<Movement, 300> moveSearch(const std::array<uint16_t, Constants::BOARD_ROW>& rows)
{
    int topRow = top_row(rows);
    Movement start = {3, topRow, 0};

    bool visited[40][12][4] = {0, 0, 0}; // x, y, rotation array
    std::queue<Movement> q;

    q.push(start);

    while (!q.empty()) {
        Movement curr = q.front();

        printf("X: %d, Y: %d, R: %d\n", curr.x, curr.y, curr.r);

        // add in: x + 1, x - 1, y + 1, CW, CCW, 180. 6 total new "nodes"
    }

}