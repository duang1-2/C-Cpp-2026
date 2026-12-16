#pragma once
#include "game.h"

struct Point {
    int row, col = -1;
    int score = 0;
};

void AIMove(GameContext& ctx);