#pragma once

#include "constants.h"

struct BitBoard {
    // Row 0..19: Hidden above ceiling
    // Row 20..21: Visible 10x20 board
    array<uint16_t, Constants::BOARD_ROW> rows = {0};
    array<uint16_t, Constants::BOARD_COL> cols = {0};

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
    int pieceX;
    int pieceY;
    int rotation;

    bool lastMoveRotate;
    int lastKickIdx;

    // Queue and hold
    PieceType holdPiece;
    bool canHold;
    deque<PieceType> bag;

    // Attack and stats
    AttackState attackState;
    deque<GarbagePacket> incGarbage;

    int piecesPlaced;
    int totalAttack;
    
    bool isGameOver;

    // Functions
    bool is_colliding(const BitBoard& board, PieceType pieceType, int rotation, int pieceX, int pieceY);
    bool try_rotate(const BitBoard& board, PieceType pieceType, int& rotation, 
        int rotationNext, int& pieceX, int& pieceY, 
        bool& lastMoveRotate, int& lastKickIdx);
    int get_drop_y(BitBoard& board, PieceType pieceType, int rotation, int pieceX, int pieceY);
    void lock_piece(const BitBoard& board, PieceType pieceType, int rotation, int pieceX, int pieceY);
    int clear_lines(const BitBoard& board, int& garbageCleared);

    SpinResult check_tspin(const BitBoard& board, int pieceX, int dropY, int rotation, int lastKickIdx);
    SpinResult check_allspin(const BitBoard& board, PieceType pieceType, int rotation, int pieceX, int dropY);

    int calculate_attack(AttackState& attackState, int linesCleared, SpinResult spinResult, bool isAllClear);
    void resolve_garbage_and_attack(const BitBoard& board, AttackState& state, AttackState& opponentState, int linesCleared, int attackGen);
};