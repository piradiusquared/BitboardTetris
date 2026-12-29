#include <stdio.h> // NULL, printf
#include <stdlib.h> // srand
#include <time.h> // time
#include <vector>
#include <chrono>

#include "ai.h"
#include "engine.h"

// void commit_placement_headless(GameState& state, GameState& opponentState,
//     int dropY, SpinResult spin)
// {
//     bool aboveClutchY = is_completely_above_visible(state, dropY);
//     lock_piece(state);

//     state.canHold = true;
//     int cleared = clear_lines(state);
//     bool allclear = is_board_empty(state);

//     if (aboveClutchY) {
//         if (cleared == 0) {
//             state.isGameOver = true;
//         } else {
//             printf("clutch\n");
//             // clutch alert
//         }
//     }

//     int attack = calculate_attack(state, cleared, spin, allclear);
//     state.totalAttack += attack;
//     int totalTanked = resolve_garbage_and_attack(state, opponentState, cleared, attack);

//     if (state.bag.size() <= 7) {
//         fillBag(state);
//     }
//     state.currentPiece = state.bag.front();
//     state.bag.pop_front();
//     state.pieceX = 3;
//     state.pieceY = 18;
//     state.rotation = 0;
//     if (is_colliding(state)) {
//         state.isGameOver = true;
//     }
//     state.lastMoveRotate = false;
// }

// int main() 
// {
//     const int NUM_GAMES = 50;
//     const int MAX_PIECES = 200;
//     const bool ENABLE_GARBAGE = false; // Toggle false for pure offense, true for cheese test

//     long long totalPieces = 0;
//     long long totalAttack = 0;
//     long long totalGarbageCleared = 0;
//     int topOuts = 0;
//     double totalThinkSec = 0.0;

//     int tspin = 0;
//     int allspin = 0;

//     for (int g = 0; g < NUM_GAMES; g++) {
//         // srand(1000 + g); // Fixed seed per game for repeatable benchmarks!
//         srand(time(NULL));

//         GameState state = init_state();
//         GameState opponentState = init_state();

//         for (int i = 0; i < MAX_PIECES; i++) {
//             // Simulate ~4 PPS tick so garbage travel timers actually expire
//             update_garbage_timers(state, 0.25f);

//             auto t0 = std::chrono::steady_clock::now();
//             BotDecision dec = beamSearch(state, 30, 10);
//             auto t1 = std::chrono::steady_clock::now();
//             totalThinkSec += std::chrono::duration<double>(t1 - t0).count();

//             if (!dec.found) {
//                 state.isGameOver = true;
//                 break;
//             }

//             if (dec.useHold) {
//                 if (state.holdPiece == PieceType::PIECE_N) {
//                     state.holdPiece = state.currentPiece;
//                     state.currentPiece = state.bag.front();
//                     state.bag.pop_front();
//                 } else {
//                     std::swap(state.currentPiece, state.holdPiece);
//                 }
//                 state.canHold = false;
//             }

//             state.pieceX = dec.move.x;
//             state.pieceY = dec.move.y;
//             state.rotation = dec.move.r;

//             if (dec.move.spin.isSpin) tspin += 1;
//             if (dec.move.spin.isMini) allspin += 1;
            

//             commit_placement_headless(state, opponentState, state.pieceY, dec.move.spin);

//             if (state.isGameOver) break;

//             if (ENABLE_GARBAGE && i > 0 && i % 15 == 0) {
//                 state.incGarbage.push_back({ 6 + (rand() % 4), rand() % 10, 0.5f });
//             }
//         }

//         if (state.isGameOver) topOuts++;
//         totalPieces += state.piecesPlaced;
//         totalAttack += state.totalAttack;
//         totalGarbageCleared += state.garbageCleared;
//     }

//     double avgMsPerMove = (totalThinkSec * 1000.0) / std::max(1LL, totalPieces);
//     double maxBotPPS    = totalPieces / std::max(0.001, totalThinkSec);
//     double app          = double(totalAttack) / std::max(1LL, totalPieces);
//     double avgSurvived  = double(totalPieces) / NUM_GAMES;

//     printf("--- Benchmark (%d games, max %d pieces) ---\n", NUM_GAMES, MAX_PIECES);
//     printf("Avg Survived : %.1f pieces (Top-outs: %d/%d)\n", avgSurvived, topOuts, NUM_GAMES);
//     printf("Avg APP      : %.3f\n", app);
//     printf("Avg Garbage  : %.1f cleared/game\n", double(totalGarbageCleared) / NUM_GAMES);
//     printf("Think Speed  : %.2f ms/move (Max Bot PPS: %.1f/s)\n", avgMsPerMove, maxBotPPS);
//     printf("TSPINS       : %d\n", tspin);
//     printf("ALLSPIN      : %d\n", allspin);
// }

#include <iostream>

using namespace std;

int main()
{
    int seed = 1;
    TetrioRNG rng;
    rng.init(seed);

    GameState state;
    fill_bag_tetrio(state);

    for (auto p : state.bag) {
        cout << p << "\n";
    }
}