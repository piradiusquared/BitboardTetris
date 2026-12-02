#include "constants.h"
#include "board.h"

#include <array>

using namespace std;

bool BitBoard::is_filled(int col, int row) const {
    if (col < 0 || col >= Constants::BOARD_COL || row < 0 || row >= Constants::BOARD_ROW) return false;
    return (rows[row] & (1 << col)) != 0;
}

bool BitBoard::is_row_full(int r) const {
    return rows[r] == 0b1111111111;
}

void BitBoard::reset() {
    rows = {0};
    cols = {0};
}