#pragma once

#include "constants.h"

void to_col_major(const std::array<uint16_t, Constants::BOARD_ROW>& rows, std::array<uint32_t, Constants::BOARD_COL>& cols);