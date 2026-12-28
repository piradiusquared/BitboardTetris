
#include "constants.h"
#include "ai.h"
#include "engine.h"

#include <queue>
#include <list>
#include <iostream>
#include <bit>
#include <cmath>
#include <algorithm>

void to_col_major(const std::array<uint16_t, Constants::BOARD_ROW>& rows, std::array<uint32_t, Constants::BOARD_COL>& cols)
{
    cols.fill(0);
    for (int r = 0; r < 40; r++) {
        uint16_t row = rows[r];
        if (row == 0) continue; // skip emtpy rows

        int bitPos = 39 - r;    // row 39 to 0

        // bit shifts
        for (int c = 0; c < 10; c++) {
            cols[c] |= static_cast<uint64_t>((row >> c) & 1) << bitPos;
        }
    }
}

int max_height(const std::array<uint32_t, Constants::BOARD_COL> cols)
{
    int height = -1;
    for (int c = 0; c < Constants::BOARD_COL; c++) {
        if (std::__bit_width(cols[c]) > height) {
            height = std::__bit_width(cols[c]);
        }
    }
    return height;
}

int top_row(const std::array<uint16_t, Constants::BOARD_ROW>& rows)
{
    // start at 0 (hidden row) for now
    for (int r = 0; r < Constants::BOARD_ROW; r++) {
        if (rows[r] != 0) {
            return r;
        }
    }
    return Constants::BOARD_ROW; // 40 used as "empty"
}

std::array<Movement, 6> getAdjSearches(Movement curr)
{
    return {{
        {curr.x + 1, curr.y,     curr.r},
        {curr.x - 1, curr.y,     curr.r},
        {curr.x,     curr.y + 1, curr.r},
        {curr.x,     curr.y,     (curr.r + 1) % 4}, // CW
        {curr.x,     curr.y,     (curr.r + 3) % 4}, // CCW
        {curr.x,     curr.y,     (curr.r + 2) % 4}  // 180
    }};
}

std::vector<Movement> moveSearch(GameState& state)
{
    return moveSearch(state.board, state.currentPiece);
}

std::vector<Movement> moveSearch(const BitBoard& board, PieceType currentPiece)
{
    std::vector<Movement> legalMoves;
    if (currentPiece == PIECE_N) return legalMoves;

    bool visited[12][40][4] = {false}; // x, y, rotation array
    bool visitedFinal[12][40][4] = {false}; // for I, S, Z duplicates
    // std::queue<Movement> toTest;
    Movement toTest[1920];
    int head = 0, tail = 0;


    int safeY = top_row(board.rows) - 4;
    if (safeY > 18) {
        int maxRot = (currentPiece == PIECE_O) ? 1 : 4;
        for (int r = 0; r < maxRot; r++) {
            for (int x = -2; x <= 9; x++) {
                if (!is_colliding(board, currentPiece, r, x, safeY)) {
                    visited[x + 2][safeY][r] = true;
                    // toTest.push({x, safeY, r});
                    toTest[tail++] = {x, safeY, r};
                }
            }
        }
    } else {
        if (!is_colliding(board, currentPiece, 0, 3, 18)) {
            visited[3 + 2][18][0] = true;
            // toTest.push({3, 18, 0});
            toTest[tail++] = {3, 18, 0};
        } else {
            return legalMoves; // top out or spawn blocked
        }
    }

    // while (!toTest.empty()) {
    while (head < tail) {
        // Movement curr = toTest.front();
        // toTest.pop();

        Movement curr = toTest[head++];

        // printf("X: %d, Y: %d, R: %d\n", curr.x, curr.y, curr.r);

        if (is_colliding(board, currentPiece, curr.r, curr.x, curr.y + 1)) {
            int cx = curr.x, cy = curr.y, cr = curr.r;
            if (currentPiece == PIECE_I || currentPiece == PIECE_S || currentPiece == PIECE_Z) {
                if (cr == 2) { cy += 1; cr = 0; }
                else if (cr == 3) { cx -= 1; cr = 1; }
            }
            if (!visitedFinal[cx + 2][cy][cr]) {
                visitedFinal[cx + 2][cy][cr] = true;
                legalMoves.push_back(curr); // keep original movement
            }
        }

        int maxSearches = (currentPiece == PIECE_O) ? 3 : 6;
        std::array<Movement, 6> adj = getAdjSearches(curr);
        for (int i = 0; i < maxSearches; i++) {
            int nx = adj[i].x;
            int ny = adj[i].y;
            int nr = adj[i].r;

            if (i < 3) {
                // Translation (Right, Left, Down)
                if (nx < -2 || nx > 9 || ny < 0 || ny >= Constants::BOARD_ROW) continue;
                if (!visited[nx + 2][ny][nr] &&
                    !is_colliding(board, currentPiece, nr, nx, ny)) {
                    visited[nx + 2][ny][nr] = true;
                    // toTest.push({nx, ny, nr});
                    toTest[tail++] = {nx, ny, nr};
                }
            } else {
                // Rotation (try_rotate updates nx, ny by reference if a kick is used!)
                if (try_rotate(board, currentPiece, curr.r, nx, ny, nr)) {
                    if (nx >= -2 && nx <= 9 && ny >= 0 && ny < Constants::BOARD_ROW &&
                        !visited[nx + 2][ny][nr]) {
                        visited[nx + 2][ny][nr] = true;
                        // toTest.push({nx, ny, nr});
                        toTest[tail++] = {nx, ny, nr};

                    }
                }
            }
        }
    }

    return legalMoves;
}

