#pragma once

#include "constants.h"
#include "engine.h"

#include <vector>

struct Movement {
    int x;
    int y;
    int r;
};

struct SearchState {
    BitBoard board;
    PieceType currentPiece;
    PieceType holdPiece;
    AttackState attackState;
    int garbageCleared = 0;
    int bagIdx = 0;
};

struct BeamNode {
    SearchState sim;
    float accRewards = 0.0f;
    float totalScore = 0.0f;
    Movement firstMove{};
    bool firstUsedHold = false;
};

struct BotDecision {
    Movement move{};
    bool useHold = false;
    bool found = false;
};


void to_col_major(const std::array<uint16_t, Constants::BOARD_ROW>& rows, std::array<uint32_t, Constants::BOARD_COL>& cols);

int max_height(const std::array<uint32_t, Constants::BOARD_COL> cols);

float evaluate_move(const GameState& afterLock, int linesCleared, int garbageClearedNow);

std::vector<Movement> moveSearch(GameState& state);

// overload function
std::vector<Movement> moveSearch(const BitBoard& board, PieceType piece);


float evaluate_board(const SearchState& s, int& outMaxHeight);
float step_reward(int linesCleared, int prevB2B, int garbageClearedNow, int maxHeight);

BotDecision beamSearch(const GameState& state, int beamWidth, int depth);

