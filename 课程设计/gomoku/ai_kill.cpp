#include "ai_kill.h"
#include "zobrist.h"
#include <algorithm>
#include <unordered_map>

std::unordered_map<uint64_t, int> killVisited;

bool maxKillSearch(int board[BOARD_SIZE][BOARD_SIZE], uint64_t hash, int role, int depth, int aiPlayer, int humanPlayer, std::vector<Point>& path);

bool minKillSearch(int board[BOARD_SIZE][BOARD_SIZE], uint64_t hash, int role, int depth, int aiPlayer, int humanPlayer, std::vector<Point>& path);

std::vector<Point> findKillPoints(const int board[BOARD_SIZE][BOARD_SIZE], int role, int scoreThreshold, int aiPlayer, int humanPlayer) {
    std::vector<Point> result;
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (board[r][c] == 0 && hasNeighbor(board, r, c, 1)) {
                auto fastScore = [&](int player) -> int {
                    for (int dr = -2; dr <= 2; ++dr) {
                        for (int dc = -2; dc <= 2; ++dc) {
                            if (dr == 0 && dc == 0) continue;
                            int nr = r + dr, nc = c + dc;
                            if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE && board[nr][nc] == player) {
                                return scorePoint(board, r, c, player);
                            }
                        }
                    }
                    return 0;
                };

                if (role == 0) {
                    int s1 = fastScore(aiPlayer);
                    int s2 = fastScore(humanPlayer);
                    if (s1 + s2 >= scoreThreshold) {
                        result.push_back({r, c, s1+s2});
                    }
                }else {
                    int s = fastScore(role);
                    if (s >= scoreThreshold) {
                        result.push_back({r, c, s});
                    }
                }
            }
        }
    }

    std::sort(result.begin(), result.end(), [](const Point& a, const Point& b) {
        return a.score > b.score;
    });

    if (result.size() > 6) {
        result.resize(6);
    }
    return result;
}

bool maxKillSearch(int board[BOARD_SIZE][BOARD_SIZE], uint64_t hash, int role, int depth, int aiPlayer, int humanPlayer, std::vector<Point>& path) {
    if (depth < 0) return false;

    auto it = killVisited.find(hash);
    if (it != killVisited.end() && it -> second >= depth) return false;

    std::vector<Point> points = findKillPoints(board, role, SCORE_FOUR / 2, aiPlayer, humanPlayer);
    if (points.empty()) {
        killVisited[hash] = depth;
        return false;
    }

    for (const auto& p : points) {
        board[p.row][p.col] = role;
        uint64_t nextHash = Zobrist::go(hash, p.row, p.col, role);

        if (isWin(board, p.row, p.col, role)) {
            board[p.row][p.col] = 0;
            path.push_back(p);
            return true;
        }

        if (minKillSearch(board, nextHash, role, depth - 1, aiPlayer, humanPlayer, path)) {
            board[p.row][p.col] = 0;
            path.push_back(p);
            return true;
        }
        board[p.row][p.col] = 0;
    }
    killVisited[hash] = depth;
    return false;
}

bool minKillSearch(int board[BOARD_SIZE][BOARD_SIZE], uint64_t hash, int role, int depth, int aiPlayer, int humanPlayer, std::vector<Point>& path) {
    if (depth < 0) return false;

    auto it = killVisited.find(hash);
    if (it != killVisited.end() && it -> second >= depth) return false;

    int oppRole = (role == 1) ? 2 : 1;

    std::vector<Point> points = findKillPoints(board, 0, SCORE_FOUR / 2, aiPlayer, humanPlayer);
    if (points.empty()) return true;

    for (const auto& p : points) {
        board[p.row][p.col] = oppRole;
        uint64_t nextHash = Zobrist::go(hash, p.row, p.col, oppRole);

        if (isWin(board, p.row, p.col, oppRole)) {
            board[p.row][p.col] = 0;
            killVisited[hash] = depth;
            return false;
        }

       bool m = maxKillSearch(board, nextHash, role, depth - 1, aiPlayer, humanPlayer, path);
        board[p.row][p.col] = 0;

        if (!m) {
            killVisited[hash] = depth;
            return false;
        }
    }
    return true;
}

bool GetKillMove(int board[BOARD_SIZE][BOARD_SIZE],uint64_t hash, int aiPlayer, int humanPlayer, int maxDepth, Point& bestMove) {
    for (int depth = 1; depth <= maxDepth; depth += 2) {
        killVisited.clear();
        std::vector<Point> path;

        if (maxKillSearch(board, hash, aiPlayer, depth, aiPlayer, humanPlayer, path)) {
            if (!path.empty()) {
                bestMove = path.back();
                return true;
            }
        }
    }
    return false;
}