float evaluate_move(const GameState& afterLock, int linesCleared, int garbageClearedNow) {
    int colHeights[Constants::BOARD_COL] = {0};
    uint16_t covered = 0;
    int holes = 0;

    for (int r = 0; r < Constants::BOARD_ROW; r++) {
        uint16_t row = afterLock.board.rows[r] & Constants::ROW_MASK;
        if (row == 0 && covered == 0) continue;

        uint16_t newTops = row & ~covered;
        if (newTops) {
            for (int c = 0; c < Constants::BOARD_COL; c++) {
                if (newTops & (1 << c)) {
                    colHeights[c] = Constants::BOARD_ROW - r;
                }
            }
        }

        holes += std::__popcount<uint16_t>(covered & ~row);
        covered |= row;
    }

    int aggHeight = 0;
    int maxHeight = 0;
    int bumpiness = 0;

    for (int c = 0; c < Constants::BOARD_COL; c++) {
        aggHeight += colHeights[c];
        maxHeight = std::max(maxHeight, colHeights[c]);
        if (c < Constants::BOARD_COL - 1) { // Columns 0..8 only
            bumpiness += std::abs(colHeights[c] - colHeights[c + 1]);
        }
    }

    float score = 0.0f;
    score -= 0.51f * aggHeight;
    score -= 0.18f * bumpiness;
    score -= 7.50f * holes;

    // Well bonus OUTSIDE the loop!
    int wellDepth = std::max(0, colHeights[8] - colHeights[9]);
    score += 1.5f * std::min(wellDepth, 4);

    // Optional: Small bonus for saving an I-piece in Hold
    if (afterLock.holdPiece == PIECE_I) {
        score += 1.5f;
    }

    if (linesCleared == 4) {
        score += 8.00f;
        if (afterLock.attackState.b2bChain >= 1) { // Extends active B2B chain
            score += 4.00f;
        }
    } else if (linesCleared > 0 && garbageClearedNow == 0 && maxHeight <= 12) {
        // Penalize wasting Singles/Doubles/Triples when safe and not clearing garbage
        score -= 4.0f;
    }

    if (maxHeight > 16) {
        score -= 2.0f * (maxHeight - 16) * (maxHeight - 16);
    }

    return score;
}


