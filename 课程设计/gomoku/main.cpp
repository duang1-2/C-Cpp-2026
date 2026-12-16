#include "raylib.h"
#include "game.h"
#include "ui.h"
#include "ai.h"
#include "zobrist.h"
#include <thread>

int main() {
    Zobrist::init();
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(800, 800, "Raylib Gomoku - Modularized");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    GameContext ctx;

    Rectangle btnPVE = { 250, 350, 300, 60 };
    Rectangle btnPVP = { 250, 450, 300, 60 };
    Rectangle btnBack = { 650, 30, 120, 40 };

    Rectangle btnBlack = { 230, 300, 340, 60 };
    Rectangle btnWhite = { 230, 400, 340, 60 };
    Rectangle btnCancel = { 230, 500, 340, 60 };

    while (!WindowShouldClose()) {
        Vector2 mouse = GetMousePosition();

        if (ctx.currentState == MENU) {
            HandleMenuInput(ctx, mouse, btnPVE, btnPVP);
        }
        else if (ctx.currentState == PVE_CHOOSE_ROLE) {
            HandleRoleSelectInput(ctx, mouse, btnBlack, btnWhite, btnCancel);
        }
        else if (ctx.currentState == PVP || ctx.currentState == PVE) {
            HandleGameInput(ctx, mouse, btnBack);

            if (ctx.pendingRow != -1) {
                PlacePiece(ctx, ctx.pendingRow, ctx.pendingCol);
                ctx.pendingRow = -1;
                ctx.pendingCol = -1;
            }

            if (ctx.currentState == PVE && !ctx.gameOver && ctx.currentPlayer == ctx.aiRole && !ctx.isAIThinking) {
                ctx.isAIThinking = true;

                std::thread aiThread([&ctx]() {
                    GameContext localCtx;
                    localCtx.currentState = PVE;
                    localCtx.currentPlayer = ctx.aiRole;
                    localCtx.aiRole = ctx.aiRole;
                    localCtx.humanRole = ctx.humanRole;
                    for (int r = 0; r < BOARD_SIZE; ++r)
                        for (int c = 0; c < BOARD_SIZE; ++c)
                            localCtx.board[r][c] = ctx.board[r][c];

                    AIMove(localCtx);
                    if (!localCtx.history.empty()) {
                        ctx.pendingRow = localCtx.history.back().first;
                        ctx.pendingCol = localCtx.history.back().second;
                    }
                    ctx.isAIThinking = false;
                });
                aiThread.detach();
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        if (ctx.currentState == MENU) {
            DrawText("GOMOKU", 280, 150, 60, DARKGRAY);

            bool hoverPVE = CheckCollisionPointRec(mouse, btnPVE);
            DrawRectangleRounded(btnPVE, 0.3f, 10, hoverPVE ? LIGHTGRAY : GRAY);
            const char* textPVE = "Single Player";
            DrawText(textPVE, btnPVE.x + (btnPVE.width - MeasureText(textPVE, 20)) / 2, btnPVE.y + 20, 20, hoverPVE ? BLACK : WHITE);

            bool hoverPVP = CheckCollisionPointRec(mouse, btnPVP);
            DrawRectangleRounded(btnPVP, 0.3f, 10, hoverPVP ? LIGHTGRAY : GRAY);
            const char* textPVP = "Two Players";
            DrawText(textPVP, btnPVP.x + (btnPVP.width - MeasureText(textPVP, 20)) / 2, btnPVP.y + 20, 20, hoverPVP ? BLACK : WHITE);
        }
        else if (ctx.currentState == PVE_CHOOSE_ROLE) {
            DrawRoleSelect(mouse, btnBlack, btnWhite, btnCancel);
        }
        else if (ctx.currentState == PVP || ctx.currentState == PVE) {
            DrawBoard();
            DrawPieces(ctx);
            DrawPreview(ctx, mouse);
            DrawBackButton(mouse, btnBack);
            DrawGameStatus(ctx);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}