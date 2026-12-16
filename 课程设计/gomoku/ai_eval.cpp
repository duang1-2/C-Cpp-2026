#include "ai_eval.h"
#include <algorithm>

bool isWin(const int board[BOARD_SIZE][BOARD_SIZE], int row, int col, int player) {
    int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    for (int i = 0; i < 4; ++i) {
        int count = 1;
        for (int step = 1; step <= 4; ++step) {
            int nr = row + dirs[i][0] * step, nc = col + dirs[i][1] * step;
            if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE || board[nr][nc] != player) break;
            count++;
        }
        for (int step = 1; step <= 4; ++step) {
            int nr = row - dirs[i][0] * step, nc = col - dirs[i][1] * step;
            if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE || board[nr][nc] != player) break;
            count++;
        }
        if (count >= 5) return true;
    }
    return false;
}

bool hasNeighbor(const int board[BOARD_SIZE][BOARD_SIZE], int r, int c, int dist) {
    for (int i = -dist; i <= dist; ++i) {
        for (int j = -dist; j <= dist; ++j) {
            if (i == 0 && j == 0) continue;
            int nr = r + i, nc = c + j;
            if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE && board[nr][nc] != 0) {
                return true;
            }
        }
    }
    return false;
}

int evaluateLine(int count, int block) {
    if (count >= 5) return SCORE_FIVE;

    if (block == 2) return 0;

    if (block == 1) {
        if (count == 4) return SCORE_FOUR / 2;
        if (count == 3) return SCORE_THREE / 3;
        if (count == 2) return SCORE_TWO / 3;
    }

    if (block == 0) {
        if (count == 4) return SCORE_FOUR;
        if (count == 3) return SCORE_THREE;
        if (count == 2) return SCORE_TWO;
    }

    return 1;
}

int scorePoint(const int board[BOARD_SIZE][BOARD_SIZE], int r, int c, int player) {
    int totalScore = 0;

    int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int i = 0; i < 4; ++i) {
        int line[9];

        for (int step = -4; step <= 4; ++step) {
            int nr = r + dirs[i][0] * step;
            int nc = c + dirs[i][1] * step;

            if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE) line[step + 4] = 2;
            else if (board[nr][nc] == player) line[step + 4] = 1;
            else if (board[nr][nc] == 0) line[step + 4] = 0;
            else line[step + 4] = 2;
        }
        line[4] = 1;

        bool isFive = false;
        for (int k = 0; k <= 4; ++k) {
            if (line[k] == 1 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1) {
                isFive = true; break;
            }
        }
        if (isFive) return SCORE_FIVE;

        bool isFour = false;
        for (int k = 0; k <= 3; ++k) {
            if (line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1 && line[k + 5] == 0) {
                totalScore += SCORE_FOUR;
                isFour = true;
            }
        }
        if (isFour) continue;

        bool isBlockedFour = false;
        for (int k = 0; k <= 4; ++k) {
            if ((line[k] == 1 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 0) ||
                (line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1) ||
                (line[k] == 1 && line[k + 1] == 1 && line[k + 2] == 0 && line[k + 3] == 1 && line[k + 4] == 1) ||
                (line[k] == 1 && line[k + 1] == 0 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1) ||
                (line[k] == 1 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 0 && line[k + 4] == 1) ) {
                totalScore += SCORE_FOUR / 2;
                isBlockedFour = true;
            }
        }
        if (isBlockedFour) continue;

        bool isThree = false;
        for (int k = 0; k <= 3; ++k) {
            if ((line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 0 && line[k + 5] == 0)||
                (line[k] == 0 && line[k + 1] == 0 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1 && line[k + 5] == 0)||
                (line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 0 && line[k + 3] == 1 && line[k + 4] == 1 && line[k + 5] == 0)||
                (line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 0 && line[k + 4] == 1 && line[k + 5] == 0)) {
                totalScore += SCORE_THREE;
                isThree = true;
            }
        }
        if (isThree) continue;

        int count1 = 0;
        int leftBound = -1, rightBound = -1;

        for (int j = 0; j < 9; ++j) {
            if (line[j] == 1) {
                count1++;
                if (leftBound == -1) leftBound = j;
                rightBound = j;
            }
        }

        if (count1 >= 2) {
            bool hasLeftSpace = (leftBound > 0 && line[leftBound - 1] == 0);
            bool hasRightSpace = (rightBound < 8 && line[rightBound + 1] == 0);

            bool leftDelayedSpace = (leftBound > 1 && line[leftBound - 2] == 0);
            bool rightDelayedSpace = (rightBound < 7 && line[rightBound + 2] == 0);

            if (!hasLeftSpace && !hasRightSpace) {

            }else {
                if (count1 == 3) {
                    if ((hasLeftSpace && !hasRightSpace && !leftDelayedSpace) || (!hasLeftSpace && hasRightSpace && !rightDelayedSpace)) {
                        totalScore += SCORE_TWO / 3;
                    }else {
                        totalScore += SCORE_THREE / 3;
                    }
                }else if (count1 == 2) {
                    if ((hasLeftSpace && !hasRightSpace && !leftDelayedSpace) || (!hasLeftSpace && hasRightSpace && !rightDelayedSpace)) {
                        totalScore += SCORE_TWO / 3;
                    }else {
                        totalScore += SCORE_TWO;
                    }
                }
            }
        }
    }

    return totalScore;
}