float evaluate_board(const SearchState& s, int& outMaxHeight, int& outHoles, int extraRows = 0) {
    int colHeights[Constants::BOARD_COL] = {0};
    int blocksInCol[Constants::BOARD_COL] = {0};
    int blocksAboveHole[Constants::BOARD_COL] = {0}; 
    uint16_t covered = 0;
    int holes = 0;

    for (int r = 0; r < Constants::BOARD_ROW; r++) {
        uint16_t row = s.board.rows[r] & Constants::ROW_MASK;
        if (row == 0 && covered == 0) continue;

        uint16_t newTops   = row & ~covered;
        uint16_t holesMask = covered & ~row;

        if (newTops) {
            for (int c = 0; c < Constants::BOARD_COL; c++) {
                if (newTops & (1 << c)) {
                    colHeights[c] = Constants::BOARD_ROW - r;
                }
            }
        }

        if (holesMask) {
            holes += std::__popcount<uint16_t>(holesMask);
            for (int c = 0; c < Constants::BOARD_COL; c++) {
                if (holesMask & (1 << c)) {
                    blocksAboveHole[c] = blocksInCol[c];
                }
            }
        }

        if (row) { // <-- NEW: count every block as we scan downward
            for (int c = 0; c < Constants::BOARD_COL; c++) {
                if (row & (1 << c)) {
                    blocksInCol[c]++;
                }
            }
        }

        covered |= row;
    }

    int aggHeight = 0, maxHeight = 0, bumpiness = 0, holeDepth = 0;

    // Include col 8 vs col 9 whenever holes exist (or col 9 is taller than col 8)
    int bumpLimit = (holes == 0 && colHeights[9] <= colHeights[8])
        ? (Constants::BOARD_COL - 2)  // 0..7 (protects clean Col-9 well)
        : (Constants::BOARD_COL - 1); // 0..8 (flattens all 10 cols when digging!)

    for (int c = 0; c < Constants::BOARD_COL; c++) {
        aggHeight += colHeights[c];
        maxHeight = std::max(maxHeight, colHeights[c]);
        holeDepth += blocksAboveHole[c];
        if (c < bumpLimit) {
            int diff = std::abs(colHeights[c] - colHeights[c + 1]);
            bumpiness += diff * diff; // <-- Quadratic: 1-row step = 1, 10-row cliff = 100!
        }
    }
    outMaxHeight = maxHeight;
    outHoles = holes;

    float score = 0.0f;
    score -= 0.17f * aggHeight;
    score -= 0.21f * bumpiness;
    score -= 7.50f * holes;
    score -= 0.65f * holeDepth;

    if (holes == 0) {
        int wellDepth = std::max(0, colHeights[8] - colHeights[9]);
        score += 1.5f * std::min(wellDepth, 4);
    }

    if (s.holdPiece == PIECE_I) score += 1.5f;
    if (s.attackState.b2bChain >= 1) score += 3.0f; // Keep B2B alive

    int effMaxH = maxHeight + extraRows;
    if (effMaxH > 11) {
        score -= 1.0f * (effMaxH - 11) * (effMaxH - 11);
    }

    return score;
}

float step_reward(int linesCleared, int prevB2B, int garbageClearedNow, int maxHeight, int holes, int incomingLines) {
    float reward = 0.0f;

    bool underPressure = (holes > 0) || (maxHeight > 12) || (incomingLines >= 4);

    if (linesCleared == 4) {
        reward += 8.0f;
        if (prevB2B >= 1) reward += 4.0f;
    } else if (linesCleared > 0) {
        if (underPressure) {
            reward += 2.0f * linesCleared; // downstack if garbage
        } else if (garbageClearedNow == 0) {
            reward -= 6.0f * linesCleared; // Safe 9-0 stack: don't skim!
            if (prevB2B >= 1) reward -= 5.0f;
        }
    }

    return reward;
}

