#pragma once

#include "constants.h"
#include "raylib.h"
#include "engine.h"

int col_to_px(int col);
int row_to_py(int row);

void draw_hold_box(PieceType holdPiece, int boardLeft, int boardTop, const Color colors[], bool canHold);

void draw_next_box(std::deque<PieceType> nextQueue, int boardRight, int boardTop, const Color colors[]);

void draw_garbage_meter(const std::deque<GarbagePacket> incGarbage, int boardLeft, int boardTop);

void draw_ghost_piece(GameState state);

void display_stats(GameState state, GameState opponentState);


void ui_lock_piece(const GameState& state, uint8_t color_board[Constants::BOARD_ROW][Constants::BOARD_COL], int dropY);

void ui_clear_lines(const GameState& state, uint8_t color_board[Constants::BOARD_ROW][Constants::BOARD_COL]);

void ui_push_garbage(const GameState& state, uint8_t color_board[Constants::BOARD_ROW][Constants::BOARD_COL], int linesTanked);