int evaluate(const int board[BOARD_SIZE][BOARD_SIZE], int aiPlayer) {
    int aiScore = 0, humanScore = 0;
    int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (board[r][c] == 0) continue;

            int player = board[r][c];
            int score = 0;

            for (int i = 0; i < 4; ++i) {
                int pr = r - dirs[i][0], pc = c - dirs[i][1];
                if (pr >= 0 && pr < BOARD_SIZE && pc >= 0 && pc < BOARD_SIZE && board[pr][pc] == player) {
                    continue;
                }

                int line[6];
                for (int step = -1; step <= 4; ++step) {
                    int nr = r + dirs[i][0] * step, nc = c + dirs[i][1] * step;
                    if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE) line[step + 1] = 2;
                    else if (board[nr][nc] == player) line[step + 1] = 1;
                    else if (board[nr][nc] == 0) line[step + 1] = 0;
                    else line[step + 1] = 2;
                }

                bool isFive = false;
                for (int k = 0; k <= 1; ++k) {
                    if (line[k] == 1 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1) {
                        isFive = true; break;
                    }
                }
                if (isFive) {
                    if (player == aiPlayer) return WIN_SCORE;
                    return -WIN_SCORE;
                }

                bool isFour = false;
                for (int k = 0; k <= 0; ++k) {
                    if (line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1 && line[k + 5] == 0) {
                        score += SCORE_FOUR; isFour = true;
                    }
                }
                if (isFour) continue;

                bool isBlockedFour = false;
                for (int k = 0; k <= 1; ++k) {
                    if ((line[k] == 1 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 0) ||
                        (line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1) ||
                        (line[k] == 1 && line[k + 1] == 1 && line[k + 2] == 0 && line[k + 3] == 1 && line[k + 4] == 1) ||
                        (line[k] == 1 && line[k + 1] == 0 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1) ||
                        (line[k] == 1 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 0 && line[k + 4] == 1)) {
                        score += SCORE_FOUR / 2; isBlockedFour = true;
                    }
                }
                if (isBlockedFour) continue;

                bool isThree = false;
                for (int k = 0; k <= 0; ++k) {
                    if ((line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 0 && line[k + 5] == 0) ||
                        (line[k] == 0 && line[k + 1] == 0 && line[k + 2] == 1 && line[k + 3] == 1 && line[k + 4] == 1 && line[k + 5] == 0) ||
                        (line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 0 && line[k + 3] == 1 && line[k + 4] == 1 && line[k + 5] == 0) ||
                        (line[k] == 0 && line[k + 1] == 1 && line[k + 2] == 1 && line[k + 3] == 0 && line[k + 4] == 1 && line[k + 5] == 0)) {
                        score += SCORE_THREE; isThree = true;
                    }
                }
                if (isThree) continue;

                int count1 = 0;
                int leftBound = -1, rightBound = -1;

                for (int j = 0; j < 6; ++j) {
                    if (line[j] == 1) {
                        count1++;
                        if (leftBound == -1) leftBound = j;
                        rightBound = j;
                    }
                }

                if (count1 >= 2) {
                    bool hasLeftSpace = (leftBound > 0 && line[leftBound - 1] == 0);
                    bool hasRightSpace = (rightBound < 5 && line[rightBound + 1] == 0);

                    bool leftDelayedSpace = (leftBound > 1 && line[leftBound - 2] == 0);
                    bool rightDelayedSpace = (rightBound < 4 && line[rightBound + 2] == 0);

                    if (hasLeftSpace || hasRightSpace) {
                        if (count1 == 3) {
                            if ((hasLeftSpace && !hasRightSpace && !leftDelayedSpace) || (!hasLeftSpace && hasRightSpace && !rightDelayedSpace)) {
                                score += SCORE_TWO / 3;
                            }else {
                                score += SCORE_THREE / 3;
                            }
                        }else if (count1 == 2) {
                            if ((hasLeftSpace && !hasRightSpace && !leftDelayedSpace) || (!hasLeftSpace && hasRightSpace && !rightDelayedSpace)) {
                                score += SCORE_TWO / 3;
                            }else {
                                score += SCORE_TWO;
                            }
                        }
                    }
                }
            }

            if (player == aiPlayer) aiScore += score;
            else humanScore += score;
        }
    }
    return aiScore - humanScore * 6 / 5;
}