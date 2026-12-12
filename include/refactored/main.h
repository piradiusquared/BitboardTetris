#pragma once

#include <cstdint>

#include "constants.h"
#include "raylib.h"

uint8_t colourBoard[40][10];

bool isPaused = false;

float dasTimer;
float arrTimer;

void draw_preview_piece(PieceType type, int centerX, int centerY, int cellSize, Color color);

void draw_hold_box(PieceType holdPiece, int boardLeft, int boardTop, const Color colors[]);

void draw_next_box(deque<PieceType> nextQueue, int boardRight, int boardTop, const Color colors[]);

void draw_garbage_meter(const AttackStatePlayer& state, int boardLeft, int boardTop);