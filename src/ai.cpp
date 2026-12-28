
#include "constants.h"
#include "ai.h"
#include "engine.h"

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

static SearchContext build_search_context(const GameState& state) {
    SearchContext ctx;
    ctx.queueLen = std::min<int>(5, (int)state.bag.size());
    for (int i = 0; i < ctx.queueLen; i++) {
        ctx.queue[i] = state.bag[i];
    }

    bool hitDelay = false;
    for (const auto& p : state.incGarbage) {
        ctx.totalIncoming += p.lines;
        if (!hitDelay && p.delayTimer <= 0.0f) {
            ctx.readyGarbage += p.lines;
        } else {
            hitDelay = true;
        }
    }
    ctx.readyGarbage = std::min(ctx.readyGarbage, 8);
    return ctx;
}

static bool try_sim_hold(SearchState& s, const SearchContext& ctx) {
    if (s.holdPiece == PIECE_N) {
        if (s.bagIdx >= ctx.queueLen) return false;
        s.holdPiece = s.currentPiece;
        s.currentPiece = ctx.queue[s.bagIdx++];
    } else {
        std::swap(s.currentPiece, s.holdPiece);
    }
    return true;
}

static void prune_beam(std::vector<BeamNode>& nextBeam, int beamWidth) {
    auto cmp = [](const BeamNode& a, const BeamNode& b) {
        return a.totalScore > b.totalScore;
    };
    if ((int)nextBeam.size() > beamWidth) {
        std::partial_sort(nextBeam.begin(), nextBeam.begin() + beamWidth, nextBeam.end(), cmp);
        nextBeam.resize(beamWidth);
    } else {
        std::sort(nextBeam.begin(), nextBeam.end(), cmp);
    }
}

static void expand_branch(
    const BeamNode& parent,
    const SearchState& branchBase,
    bool usedHoldHere,
    int depthIdx,
    const SearchContext& ctx,
    std::vector<BeamNode>& nextBeam
) {
    if (branchBase.currentPiece == PIECE_N) return;

    std::vector<Movement> moves = moveSearch(branchBase.board, branchBase.currentPiece);
    for (const Movement& m : moves) {
        BeamNode child;
        child.sim = branchBase;

        int prevGarbage = child.sim.garbageCleared;
        int prevB2B = child.sim.attackState.b2bChain;

        lock_piece_overload(child.sim.board, branchBase.currentPiece, m.r, m.x, m.y);
        int cleared = clear_lines_overload(child.sim.board, child.sim.garbageCleared);

        SpinResult noSpin;
        calculate_attack_overload(child.sim.attackState, cleared, noSpin, is_board_empty(child.sim.board));

        child.sim.currentPiece = (child.sim.bagIdx < ctx.queueLen) ? ctx.queue[child.sim.bagIdx++] : PIECE_N;

        int maxH = 0, holes = 0;
        int extraRows = (depthIdx == 0 && cleared == 0) ? ctx.readyGarbage : 0;
        int activeIncoming = (depthIdx == 0) ? ctx.totalIncoming : 0;

        float bScore = evaluate_board(child.sim, maxH, holes, extraRows);
        float reward = step_reward(cleared, prevB2B, child.sim.garbageCleared - prevGarbage, maxH, holes, activeIncoming);

        if ((maxH + extraRows) > 20 && cleared == 0) reward -= 1000.0f;

        child.accRewards = parent.accRewards + reward;
        child.totalScore = child.accRewards + bScore;
        child.firstMove = (depthIdx == 0) ? m : parent.firstMove;
        child.firstUsedHold = (depthIdx == 0) ? usedHoldHere : parent.firstUsedHold;

        nextBeam.push_back(child);
    }
}

BotDecision beamSearch(const GameState& state, int beamWidth, int depth) {
    SearchContext ctx = build_search_context(state);

    BeamNode root;
    root.sim = { state.board, state.currentPiece, state.holdPiece, state.attackState, state.garbageCleared, 0 };

    std::vector<BeamNode> beam = { root };
    bool hasRootMoves = false;

    for (int d = 0; d <= depth; d++) {
        std::vector<BeamNode> nextBeam;
        nextBeam.reserve(beam.size() * 40);

        for (const BeamNode& parent : beam) {
            expand_branch(parent, parent.sim, false, d, ctx, nextBeam);

            bool allowHold = (d == 0) ? state.canHold : true;
            SearchState holdSim = parent.sim;
            if (allowHold && try_sim_hold(holdSim, ctx) && holdSim.currentPiece != parent.sim.currentPiece) {
                expand_branch(parent, holdSim, true, d, ctx, nextBeam);
            }
        }

        if (nextBeam.empty()) break;
        if (d == 0) hasRootMoves = true;

        prune_beam(nextBeam, beamWidth);
        beam = std::move(nextBeam);
    }

    if (!hasRootMoves || beam.empty()) return { {}, false, false };
    return { beam[0].firstMove, beam[0].firstUsedHold, true };
}