#include "constants.h"
#include "ai.h"
#include "engine.h"

#include <bit>
#include <cmath>
#include <algorithm>
#include <string>

int top_row(const std::array<uint16_t, Constants::BOARD_ROW>& rows)
{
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

static void canonical_pos(PieceType piece, int x, int y, int r, int& cx, int& cy, int& cr) {
    cx = x; cy = y; cr = r;
    if (piece == PIECE_I || piece == PIECE_S || piece == PIECE_Z) {
        if (cr == 2) { cy += 1; cr = 0; }
        else if (cr == 3) { cx -= 1; cr = 1; }
    }
}

static void record_or_upgrade_move(
    std::vector<Movement>& legalMoves,
    int finalIdx[12][40][4],
    PieceType piece,
    const Movement& m
) {
    int cx, cy, cr;
    canonical_pos(piece, m.x, m.y, m.r, cx, cy, cr);

    int& idx = finalIdx[cx + 2][cy][cr];
    if (idx == -1) {
        idx = (int)legalMoves.size();
        legalMoves.push_back(m);
    } else if (m.spin.isSpin) {
        SpinResult& existing = legalMoves[idx].spin;
        if (!existing.isSpin || (existing.isMini && !m.spin.isMini)) {
            legalMoves[idx] = m;
        }
    }
}

std::vector<Movement> moveSearch(const BitBoard& board, PieceType currentPiece)
{
    std::vector<Movement> legalMoves;
    if (currentPiece == PIECE_N) return legalMoves;

    bool visited[12][40][4] = {false};
    int finalIdx[12][40][4];
    std::fill_n(&finalIdx[0][0][0], 12 * 40 * 4, -1);

    Movement toTest[1920];
    int head = 0, tail = 0;

    int safeY = top_row(board.rows) - 4;
    if (safeY > 18) {
        int maxRot = (currentPiece == PIECE_O) ? 1 : 4;
        for (int r = 0; r < maxRot; r++) {
            for (int x = -2; x <= 9; x++) {
                if (!is_colliding(board, currentPiece, r, x, safeY)) {
                    visited[x + 2][safeY][r] = true;
                    toTest[tail++] = {x, safeY, r};
                }
            }
        }
    } else {
        if (!is_colliding(board, currentPiece, 0, 3, 18)) {
            visited[3 + 2][18][0] = true;
            toTest[tail++] = {3, 18, 0};
        } else {
            return legalMoves;
        }
    }

    while (head < tail) {
        Movement curr = toTest[head++];

        if (is_colliding(board, currentPiece, curr.r, curr.x, curr.y + 1)) {
            record_or_upgrade_move(legalMoves, finalIdx, currentPiece, curr);
        }

        int maxSearches = (currentPiece == PIECE_O) ? 3 : 6;
        std::array<Movement, 6> adj = getAdjSearches(curr);
        for (int i = 0; i < maxSearches; i++) {
            int nx = adj[i].x;
            int ny = adj[i].y;
            int nr = adj[i].r;

            if (i < 3) {
                if (i == 2) {
                    ny = get_drop_y(board, currentPiece, nr, nx, curr.y);
                    if (ny == curr.y) continue;
                }
                if (nx < -2 || nx > 9 || ny < 0 || ny >= Constants::BOARD_ROW) continue;
                if (!visited[nx + 2][ny][nr] &&
                    !is_colliding(board, currentPiece, nr, nx, ny)) {
                    visited[nx + 2][ny][nr] = true;
                    toTest[tail++] = {nx, ny, nr};
                }
            } else {
                int kickIdx = 0;
                if (try_rotate(board, currentPiece, curr.r, nx, ny, nr, kickIdx)) {
                    if (nx >= -2 && nx <= 9 && ny >= 0 && ny < Constants::BOARD_ROW) {
                        if (!visited[nx + 2][ny][nr]) {
                            visited[nx + 2][ny][nr] = true;
                            toTest[tail++] = {nx, ny, nr};
                        }

                        if (is_colliding(board, currentPiece, nr, nx, ny + 1)) {
                            SpinResult spin{};
                            if (currentPiece == PIECE_T) {
                                spin = check_tspin_overload(board, nr, nx, ny, kickIdx);
                            } else {
                                spin = check_allspin_overload(board, currentPiece, nr, nx, ny);
                            }
                            if (spin.isSpin) {
                                record_or_upgrade_move(legalMoves, finalIdx, currentPiece, {nx, ny, nr, spin});
                            }
                        }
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

        if (row) {
            for (int c = 0; c < Constants::BOARD_COL; c++) {
                if (row & (1 << c)) {
                    blocksInCol[c]++;
                }
            }
        }

        covered |= row;
    }

    // Check TSD slots BEFORE bumpLimit/well checks so clean T-slots don't count as messy holes
    int tSlots = 0;
    for (int c = 0; c <= Constants::BOARD_COL - 3; c++) {
        int hMid  = colHeights[c + 1];
        int rStem = Constants::BOARD_ROW - 1 - hMid;
        int rMid  = rStem - 1;
        int rTop  = rStem - 2;

        if (rTop < 20 || rStem >= Constants::BOARD_ROW) continue;

        bool leftTSD = (colHeights[c + 2] == hMid + 1) &&
                       s.board.is_filled(c, rStem) &&
                       !s.board.is_filled(c, rMid) &&
                       s.board.is_filled(c, rTop);

        bool rightTSD = (colHeights[c] == hMid + 1) &&
                        s.board.is_filled(c + 2, rStem) &&
                        !s.board.is_filled(c + 2, rMid) &&
                        s.board.is_filled(c + 2, rTop);

        if (leftTSD || rightTSD) {
            tSlots++;
        }
    }

    int messyHoles = std::max(0, holes - tSlots);

    int aggHeight = 0, maxHeight = 0, bumpiness = 0, holeDepth = 0;

    int WELL_COL = 6;
    bool protectWell = (messyHoles == 0)
        && (colHeights[WELL_COL] <= colHeights[WELL_COL - 1])
        && (colHeights[WELL_COL] <= colHeights[WELL_COL + 1]);

    for (int c = 0; c < Constants::BOARD_COL; c++) {
        aggHeight += colHeights[c];
        maxHeight = std::max(maxHeight, colHeights[c]);
        holeDepth += blocksAboveHole[c];

        if (c < Constants::BOARD_COL - 1) {
            // Skip both edges touching the Col-6 well
            if (protectWell && (c == WELL_COL - 1 || c == WELL_COL)) continue;

            int diff = std::abs(colHeights[c] - colHeights[c + 1]);
            bumpiness += diff * diff;
        }
    }

    // Keep the 6-wide left side and 3-wide right side level across the well!
    if (protectWell) {
        int bridgeDiff = std::abs(colHeights[WELL_COL - 1] - colHeights[WELL_COL + 1]);
        bumpiness += bridgeDiff * bridgeDiff;
    }



        // int bumpLimit = (messyHoles == 0 && colHeights[9] <= colHeights[8])
        //     ? (Constants::BOARD_COL - 2)  // 0..7 (protects clean Col-9 well)
        //     : (Constants::BOARD_COL - 1); // 0..8 (flattens all 10 cols when digging)

        // for (int c = 0; c < Constants::BOARD_COL; c++) {
        //     aggHeight += colHeights[c];
        //     maxHeight = std::max(maxHeight, colHeights[c]);
        //     holeDepth += blocksAboveHole[c];
        //     if (c < bumpLimit) {
        //         int diff = std::abs(colHeights[c] - colHeights[c + 1]);
        //         bumpiness += diff * diff;
        //     }
        // }


    outMaxHeight = maxHeight;
    outHoles = messyHoles;

    float score = 0.0f;
    score -= 0.17f * aggHeight;
    score -= 0.21f * bumpiness;
    score -= 7.50f * holes;
    score -= 0.65f * holeDepth;

    if (messyHoles == 0) {
        int wellDepth = std::max(0, colHeights[8] - colHeights[9]);
        score += 0.65f * std::min(wellDepth, 4); // Softened so T-Spins compete cleanly
    }

    // if (protectWell) {
    //     int wallMin = std::min(colHeights[WELL_COL - 1], colHeights[WELL_COL + 1]);
    //     int wellDepth = std::max(0, wallMin - colHeights[WELL_COL]);
    //     score += 0.6f * std::min(wellDepth, 4);
    // }

    if (tSlots > 0) {
        float slotVal = (s.holdPiece == PIECE_T) ? 12.0f : 10.0f;
        score += slotVal * std::min(tSlots, 2);
    }

    if (s.holdPiece == PIECE_I) score += 1.5f;
    if (s.holdPiece == PIECE_T) score += 2.5f;

    // Strongly value keeping an active B2B chain alive
    if (s.attackState.b2bChain >= 1) {
        score += 6.0f + 0.5f * std::min(s.attackState.b2bChain, 8);
    }

    int effMaxH = maxHeight + extraRows;
    if (effMaxH > 15) {
        score -= 1.0f * (effMaxH - 13) * (effMaxH - 13);
    }
    return score;
}

float step_reward(int linesCleared, int searchAttack, int prevB2B, bool isSpin, bool isMini,
                  int garbageClearedNow, int maxHeight, int messyHoles, int incomingLines, int extraRows) {
    float reward = 2.0f * searchAttack;

    bool emergency = (maxHeight + extraRows >= 18) || (messyHoles >= 7) || (incomingLines >= 10 && maxHeight >= 15);
    bool b2bKeeper = (linesCleared == 4) || isSpin || isMini;

    if (linesCleared > 0) {
        if (b2bKeeper) {
            if (prevB2B >= 1) reward += 4.5f;
            if (isSpin) {
                reward += (!isMini) ? 4.5f : 4.0f;
            }
        } else {
            // Non-B2B clear (Single / Double / Triple)
            if (emergency) {
                reward += 2.0f * linesCleared; // True emergency: break B2B to survive
            } else if (prevB2B >= 1) {
                // Fiercely protect active B2B until impossible
                reward -= 7.0f * linesCleared;
                reward -= 12.0f;
            } else if (messyHoles == 0 && garbageClearedNow == 0 && maxHeight <= 14) {
                // Clean board with no B2B yet: avoid wasteful skims
                reward -= 6.0f * linesCleared;
            } else if (messyHoles > 0 || incomingLines >= 4) {
                // No B2B to lose and messy/pressured: clean up cheese
                reward += 1.5f * linesCleared;
            }
        }
    }

    return reward;
}

static SearchContext build_search_context(const GameState& state) {
    SearchContext ctx;
    // Allow 6 so Turn-1 empty-Hold branches don't run dry at depth=5
    // (For strict 5-preview play, keep 5 here and pass depth = 4!)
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

        bool clearedGarbage = (child.sim.garbageCleared - prevGarbage) > 0;

        int attack = calculate_attack_overload(child.sim.attackState, cleared, m.spin, is_board_empty(child.sim.board), clearedGarbage);

        // Strip Surge payout so the bot never intentionally breaks B2B to cash out Surge
        bool b2bKeeper = (cleared == 4) || m.spin.isSpin;
        int surgePaid = (!b2bKeeper && cleared > 0 && prevB2B >= 3) ? prevB2B : 0;
        int searchAttack = std::max(0, attack - surgePaid);

        child.sim.currentPiece = (child.sim.bagIdx < ctx.queueLen) ? ctx.queue[child.sim.bagIdx++] : PIECE_N;

        int maxH = 0, messyHoles = 0;
        int extraRows = (depthIdx == 0 && cleared == 0) ? ctx.readyGarbage : 0;
        int activeIncoming = (depthIdx == 0) ? ctx.totalIncoming : 0;

        float bScore = evaluate_board(child.sim, maxH, messyHoles, extraRows);
        float reward = step_reward(cleared, searchAttack, prevB2B, m.spin.isSpin, m.spin.isMini,
            child.sim.garbageCleared - prevGarbage, maxH, messyHoles, activeIncoming, extraRows);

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



/**
 * #############################################################################
 * MOVEMENT
 * #############################################################################
 */

std::vector<std::string> reconstruct_keys(const PathNode toTest[], int endIdx) {
    static const char* KEY_NAMES[6] = {
        "moveRight", "moveLeft", "softDrop", "rotateCW", "rotateCCW", "rotate180"
    };

    std::vector<std::string> keys;
    for (int idx = endIdx; idx > 0; idx = toTest[idx].parentIdx) {
        keys.push_back(KEY_NAMES[toTest[idx].action]);
    }
    std::reverse(keys.begin(), keys.end());
    keys.push_back("hardDrop");
    return keys;
}

std::vector<std::string> find_input_path(const BitBoard& board, PieceType piece, const Movement& target) {
    if (piece == PIECE_N) return {};

    // Already at target right at spawn?
    if (!target.spin.isSpin && target.x == 3 && target.y == 18 && target.r == 0) {
        return { "hardDrop" };
    }

    bool visited[12][40][4] = {false};
    PathNode toTest[1920];
    int head = 0, tail = 0;

    if (is_colliding(board, piece, 0, 3, 18)) return {};
    visited[3 + 2][18][0] = true;
    toTest[tail++] = { 3, 18, 0, -1, -1 };

    int maxSearches = (piece == PIECE_O) ? 3 : 6;

    while (head < tail) {
        int currIdx = head++;
        PathNode curr = toTest[currIdx];

        std::array<Movement, 6> adj = getAdjSearches({ curr.x, curr.y, curr.r });
        for (int i = 0; i < maxSearches; i++) {
            int nx = adj[i].x;
            int ny = adj[i].y;
            int nr = adj[i].r;

            if (i < 3) {
                if (i == 2) {
                    // sdf: 41 -> softDrop plunges straight to surface!
                    ny = get_drop_y(board, piece, nr, nx, curr.y);
                    if (ny == curr.y) continue;
                }

                if (nx < -2 || nx > 9 || ny < 0 || ny >= Constants::BOARD_ROW) continue;
                if (!visited[nx + 2][ny][nr] && !is_colliding(board, piece, nr, nx, ny)) {
                    visited[nx + 2][ny][nr] = true;
                    toTest[tail] = { nx, ny, nr, currIdx, i };

                    if (!target.spin.isSpin && nx == target.x && ny == target.y && nr == target.r) {
                        return reconstruct_keys(toTest, tail);
                    }
                    tail++;
                }
            } else {
                int kickIdx = 0;
                if (try_rotate(board, piece, curr.r, nx, ny, nr, kickIdx)) {
                    if (nx >= -2 && nx <= 9 && ny >= 0 && ny < Constants::BOARD_ROW) {
                        // Check if this rotation lands directly on our target placement
                        if (nx == target.x && ny == target.y && nr == target.r) {
                            if (!target.spin.isSpin) {
                                toTest[tail] = { nx, ny, nr, currIdx, i };
                                return reconstruct_keys(toTest, tail);
                            }
                            SpinResult spin = (piece == PIECE_T)
                                ? check_tspin_overload(board, nr, nx, ny, kickIdx)
                                : check_allspin_overload(board, piece, nr, nx, ny);

                            if (spin.isSpin && (target.spin.isMini || !spin.isMini)) {
                                toTest[tail] = { nx, ny, nr, currIdx, i };
                                return reconstruct_keys(toTest, tail);
                            }
                        }

                        if (!visited[nx + 2][ny][nr]) {
                            visited[nx + 2][ny][nr] = true;
                            toTest[tail++] = { nx, ny, nr, currIdx, i };
                        }
                    }
                }
            }
        }
    }

    return { "hardDrop" }; // Fallback if unreachable without mid-air y+1
}