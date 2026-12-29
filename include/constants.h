#pragma once

#include <cstdint>
#include <array>
#include <deque>
#include "raylib.h"

namespace Constants {
    inline constexpr int BOARD_COL = 10;
    inline constexpr int BOARD_ROW = 40; // Row 0..1 = Hidden Spawn Rows, Row 2..21 = Visible Rows
    inline constexpr uint16_t ROW_MASK = 0x03FF;
};

enum PieceType {
    PIECE_N = -1,
    PIECE_Z = 0,
    PIECE_L,
    PIECE_O,
    PIECE_S, 
    PIECE_I, 
    PIECE_J, 
    PIECE_T, 
};

const Color PIECE_COLORS[9] = {
    SKYBLUE,    // 0 = I-Piece
    BLUE,       // 1 = J-Piece
    ORANGE,     // 2 = L-Piece
    YELLOW,     // 3 = O-Piece
    GREEN,      // 4 = S-Piece
    PURPLE,     // 5 = T-Piece
    RED,        // 6 = Z-Piece
    BLACK,      // 7 = Empty cell
    GRAY        // 8 = garbage
};

// Color ID shit
constexpr uint8_t EMPTY_COLOR_ID = 7; // Index 7 = BLACK (Empty)
constexpr uint8_t TEST_COLOR_ID  = 8; // Index 8 = GRAY (For test blocks / floor)

// Piece data. note: LSB
struct PieceData {
    uint16_t shape[4][4];
};

constexpr std::array<PieceData, 7> PIECES = {{
    // 0. I-PIECE
    {{{0b0000, 0b1111, 0b0000, 0b0000},
      {0b0100, 0b0100, 0b0100, 0b0100},
      {0b0000, 0b0000, 0b1111, 0b0000},
      {0b0010, 0b0010, 0b0010, 0b0010}}},

    // 1. J-PIECE
    {{{0b0001, 0b0111, 0b0000, 0b0000},
      {0b0110, 0b0010, 0b0010, 0b0000},
      {0b0000, 0b0111, 0b0100, 0b0000},
      {0b0010, 0b0010, 0b0011, 0b0000}}},

    // 2. L-PIECE
    {{{0b0100, 0b0111, 0b0000, 0b0000},
      {0b0010, 0b0010, 0b0110, 0b0000},
      {0b0000, 0b0111, 0b0001, 0b0000},
      {0b0011, 0b0010, 0b0010, 0b0000}}},

    // 3. O-PIECE
    {{{0b0110, 0b0110, 0b0000, 0b0000},
      {0b0110, 0b0110, 0b0000, 0b0000},
      {0b0110, 0b0110, 0b0000, 0b0000},
      {0b0110, 0b0110, 0b0000, 0b0000}}},

    // 4. S-PIECE
    {{{0b0110, 0b0011, 0b0000, 0b0000},
      {0b0010, 0b0110, 0b0100, 0b0000},
      {0b0000, 0b0110, 0b0011, 0b0000},
      {0b0001, 0b0011, 0b0010, 0b0000}}},

    // 5. T-PIECE
    {{{0b0010, 0b0111, 0b0000, 0b0000},
      {0b0010, 0b0110, 0b0010, 0b0000},
      {0b0000, 0b0111, 0b0010, 0b0000},
      {0b0010, 0b0011, 0b0010, 0b0000}}},

    // 6. Z-PIECE
    {{{0b0011, 0b0110, 0b0000, 0b0000},
      {0b0100, 0b0110, 0b0010, 0b0000},
      {0b0000, 0b0011, 0b0110, 0b0000},
      {0b0010, 0b0011, 0b0001, 0b0000}}}
}};


// Rotation data
struct RotationVec {int x; int y; };

const RotationVec KICKS_STD[8][5] = {
    {{0, 0}, {-1, 0}, {-1, -1}, {0, 2},  {-1, 2}}, // 0 -> R
    {{0, 0}, {1, 0},  {1, 1},   {0, -2}, {1, -2}}, // R -> 0
    {{0, 0}, {1, 0},  {1, 1},   {0, -2}, {1, -2}}, // R -> 2
    {{0, 0}, {-1, 0}, {-1, -1}, {0, 2},  {-1, 2}}, // 2 -> R

    {{0, 0}, {1, 0},  {1, -1},  {0, 2},  {1, 2}}, // 2 -> L
    {{0, 0}, {-1, 0}, {-1, 1},  {0, -2},  {-1, -2}}, // L -> 2
    {{0, 0}, {-1, 0}, {-1, 1},  {0, -2},  {-1, -2}}, // L -> 0
    {{0, 0}, {1, 0},  {1, -1},  {0, 2},  {1, 2}} // 0 -> L
};


