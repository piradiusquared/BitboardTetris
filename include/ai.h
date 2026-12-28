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

struct EvalWeights {
    float aggHeight    = -0.17f;
    float bumpiness    = -0.21f;
    float holes        = -7.50f;
    float holeDepth    = -0.65f;
    float wellBonus    =  1.50f;
    float holdI        =  1.50f;
    float b2bActive    =  3.00f;
    float panicHeight  = -1.00f;
    // Step rewards:
    float quadBonus    =  8.00f;
    float quadB2B      =  4.00f;
    float downstack    =  2.00f;
    float skimPenalty  = -6.00f;
    float breakB2B     = -5.00f;
};

struct SearchContext {
    PieceType queue[8]{};
    int queueLen = 0;
    int totalIncoming = 0;
    int readyGarbage = 0;
};

void to_col_major(const std::array<uint16_t, Constants::BOARD_ROW>& rows, std::array<uint32_t, Constants::BOARD_COL>& cols);

int max_height(const std::array<uint32_t, Constants::BOARD_COL> cols);

float evaluate_move(const GameState& afterLock, int linesCleared, int garbageClearedNow);

std::vector<Movement> moveSearch(GameState& state);

// overload function
std::vector<Movement> moveSearch(const BitBoard& board, PieceType piece);


BotDecision beamSearch(const GameState& state, int beamWidth, int depth);

