#include "game.h"
#include "draw.h"
#include "raylib.h"

// Global game state — written by network thread, read by game/draw threads
PongGameState gameState;

int game() {
    SetTraceLogLevel(LOG_NONE);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(ARENA_W, ARENA_H, "PONG — Online Multiplayer");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // ── Input (only when playing) ──────────────────────────────────────
        if (gameState.state == STATE_PLAYING) {

            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
                gameState.myPaddleY -= PADDLE_SPEED * dt;

            if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
                gameState.myPaddleY += PADDLE_SPEED * dt;

            // Clamp to arena bounds (leave a small margin)
            const float topBound    = 10.0f;
            const float bottomBound = (float)(ARENA_H - 10 - PADDLE_H);
            if (gameState.myPaddleY < topBound)    gameState.myPaddleY = topBound;
            if (gameState.myPaddleY > bottomBound) gameState.myPaddleY = bottomBound;
        }

        // ── Toggle fullscreen ──────────────────────────────────────────────
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
        if (IsKeyPressed(KEY_ESCAPE)) break;

        // ── Render ────────────────────────────────────────────────────────
        BeginDrawing();
        drawGame();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}