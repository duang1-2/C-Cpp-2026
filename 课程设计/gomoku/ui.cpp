#include "ui.h"
#include <cmath>

void DrawBoard() {
    int margin = CELL_SIZE / 2;
    DrawRectangle(OFFSET_X - margin, OFFSET_Y - margin, BOARD_PIXELS + CELL_SIZE, BOARD_PIXELS + CELL_SIZE, BEIGE);

    for (int i = 0; i < BOARD_SIZE; ++i) {
        int pos = i * CELL_SIZE;
        DrawLine(OFFSET_X, OFFSET_Y + pos, OFFSET_X + BOARD_PIXELS, OFFSET_Y + pos, DARKGRAY);
        DrawLine(OFFSET_X + pos, OFFSET_Y, OFFSET_X + pos, OFFSET_Y + BOARD_PIXELS, DARKGRAY);
    }

    int starPoints[5][2] = {{3,3}, {11,3}, {7,7}, {3,11}, {11,11}};
    for (auto& point : starPoints) {
        DrawCircle(OFFSET_X + point[1] * CELL_SIZE, OFFSET_Y + point[0] * CELL_SIZE, 4.0f, DARKGRAY);
    }
}

void DrawPieces(const GameContext& ctx) {
    float radius = CELL_SIZE * 0.4f;
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (ctx.board[row][col] == 0) continue;
            float centerX = OFFSET_X + col * CELL_SIZE;
            float centerY = OFFSET_Y + row * CELL_SIZE;
            if (ctx.board[row][col] == 1) {
                DrawCircle(centerX, centerY, radius, BLACK);
                DrawCircle(centerX - radius * 0.3f, centerY - radius * 0.3f, radius * 0.2f, LIGHTGRAY);
            } else if (ctx.board[row][col] == 2) {
                DrawCircle(centerX, centerY, radius, WHITE);
                DrawCircleLines(centerX, centerY, radius, DARKGRAY);
            }
        }
    }

    if (ctx.displayMode == 1 && !ctx.history.empty()) {
        auto last = ctx.history.back();
        float centerX = OFFSET_X + last.second * CELL_SIZE;
        float centerY = OFFSET_Y + last.first * CELL_SIZE;
        DrawCircleLines(centerX, centerY, radius + 4.0f, RED);
    }

    if (ctx.displayMode == 2) {
        for (size_t i = 0; i < ctx.history.size(); ++i) {
            auto pos = ctx.history[i];
            float centerX = OFFSET_X + pos.second * CELL_SIZE;
            float centerY = OFFSET_Y + pos.first * CELL_SIZE;

            const char*text = TextFormat("%d", (int)(i + 1));
            int fontSize = (i + 1 >= 10) ? 18 : 20;
            int textWidth = MeasureText(text, fontSize);

            Color textColor = (ctx.board[pos.first][pos.second] == 1) ? WHITE : BLACK;

            DrawText(text, centerX - textWidth / 2.0f, centerY - fontSize / 2.0f, fontSize, textColor);
        }
    }
}

void DrawPreview(const GameContext& ctx, Vector2 mouse) {
    if (ctx.gameOver) return;
    if (ctx.currentState == PVE && ctx.currentPlayer != ctx.humanRole) return;
    int col = std::round((mouse.x - OFFSET_X) / CELL_SIZE);
    int row = std::round((mouse.y - OFFSET_Y) / CELL_SIZE);
    if (row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE && ctx.board[row][col] == 0) {
        Vector2 pos = { (float)(OFFSET_X + col * CELL_SIZE), (float)(OFFSET_Y + row * CELL_SIZE) };
        Color color = (ctx.currentPlayer == 1) ? Fade(BLACK, 0.3f) : Fade(WHITE, 0.5f);
        DrawCircleV(pos, CELL_SIZE * 0.4f, color);
    }
}

void DrawBackButton(Vector2 mouse, Rectangle btnBack) {
    bool hover = CheckCollisionPointRec(mouse, btnBack);
    DrawRectangleRounded(btnBack, 0.3f, 10, hover ? LIGHTGRAY : GRAY);
    const char* text = "Menu (ESC)";
    int textWidth = MeasureText(text, 18);
    DrawText(text, btnBack.x + (btnBack.width - textWidth) / 2, btnBack.y + 10, 18, hover ? BLACK : WHITE);
}

