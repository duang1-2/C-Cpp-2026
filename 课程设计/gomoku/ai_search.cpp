#include "ai_search.h"
#include "zobrist.h"
#include <cstdlib>
#include <unordered_map>
#include <algorithm>

enum TTFlag {EXACT, LOWER_BOUND, UPPER_BOUND};

struct TTEntry {
    int depth;
    int score;
    int flag;
    Point bestMove = {-1, -1, 0};
};

std::unordered_map<uint64_t, TTEntry> transpositionTable;

int maxSearch(int board[BOARD_SIZE][BOARD_SIZE], uint64_t hash, int depth, int alpha, int beta, int aiPlayer, int humanPlayer);

int minSearch(int board[BOARD_SIZE][BOARD_SIZE], uint64_t hash, int depth, int alpha, int beta, int aiPlayer, int humanPlayer);

inline void MakeMove(int board[BOARD_SIZE][BOARD_SIZE], int r, int c, int player) {
    board[r][c] = player;
}

inline void UndoMove(int board[BOARD_SIZE][BOARD_SIZE], int r, int c) {
    board[r][c] = 0;
}

void moveToFront(std::vector<Point>&points, const Point& move) {
    if (move.row < 0 || move.col < 0) return;

    for (size_t i = 0; i < points.size(); ++i) {
        if (points[i].row == move.row && points[i].col == move.col) {
            std::swap(points[0], points[i]);
            return;
        }
    }
}

std::vector<Point> gen(const int board[BOARD_SIZE][BOARD_SIZE], int depth, int aiPlayer, int humanPlayer) {
    bool hasPiece = false;
    std::vector<Point> fives, openfoursai, foursai, openfourshum, fourshum, twothreesai, twothreeshum;
    std::vector<Point> threesai, threeshum, twosai, twoshum, neighbors, nextNeighbors;

    for (int r = 0; r < BOARD_SIZE; ++r)
        for (int c = 0; c < BOARD_SIZE; ++c)
            if (board[r][c] != 0) hasPiece = true;
    if (!hasPiece) return {{7, 7}};

    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (board[r][c] == 0) {
                if (hasNeighbor(board, r, c, 1)) {
                    int scoreAI = scorePoint(board, r, c, aiPlayer);
                    int scoreHum = scorePoint(board, r, c, humanPlayer);

                    if (scoreAI >= SCORE_FIVE) return {{r, c}};
                    if (scoreHum >= SCORE_FIVE) { fives.push_back({r, c, scoreHum}); continue; }

                    if (scoreAI >= SCORE_FOUR) { openfoursai.push_back({r, c, scoreAI}); continue;}
                    if (scoreAI >= SCORE_FOUR / 2) { foursai.push_back({r, c, scoreAI}); continue; }
                    if (scoreHum >= SCORE_FOUR) { openfourshum.push_back({r, c, scoreHum}); continue; }
                    if (scoreHum >= SCORE_FOUR / 2) { fourshum.push_back({r, c, scoreHum}); continue; }

                    if (scoreAI >= 2 * SCORE_THREE) { twothreesai.push_back({r, c, scoreAI}); continue; }
                    if (scoreHum >= 2 * SCORE_THREE) { twothreeshum.push_back({r, c, scoreHum}); continue; }

                    if (scoreAI >= SCORE_THREE) threesai.push_back({r, c, scoreAI});
                    if (scoreHum >= SCORE_THREE) threeshum.push_back({r, c, scoreHum});
                    if (scoreAI >= SCORE_THREE || scoreHum >= SCORE_THREE) continue;

                    if (scoreAI >= SCORE_TWO) twosai.push_back({r, c, scoreAI});
                    if (scoreHum >= SCORE_TWO) twoshum.push_back({r, c, scoreHum});
                    if (scoreAI >= SCORE_TWO || scoreHum >= SCORE_TWO) continue;

                    neighbors.push_back({r, c});
                } else if (depth >= 2 && hasNeighbor(board, r, c, 2)) {
                    nextNeighbors.push_back({r, c});
                }
            }
        }
    }

    auto sortDesc = [](const Point& a, const Point& b) { return a.score > b.score; };
    std::sort(fourshum.begin(), fourshum.end(), sortDesc);
    std::sort(twothreeshum.begin(), twothreeshum.end(), sortDesc);
    std::sort(threeshum.begin(), threeshum.end(), sortDesc);

    if (!fives.empty()) return {fives[0]};

    std::vector<Point> result;
    result.insert(result.end(), openfourshum.begin(), openfourshum.end());
    result.insert(result.end(), openfoursai.begin(), openfoursai.end());
    result.insert(result.end(), foursai.begin(), foursai.end());
    result.insert(result.end(), fourshum.begin(), fourshum.end());
    result.insert(result.end(), twothreesai.begin(), twothreesai.end());
    result.insert(result.end(), threesai.begin(), threesai.end());
    result.insert(result.end(), twothreeshum.begin(), twothreeshum.end());
    result.insert(result.end(), threeshum.begin(), threeshum.end());
    result.insert(result.end(), twosai.begin(), twosai.end());
    result.insert(result.end(), twoshum.begin(), twoshum.end());
    result.insert(result.end(), neighbors.begin(), neighbors.end());
    result.insert(result.end(), nextNeighbors.begin(), nextNeighbors.end());

    if (openfourshum.empty() && twothreeshum.empty() && fourshum.empty()) {
        if (depth <= 2) {
            if (result.size() > 8) result.resize(8);
        }
        else {
            if (result.size() > 15) result.resize(15);
        }
    }

    return result;
}

