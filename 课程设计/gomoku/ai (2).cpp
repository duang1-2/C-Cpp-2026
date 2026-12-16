#include "ai.h"
#include "ui.h"
#include "ai_search.h"
#include "ai_kill.h"
#include "zobrist.h"
#include <algorithm>

const int searchDepth = 6;
const int killSearchDepth = 7;

void AIMove(GameContext& ctx) {
    Point best = {-1,-1};

    uint64_t currentHash = Zobrist::hashBoard(ctx.board);
    int tempBoard[BOARD_SIZE][BOARD_SIZE];
    std::copy(&ctx.board[0][0], &ctx.board[0][0] + BOARD_SIZE * BOARD_SIZE, &tempBoard[0][0]);
    bool hasKill = GetKillMove(tempBoard, currentHash, ctx.aiRole, ctx.humanRole, killSearchDepth, best);

    if (hasKill) {
        PlacePiece(ctx, best.row, best.col);
        return;
    }

    best = GetDeepeningMove(ctx.board, ctx.aiRole, ctx.humanRole, searchDepth);
    if (best.row != -1) {
        PlacePiece(ctx, best.row, best.col);
    } else {
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c)
                if (ctx.board[r][c] == 0) {
                    PlacePiece(ctx, r, c);
                    return;
                }
    }
}