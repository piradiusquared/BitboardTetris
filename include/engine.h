#pragma once

#include "constants.h"

struct BitBoard {
    // Row 0..19: Hidden above ceiling
    // Row 20..39: Visible 10x20 board
    std::array<uint16_t, Constants::BOARD_ROW> rows = {0};
    std::array<uint64_t, Constants::BOARD_COL> cols = {0}; // fit 40 bits

    uint64_t garbageRowMask = 0; // 40 bits to track which is garbage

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

struct GarbagePacket {
    int lines;
    int hole_col;
    float delayTimer;
};

struct TetrioRNG {
    uint64_t t = 1;

    void init(int64_t seed);

    uint64_t next();

    double next_float();
};

struct GameState {
    // Board and piece

    BitBoard board;
    PieceType currentPiece = PieceType::PIECE_N;
    int pieceX = 0;
    int pieceY = 0;
    int rotation = 0;

    bool lastMoveRotate = false;
    int lastKickIdx = 0;

    // Queue and hold
    PieceType holdPiece = PieceType::PIECE_N;
    bool canHold = true; // defaults true, holdable

    TetrioRNG rng;
    std::deque<PieceType> bag;

    // Attack and stats
    AttackState attackState = {0};
    std::deque<GarbagePacket> incGarbage;

    TetrioRNG garbageRng;
    int lastGarbageCol = -1;

    int piecesPlaced = 0;
    int totalAttack = 0;
    int garbageCleared = 0;
    
    bool isGameOver = false;
    float matchTime = 0.0f;

};

struct ResolveResult {
    int tanked = 0;
    int sent = 0;
};

void fill_bag_tetrio(GameState& state);

// Functions
bool is_colliding(const GameState& state); // read only
bool is_colliding(const BitBoard& board, PieceType pieceType, int rotation, int pieceX, int pieceY);

int get_rotate_idx(int from, int to);
bool try_rotate(GameState& state, int rotationNext);

int get_drop_y(const GameState& state);
int get_drop_y(const BitBoard& board, PieceType piece, int rot, int x, int y);

void lock_piece(GameState& state);

int clear_lines(GameState& state);
bool is_board_empty(GameState& state);
bool is_board_empty(BitBoard& board);

SpinResult check_tspin(const GameState& state, int dropY);
SpinResult check_allspin(const GameState& state, int dropY);

int calculate_attack(GameState& state, int linesCleared, SpinResult spinResult, bool isAllClear, bool clearedGarbage);
int push_garbage_lines(GameState& state, int count, int hole_col);

ResolveResult resolve_garbage_and_attack(GameState& state, GameState& opponentState, int linesCleared, int attackSent);
void update_garbage_timers(GameState& state, float dt);

int pick_garbage_column(GameState& receiver);


bool is_completely_above_visible(GameState& state, int dropY);

// Helpers

void swap(int *a, int *b);
void fillBag(GameState& state);


// qol

GameState init_state(uint64_t seed);

void reset_state(GameState& state, uint64_t seed);


// overloads
bool try_rotate(const BitBoard& board, PieceType currentPiece, int rotation, int& pieceX, int& pieceY, int direction);
bool try_rotate(const BitBoard& board, PieceType currentPiece, int rotation, int& pieceX, int& pieceY, int direction, int& outKickIdx);

SpinResult check_tspin_overload(const BitBoard& board, int rotation, int pieceX, int dropY, int lastKickIdx);
SpinResult check_allspin_overload(const BitBoard& board, PieceType currentPiece, int rotation, int pieceX, int dropY);

void lock_piece_overload(BitBoard& board, PieceType piece, int rot, int x, int y);
int clear_lines_overload(BitBoard& board, int& garbageCleared);
int calculate_attack_overload(AttackState& attackState, int linesCleared, SpinResult spinResult, bool isAllClear, bool clearedGarbage);
