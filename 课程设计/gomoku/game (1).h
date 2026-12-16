#pragma once
#include <vector>
#include <utility>
#include <atomic>

const int BOARD_SIZE = 15;
const int CELL_SIZE = 40;
const int OFFSET_X = 100;
const int OFFSET_Y = 100;
const int BOARD_PIXELS = CELL_SIZE * (BOARD_SIZE - 1);

enum GameState {
    MENU,
    PVE_CHOOSE_ROLE,
    PVP,
    PVE
};

struct GameContext {
    int board[BOARD_SIZE][BOARD_SIZE] = {0};
    int currentPlayer = 1;
    bool gameOver = false;
    int winner = 0;
    GameState currentState = MENU;

    int humanRole = 1;
    int aiRole = 2;

    std::vector<std::pair<int, int>> history;

    int displayMode = 0;

    std::atomic<bool> isAIThinking{false};
    std::atomic<int> pendingRow{-1};
    std::atomic<int> pendingCol{-1};
};

bool CheckWin(const int board[BOARD_SIZE][BOARD_SIZE], int row, int col, int player);
void ResetGame(GameContext& ctx, GameState nextState);
void PlacePiece(GameContext& ctx, int row, int col);
void UndoPiece(GameContext& ctx);