int minSearch(int board[BOARD_SIZE][BOARD_SIZE], uint64_t hash, int depth, int alpha, int beta, int aiPlayer, int humanPlayer) {
    Point ttMove = {-1, -1, 0};
    auto it = transpositionTable.find(hash);
    if (it != transpositionTable.end()) {
        if (it->second.depth >= depth) {
            if (it->second.flag == EXACT) return it->second.score;
            if (it->second.flag == LOWER_BOUND && it->second.score >= beta) return it->second.score;
            if (it->second.flag == UPPER_BOUND && it->second.score <= alpha) return it->second.score;
        }
        ttMove = it->second.bestMove;
    }

    int val = evaluate(board, aiPlayer);
    if (depth <= 0) return val;

    std::vector<Point> points = gen(board, depth, aiPlayer, humanPlayer);
    int best = MAX_SCORE;
    Point bestMove = {-1, -1, 0};
    bool isCut = false;

    for (const auto& p : points) {
        MakeMove(board, p.row, p.col, humanPlayer);

        if (isWin(board, p.row, p.col, humanPlayer)) {
            UndoMove(board, p.row, p.col);
            return -WIN_SCORE;
        }

        uint64_t nextHash = Zobrist::go(hash, p.row, p.col, humanPlayer);
        int v = maxSearch(board, nextHash, depth - 1, alpha, beta, aiPlayer, humanPlayer);
        UndoMove(board, p.row, p.col);
        if (v < best) {
            best = v;
            bestMove = p;
        }
        beta = std::min(beta, best);
        if (beta <= alpha) {
            isCut = true;
            break;
        }
    }

    if (!isCut) {
        transpositionTable[hash] = {depth, best, EXACT, bestMove};
    } else {
        transpositionTable[hash] = {depth, best, UPPER_BOUND, bestMove};
    }
    return best;
}

int maxSearch(int board[BOARD_SIZE][BOARD_SIZE], uint64_t hash, int depth, int alpha, int beta, int aiPlayer, int humanPlayer) {
    Point ttMove = {-1, -1, 0};

    auto it = transpositionTable.find(hash);
    if (it != transpositionTable.end()) {
        if (it->second.depth >= depth) {
            if (it->second.flag == EXACT) return it->second.score;
            if (it->second.flag == LOWER_BOUND && it->second.score >= beta) return it->second.score;
            if (it->second.flag == UPPER_BOUND && it->second.score <= alpha) return it->second.score;
        }
        ttMove = it->second.bestMove;
    }

    if (depth <= 0) return evaluate(board, aiPlayer);

    std::vector<Point> points = gen(board, depth, aiPlayer, humanPlayer);
    int best = MIN_SCORE;
    Point bestMove = {-1, -1, 0};
    bool isCut = false;

    for (const auto& p : points) {
        MakeMove(board, p.row, p.col, aiPlayer);

        if (isWin(board, p.row, p.col, aiPlayer)) {
            UndoMove(board, p.row, p.col);
            return WIN_SCORE;
        }

        uint64_t nextHash = Zobrist::go(hash, p.row, p.col, aiPlayer);
        int v = minSearch(board, nextHash, depth - 1, alpha, beta, aiPlayer, humanPlayer);

        UndoMove(board, p.row, p.col);

        if (v > best) {
            best = v;
            bestMove = p;
        }

        alpha = std::max(alpha, best);
        if (beta <= alpha) {
            isCut = true;
            break;
        }
    }

    if (!isCut) {
        transpositionTable[hash] = {depth, best, EXACT, bestMove};
    } else {
        transpositionTable[hash] = {depth, best, LOWER_BOUND, bestMove};
    }
    return best;
}

Point GetBestMove(int board[BOARD_SIZE][BOARD_SIZE], int aiPlayer, int humanPlayer, int depth) {
    uint64_t currentHash = Zobrist::hashBoard(board);

    Point ttMove = {-1, -1, 0};
    auto it = transpositionTable.find(currentHash);
    if (it != transpositionTable.end()) {
        ttMove = it->second.bestMove;
    }

    std::vector<Point> points = gen(board, depth, aiPlayer, humanPlayer);
    if (points.empty()) return {-1, -1};
    if (points.size() == 1) return points[0];

    moveToFront(points, ttMove);

    int bestVal = MIN_SCORE;
    std::vector<Point> bestPoints;

    for (const auto& p : points) {
        MakeMove(board, p.row, p.col, aiPlayer);
        int v;
        if (isWin(board, p.row, p.col, aiPlayer)) {
            v = WIN_SCORE;
        } else {
            uint64_t nextHash = Zobrist::go(currentHash, p.row, p.col, aiPlayer);
            v = minSearch(board, nextHash, depth - 1, MIN_SCORE, MAX_SCORE, aiPlayer, humanPlayer);
        }

        UndoMove(board, p.row, p.col);

        if (v > bestVal) {
            bestVal = v;
            bestPoints.clear();
            bestPoints.push_back(p);
        } else if (v == bestVal) {
            bestPoints.push_back(p);
        }
    }

    int index = rand() % bestPoints.size();
    Point result = bestPoints[index];
    result.score = bestVal;

    transpositionTable[currentHash] = {depth, bestVal, EXACT, result};

    return result;
}

Point GetDeepeningMove(int board[BOARD_SIZE][BOARD_SIZE], int aiPlayer, int humanPlayer, int maxDepth) {
    transpositionTable.clear();
    Point bestMove = {-1, -1, MIN_SCORE};

    for (int depth = 2; depth <= maxDepth; depth += 2) {
        Point currentMove = GetBestMove(board, aiPlayer, humanPlayer, depth);
        bestMove = currentMove;

        if (bestMove.score >= SCORE_FOUR) {
            break;
        }
    }
    return bestMove;
}