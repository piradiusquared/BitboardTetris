#pragma once

#include "constants.h"
#include "raylib.h"
#include "engine.h"

void draw_hold_box(PieceType holdPiece, int boardLeft, int boardTop, const Color colors[]);

void draw_next_box(std::deque<PieceType> nextQueue, int boardRight, int boardTop, const Color colors[]);

void draw_garbage_meter(const std::deque<GarbagePacket> incGarbage, int boardLeft, int boardTop);