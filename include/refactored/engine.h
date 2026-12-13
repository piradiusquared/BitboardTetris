#pragma once

#include "constants.h"

struct BitBoard {
    // Row 0..19: Hidden above ceiling
    // Row 20..39: Visible 10x20 board
    array<uint16_t, Constants::BOARD_ROW> rows = {0};
    array<uint64_t, Constants::BOARD_COL> cols = {0}; // fit 40 bits

    bool is_filled(int col, int row) const;

    bool is_row_full(int r) const;

    void reset();
};

struct SpinResult {
    bool isSpin = false;
    bool isMini = false;
};

struct AttackState {
    int combo = -1;
    int b2bChain;
};

struct GameState {
    // Board and piece

    BitBoard board;
    PieceType currentPiece;
    int pieceX = 0;
    int pieceY = 0;
    int rotation = 0;

    bool lastMoveRotate = false;
    int lastKickIdx = 0;

    // Queue and hold
    PieceType holdPiece = PIECE_N;
    bool canHold = true; // defaults true, holdable
    deque<PieceType> bag;

    // Attack and stats
    AttackState attackState;
    deque<GarbagePacket> incGarbage;

    int piecesPlaced;
    int totalAttack;
    
    bool isGameOver;
};

// Functions
bool is_colliding(GameState& state);
// const BitBoard& board, PieceType pieceType, int rotation, int pieceX, int pieceY);

bool try_rotate(GameState& state, int rotationNext);
    // const BitBoard& board, PieceType pieceType, int& rotation, 
    // int rotationNext, int& pieceX, int& pieceY, 
    // bool& lastMoveRotate, int& lastKickIdx);
int get_drop_y(GameState& state);
    // const BitBoard& board, PieceType pieceType, int rotation, int pieceX, int pieceY);
void lock_piece(GameState& state);
    // BitBoard& board, PieceType pieceType, int rotation, int pieceX, int pieceY);
int clear_lines(GameState& state, int& garbageCleared);
    // BitBoard& board, int& garbageCleared);

SpinResult check_tspin(GameState& state, int dropY);
    // const BitBoard& board, int pieceX, int dropY, int rotation, int lastKickIdx);
SpinResult check_allspin(GameState& state, int dropY);
    // const BitBoard& board, PieceType pieceType, int rotation, int pieceX, int dropY);

int calculate_attack(GameState& state, int linesCleared, SpinResult spinResult, bool isAllClear);
    // AttackState& attackState, int linesCleared, SpinResult spinResult, bool isAllClear);
void resolve_garbage_and_attack(GameState& state, GameState& opponentState, int linesCleared, int attackSent);
    // BitBoard& board, AttackState& state, AttackState& opponentState, int linesCleared, int attackGen);