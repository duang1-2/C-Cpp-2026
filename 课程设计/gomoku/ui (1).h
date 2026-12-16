#pragma once
#include "raylib.h"
#include "game.h"

void DrawBoard();
void DrawPieces(const GameContext& ctx);
void DrawPreview(const GameContext& ctx, Vector2 mouse);
void DrawBackButton(Vector2 mouse, Rectangle btnBack);
void DrawGameStatus(const GameContext& ctx);

void HandleMenuInput(GameContext& ctx, Vector2 mouse, Rectangle btnPVE, Rectangle btnPVP);
bool HandleGameInput(GameContext& ctx, Vector2 mouse, Rectangle btnBack);

void DrawRoleSelect(Vector2 mouse, Rectangle btnBlack, Rectangle btnWhite, Rectangle btnCancel);
void HandleRoleSelectInput(GameContext& ctx, Vector2 mouse, Rectangle bntBlack, Rectangle btnWhite, Rectangle btnCancel);