BotDecision beamSearch(const GameState& state, int beamWidth = 25, int depth = 2) {
    PieceType queue[8]; // copy next queue
    int queueLen = std::min<int>(5, (int)state.bag.size());
    for (int i = 0; i < queueLen; i++) {
        queue[i] = state.bag[i];
    }

    BeamNode root;
    root.sim.board = state.board;
    root.sim.currentPiece = state.currentPiece;
    root.sim.holdPiece = state.holdPiece;
    root.sim.attackState = state.attackState;
    root.sim.garbageCleared = state.garbageCleared;
    root.sim.bagIdx = 0;

    std::vector<BeamNode> beam = { root };
    bool hasRootMoves = false;

    int totalIncoming = 0;
    int readyGarbage = 0;
    bool hitDelay = false;
    for (const auto& p : state.incGarbage) {
        totalIncoming += p.lines;
        if (!hitDelay && p.delayTimer <= 0.0f) {
            readyGarbage += p.lines;
        } else {
            hitDelay = true;
        }
    }
    readyGarbage = std::min(readyGarbage, 8);

    for (int d = 0; d <= depth; d++) {
        std::vector<BeamNode> nextBeam;
        nextBeam.reserve(beam.size() * 40);

        auto expandBranch = [&](const BeamNode& parent, const SearchState& branchBase, bool usedHoldHere) {
            if (branchBase.currentPiece == PIECE_N) return;

            std::vector<Movement> moves = moveSearch(branchBase.board, branchBase.currentPiece);
            for (const Movement& m : moves) {
                BeamNode child;
                child.sim = branchBase;

                int prevGarbage = child.sim.garbageCleared;
                int prevB2B = child.sim.attackState.b2bChain;

                lock_piece_overload(child.sim.board, branchBase.currentPiece, m.r, m.x, m.y);
                int cleared = clear_lines_overload(child.sim.board, child.sim.garbageCleared);

                // Update AttackState (so B2B & combo carry across search depths)
                SpinResult noSpin;
                bool allClear = true;
                for (int r = 0; r < Constants::BOARD_ROW; r++) {
                    if (child.sim.board.rows[r] != 0) {
                        allClear = false;
                        break;
                    }
                }
                calculate_attack_overload(child.sim.attackState, cleared, noSpin, allClear);

                // Advance to next piece in queue
                child.sim.currentPiece = (child.sim.bagIdx < queueLen) ? queue[child.sim.bagIdx++] : PIECE_N;

                int maxH = 0;
                int holes = 0;

                int extraRows = (d == 0 && cleared == 0) ? readyGarbage : 0;
                int activeIncoming = (d == 0) ? totalIncoming : 0;

                float bScore = evaluate_board(child.sim, maxH, holes, extraRows);
                float reward = step_reward(cleared, prevB2B, child.sim.garbageCleared - prevGarbage, maxH, holes, activeIncoming);

                // Soft penalty if stacked into Lock-Out territory (rows 0..19) with 0 clears
                if ((maxH + extraRows) > 20 && cleared == 0) {
                    reward -= 1000.0f;
                }

                child.accRewards = parent.accRewards + reward;
                child.totalScore = child.accRewards + bScore;

                if (d == 0) {
                    child.firstMove = m;
                    child.firstUsedHold = usedHoldHere;
                } else {
                    child.firstMove = parent.firstMove;
                    child.firstUsedHold = parent.firstUsedHold;
                }

                nextBeam.push_back(child);
            }
        };

        for (const BeamNode& parent : beam) {
            // 1. Normal placement
            expandBranch(parent, parent.sim, false);

            // 2. Hold placement
            bool allowHold = (d == 0) ? state.canHold : true;
            if (allowHold) {
                SearchState holdSim = parent.sim;
                if (holdSim.holdPiece == PIECE_N) {
                    if (holdSim.bagIdx < queueLen) {
                        holdSim.holdPiece = holdSim.currentPiece;
                        holdSim.currentPiece = queue[holdSim.bagIdx++];
                    } else {
                        continue;
                    }
                } else {
                    std::swap(holdSim.currentPiece, holdSim.holdPiece);
                }

                // Skip expanding Hold if it gave the exact same piece type
                if (holdSim.currentPiece != parent.sim.currentPiece) {
                    expandBranch(parent, holdSim, true);
                }
            }
        }

        if (nextBeam.empty()) break; // Keeps previous surviving beam if depth d topped out
        if (d == 0) hasRootMoves = true;

        // Keep only the top beamWidth branches
        if ((int)nextBeam.size() > beamWidth) {
            std::partial_sort(nextBeam.begin(), nextBeam.begin() + beamWidth, nextBeam.end(),
                [](const BeamNode& a, const BeamNode& b) {
                    return a.totalScore > b.totalScore;
                });
            nextBeam.resize(beamWidth);
        } else {
            std::sort(nextBeam.begin(), nextBeam.end(),
                [](const BeamNode& a, const BeamNode& b) {
                    return a.totalScore > b.totalScore;
                });
        }

        beam = std::move(nextBeam);
    }

    if (!hasRootMoves || beam.empty()) {
        return { {}, false, false };
    }
    return { beam[0].firstMove, beam[0].firstUsedHold, true };
}