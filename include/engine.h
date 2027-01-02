#pragma once

#include "constants.h"

#include <vector>
#include <algorithm>
#include <cmath>
#include <deque>

struct BitBoard {
    // Row 0..19: Hidden above ceiling
    // Row 20..39: Visible 10x20 board
    std::array<uint16_t, Constants::BOARD_ROW> rows = {0};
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
    int b2bChain = 0;
};

struct TetrioRNG {
    uint64_t t = 1;

    void init(int64_t seed);

    uint64_t next();

    double next_float();
};


struct GarbageOptions {
    int capMax = 8;
    float messinessChange = 1.0f;
    float messinessWithin = 0.0f;
    bool messinessNoSame = false; // TETR.IO default is false
    bool messinessCenter = false;
    int messinessTimeout = 0;     // In frames (0 = disabled by default)
    int garbageSpeed = 20;        // Frames before garbage is tankable
    int boardWidth = Constants::BOARD_COL;
    int holeSize = 1;
    int openerPhase = 14;
};

struct IncomingGarbage {
    int frame = 0;      // Frame received/confirmed
    int amount = 0;
};

struct GarbageQueue {
    GarbageOptions options;
    std::vector<IncomingGarbage> queue;

    int lastTankTime = 0;
    int lastColumn = -1; // -1 represents null
    bool hasChangedColumn = false;
    int sent = 0;
    TetrioRNG rng;

    void init(int64_t seed) {
        queue.clear();
        lastTankTime = 0;
        lastColumn = -1;
        hasChangedColumn = false;
        sent = 0;
        rng.init(seed);
    }

    double rngex() {
        return rng.next_float();
    }

    int size() const {
        int total = 0;
        for (const auto& g : queue) total += g.amount;
        return total;
    }

    int column_width() const {
        return std::max(0, options.boardWidth - (options.holeSize - 1));
    }

    int reroll_column() {
        int centerBuffer = options.messinessCenter
            ? (int)std::round(options.boardWidth / 5.0)
            : 0;

        int col = 0;
        if (options.messinessNoSame && lastColumn != -1) {
            col = centerBuffer + (int)std::floor(rngex() * (column_width() - 1 - 2 * centerBuffer));
            if (col >= lastColumn) col++;
        } else {
            col = centerBuffer + (int)std::floor(rngex() * (column_width() - 2 * centerBuffer));
        }

        lastColumn = col;
        return col;
    }

    void receive(const IncomingGarbage& g) {
        if (g.amount > 0) queue.push_back(g);
    }

    // Returns leftover 'send' amount to emit to opponent
    int cancel(int amount, int pieceCount) {
        int send = amount;
        int cancelExtra = 0;

        int currentSize = size();
        if (pieceCount + 1 <= options.openerPhase && currentSize >= sent) {
            cancelExtra += amount;
        }

        while ((send > 0 || cancelExtra > 0) && !queue.empty()) {
            queue[0].amount--;
            if (queue[0].amount <= 0) {
                queue.erase(queue.begin());
                if (rngex() < options.messinessChange) {
                    reroll_column();
                    hasChangedColumn = true;
                }
            }
            if (send > 0) send--;
            else cancelExtra--;
        }

        sent += send;
        return send;
    }

    // Call only when no lines are cleared; return one hole column per tanked line.
    std::vector<int> tank(int frame, int cap, bool hard = true) {
        std::vector<int> columns;
        if (queue.empty()) return columns;

        std::stable_sort(queue.begin(), queue.end(),
            [](const IncomingGarbage& a, const IncomingGarbage& b) {
                return a.frame < b.frame;
            });

        if (options.messinessTimeout > 0 &&
            frame >= lastTankTime + options.messinessTimeout) {
            reroll_column();
            hasChangedColumn = true;
        }

        int lines = std::min(cap, options.capMax);
        int maxReadyFrame = hard ? frame : frame - 1;

        for (int i = 0; i < lines && !queue.empty(); i++) {
            IncomingGarbage& item = queue[0];
            if (item.frame + options.garbageSpeed > maxReadyFrame) break;

            item.amount--;
            int col = lastColumn;
            // IMPORTANT: Keep this exact evaluation order so rngex() runs even when within == 0!
            if ((col == -1 || rngex() < options.messinessWithin) && !hasChangedColumn) {
                col = reroll_column();
                hasChangedColumn = true;
            }

            columns.push_back(col);
            hasChangedColumn = false;

            if (item.amount <= 0) {
                queue.erase(queue.begin());
                if (rngex() < options.messinessChange) {
                    reroll_column();
                    hasChangedColumn = true;
                }
            }
        }

        if (!columns.empty()) {
            lastTankTime = frame;
        }
        return columns;
    }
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

    TetrioRNG bagRng;
    std::deque<PieceType> bag;

    // Attack and stats
    AttackState attackState;
    GarbageQueue garbageQueue;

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
bool is_colliding(const BitBoard& board, PieceType pieceType, int rotation, int pieceX, int pieceY);

int get_rotate_idx(int from, int to);
bool try_rotate(GameState& state, int rotationNext);

int get_drop_y(const GameState& state);
int get_drop_y(const BitBoard& board, PieceType piece, int rot, int x, int y);

void lock_piece(GameState& state);

int clear_lines(GameState& state);
bool is_board_empty(const BitBoard& board);

SpinResult check_tspin(const GameState& state, int dropY);
SpinResult check_allspin(const GameState& state, int dropY);

int calculate_attack(GameState& state, int linesCleared, SpinResult spinResult, bool isAllClear, bool clearedGarbage);
int push_garbage_lines(GameState& state, int count, int hole_col);

ResolveResult resolve_garbage_and_attack(GameState& state, GameState& opponentState, int linesCleared, int attackSent, int currentFrame);

bool is_completely_above_visible(GameState& state, int dropY);

// Helpers

// void fillBag(GameState& state);


// qol

GameState init_state(uint64_t seed);

void reset_state(GameState& state, uint64_t seed);


// overloads
bool try_rotate(const BitBoard& board, PieceType currentPiece, int rotation, int& pieceX, int& pieceY, int direction, int& outKickIdx);

SpinResult check_tspin_overload(const BitBoard& board, int rotation, int pieceX, int dropY, int lastKickIdx);
SpinResult check_allspin_overload(const BitBoard& board, PieceType currentPiece, int rotation, int pieceX, int dropY);

void lock_piece_overload(BitBoard& board, PieceType piece, int rot, int x, int y);
int clear_lines_overload(BitBoard& board, int& garbageCleared);
int calculate_attack_overload(AttackState& attackState, int linesCleared, SpinResult spinResult, bool isAllClear, bool clearedGarbage);