// SRS+ I table
// const RotationVec KICKS_I[8][5] = {
//     {{0, 0}, {-2, 0},   {1, 0}, {-2, 1}, {1, -2}}, // 0 -> R
//     {{0, 0}, {2, 0},  {-1, 0},  {2, -1},  {-1, 2}}, // R -> 0

//     {{0, 0}, {-1, 0}, {2, 0},  {-1, -2},  {2, 1}}, // R -> 2
//     {{0, 0}, {1, 0},  {-2, 0},  {1, 2},  {-2, -1}}, // 2 -> R

//     {{0, 0}, {2, 0},  {-1, 0},  {2, -1},  {-1, 2}}, // 2 -> L
//     {{0, 0}, {-2, 0},  {1, 0},  {-2, 1},   {1, -2}}, // L -> 2

//     {{0, 0}, {1, 0},  {-2, 0}, {1, 2},  {-2, -1}}, // L -> 0
//     {{0, 0}, {-1, 0}, {2, 0},  {-1, -2},   {2, 1}}, // 0 -> L


// };

const RotationVec KICKS_I[8][5] = {
    {{0, 0}, { 1, 0}, {-2, 0}, {-2,  1}, { 1, -2}}, // 0 -> R
    {{0, 0}, {-1, 0}, { 2, 0}, {-1,  2}, { 2, -1}}, // R -> 0
    {{0, 0}, {-1, 0}, { 2, 0}, {-1, -2}, { 2,  1}}, // R -> 2
    {{0, 0}, {-2, 0}, { 1, 0}, {-2, -1}, { 1,  2}}, // 2 -> R
    {{0, 0}, { 2, 0}, {-1, 0}, { 2, -1}, {-1,  2}}, // 2 -> L
    {{0, 0}, { 1, 0}, {-2, 0}, { 1, -2}, {-2,  1}}, // L -> 2
    {{0, 0}, { 1, 0}, {-2, 0}, { 1,  2}, {-2, -1}}, // L -> 0
    {{0, 0}, {-1, 0}, { 2, 0}, { 2,  1}, {-1, -2}}  // 0 -> L
};

// const RotationVec KICKS_OE[4][6] = {
//     {{0, 0}, { 0, -1}, { 1, -1}, {-1, -1}, { 1, 0}, {-1, 0}},
//     {{0, 0}, { 1,  0}, { 1, -2}, { 1, -1}, { 0,-2}, { 0,-1}},
//     {{0, 0}, { 0,  1}, {-1,  1}, { 1,  1}, {-1, 0}, { 1, 0}}, 
//     {{0, 0}, {-1,  0}, {-1, -2}, {-1, -1}, { 0,-2}, { 0,-1}}  
// };

const RotationVec KICKS_OE[4][6] = {
    {{0, 0}, { 0, -1}, { 1, -1}, {-1, -1}, { 1, 0}, {-1, 0}}, // 0 -> 2
    {{0, 0}, { 1,  0}, { 1, -2}, { 1, -1}, { 0,-2}, { 0,-1}}, // 1 -> 3
    {{0, 0}, { 0,  1}, {-1, -1}, { 1, -1}, {-1, 0}, { 1, 0}}, // 2 -> 0 <-- FIXED (-1 on tests 2 & 3!)
    {{0, 0}, {-1,  0}, {-1, -2}, {-1, -1}, { 0,-2}, { 0,-1}}  // 3 -> 1
};

// -----------------------------------------------------------------------------
// GUI CONSTANTS & HELPERS
// -----------------------------------------------------------------------------
constexpr int CELL_SIZE = 30;
constexpr int MARGIN_LEFT = 160; // Room on left for stats/HOLD
constexpr int MARGIN_TOP = 60;   // 60px (2 cells) space above board for floating spawns!

constexpr int PREVIEW_CELL_SIZE = 22;
constexpr int BOX_WIDTH = 120;
constexpr int HEADER_H = 24;
constexpr int BOX_GAP = 16;