void DrawGameStatus(const GameContext& ctx) {
    if (ctx.gameOver) {
        const char* resultText = (ctx.winner == 1) ? "Black Wins!" : "White Wins!";
        DrawText(resultText, 300, 30, 40, RED);
        DrawText("Press R to Restart", 280, 80, 20, DARKGRAY);
    } else {
        const char* turnText = (ctx.currentPlayer == 1) ? "Black's Turn" : "White's Turn";
        DrawText(turnText, 320, 30, 30, DARKGRAY);
    }

    if (ctx.isAIThinking) {
        DrawText("AI is Thinking...", 20, 30, 20, RED);
    }

    DrawText("Press U to Undo", 20, 760, 20, GRAY);

    const char* modeName = "Normal";
    if (ctx.displayMode == 1) modeName = "Highlight Last";
    if (ctx.displayMode == 2) modeName = "Show Numbers";

    const char* modeText = TextFormat("Mode: %s (Press M)", modeName);
    int textWidth = MeasureText(modeText, 20);
    DrawText(modeText, (800 - textWidth) / 2.0f, 760, 20, DARKGRAY);
}

void HandleMenuInput(GameContext& ctx, Vector2 mouse, Rectangle btnPVE, Rectangle btnPVP) {
    if (CheckCollisionPointRec(mouse, btnPVE) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ctx.currentState = PVE_CHOOSE_ROLE;
    }
    if (CheckCollisionPointRec(mouse, btnPVP) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ResetGame(ctx, PVP);
    }
}

bool HandleGameInput(GameContext& ctx, Vector2 mouse, Rectangle btnBack) {
    if (IsKeyPressed(KEY_ESCAPE) || (CheckCollisionPointRec(mouse, btnBack) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
        ctx.currentState = MENU;
        return true;
    }

    if (IsKeyPressed(KEY_M)) {
        ctx.displayMode = (ctx.displayMode + 1) % 3;
    }
    if (ctx.gameOver && IsKeyPressed(KEY_R)) {
        ResetGame(ctx, ctx.currentState);
        return true;
    }
    if (IsKeyPressed(KEY_U)) {
        UndoPiece(ctx);
    }
    if (!ctx.gameOver && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (ctx.currentState == PVE && ctx.currentPlayer != ctx.humanRole) {
            return false;
        }
        int col = std::round((mouse.x - OFFSET_X) / CELL_SIZE);
        int row = std::round((mouse.y - OFFSET_Y) / CELL_SIZE);
        PlacePiece(ctx, row, col);
    }
    return false;
}

void DrawRoleSelect(Vector2 mouse, Rectangle btnBlack, Rectangle btnWhite, Rectangle btnCancel) {
    DrawText("Choose Your Role", 240, 150, 40, DARKGRAY);

    bool hoverBlack = CheckCollisionPointRec(mouse, btnBlack);
    DrawRectangleRounded(btnBlack, 0.3f, 10, hoverBlack ? LIGHTGRAY : GRAY);
    const char* textBlack = "Play as Black (First)";
    int textWidthBlack = MeasureText(textBlack, 20);
    DrawText(textBlack, btnBlack.x + (btnBlack.width - textWidthBlack) / 2, btnBlack.y + 18, 20, hoverBlack ? BLACK : WHITE);

    bool hoverWhite = CheckCollisionPointRec(mouse, btnWhite);
    DrawRectangleRounded(btnWhite, 0.3f, 10, hoverWhite ? LIGHTGRAY : GRAY);
    const char* textWhite = "Play as White (Second)";
    int textWidthWhite = MeasureText(textWhite, 20);
    DrawText(textWhite, btnWhite.x + (btnWhite.width - textWidthWhite) / 2, btnWhite.y + 18, 20, hoverWhite ? BLACK : WHITE);

    bool hoverCancel = CheckCollisionPointRec(mouse, btnCancel);
    DrawRectangleRounded(btnCancel, 0.3f, 10, hoverCancel ? LIGHTGRAY : GRAY);
    const char* textCancel = "Back to Menu";
    int textWidthCancel = MeasureText(textCancel, 20);
    DrawText(textCancel, btnCancel.x + (btnCancel.width - textWidthCancel) / 2, btnCancel.y + 18, 20, hoverCancel ? BLACK : WHITE);
}

void HandleRoleSelectInput(GameContext& ctx, Vector2 mouse, Rectangle btnBlack, Rectangle btnWhite, Rectangle btnCancel) {
    if (CheckCollisionPointRec(mouse, btnBlack) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ResetGame(ctx, PVE);
        ctx.humanRole = 1;
        ctx.aiRole = 2;
        ctx.currentPlayer = 1;
    }
    else if (CheckCollisionPointRec(mouse, btnWhite) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ResetGame(ctx, PVE);
        ctx.humanRole = 2;
        ctx.aiRole = 1;
        ctx.currentPlayer = 1;
    }
    else if (CheckCollisionPointRec(mouse, btnCancel) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ctx.currentState = MENU;
    }
}