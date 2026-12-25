
#include "constants.h"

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