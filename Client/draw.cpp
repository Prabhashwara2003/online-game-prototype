#include "raylib.h"
#include "game.h"
#include <cstdio>

// ── Colour palette ────────────────────────────────────────────────────────────
static const Color COL_BG      = { 10,  10,  20,  255 };
static const Color COL_NET     = { 60,  60,  80,  255 };
static const Color COL_PADDLE  = { 230, 230, 255, 255 };
static const Color COL_BALL    = { 255, 220, 80,  255 };
static const Color COL_SCORE   = { 200, 200, 255, 255 };
static const Color COL_WAITING = { 150, 150, 200, 255 };

// ── Helpers ───────────────────────────────────────────────────────────────────
static void drawNet() {
    int x = ARENA_W / 2 - 2;
    for (int y = 10; y < ARENA_H - 10; y += 28)
        DrawRectangle(x, y, 4, 18, COL_NET);
}

static void drawCentredText(const char* txt, int y, int size, Color col) {
    int w = MeasureText(txt, size);
    DrawText(txt, ARENA_W / 2 - w / 2, y, size, col);
}

// ── Public draw function ──────────────────────────────────────────────────────
void drawGame() {
    ClearBackground(COL_BG);

    // ── Waiting / connecting screens ─────────────────────────────────────────
    if (gameState.state == STATE_CONNECTING || gameState.state == STATE_WAITING) {
        drawCentredText("PONG",                 120, 100, COL_SCORE);
        drawCentredText("ONLINE",               222, 28,  COL_WAITING);
        if (gameState.state == STATE_CONNECTING)
            drawCentredText("Connecting to server...", 320, 22, COL_WAITING);
        else
            drawCentredText("Waiting for opponent...", 320, 22, WHITE);

        // Animated dots
        int dots = (int)(GetTime() * 2.0) % 4;
        char dotStr[5] = "    ";
        for (int i = 0; i < dots; i++) dotStr[i] = '.';
        drawCentredText(dotStr, 355, 22, COL_WAITING);
        return;
    }

    // ── Playing screen ───────────────────────────────────────────────────────
    drawNet();

    // Scores
    char s1[8], s2[8];
    sprintf_s(s1, "%d", gameState.score1);
    sprintf_s(s2, "%d", gameState.score2);
    DrawText(s1, ARENA_W / 4,     20, 64, COL_SCORE);
    DrawText(s2, 3 * ARENA_W / 4, 20, 64, COL_SCORE);

    // "YOU" label
    const char* lbl = (gameState.myPlayerNumber == 1) ? "YOU" : "";
    if (gameState.myPlayerNumber == 1) DrawText("YOU", P1_PADDLE_X + 18, ARENA_H - 30, 14, COL_WAITING);
    if (gameState.myPlayerNumber == 2) DrawText("YOU", P2_PADDLE_X - 32, ARENA_H - 30, 14, COL_WAITING);

    // Determine which side each paddle belongs to
    float p1Y = (gameState.myPlayerNumber == 1) ? gameState.myPaddleY  : gameState.oppPaddleY;
    float p2Y = (gameState.myPlayerNumber == 2) ? gameState.myPaddleY  : gameState.oppPaddleY;

    // Paddle glow (slightly wider/taller semi-transparent rect)
    DrawRectangle(P1_PADDLE_X - 3, (int)p1Y - 3, PADDLE_W + 6, PADDLE_H + 6, { 130, 130, 255, 60 });
    DrawRectangle(P2_PADDLE_X - 3, (int)p2Y - 3, PADDLE_W + 6, PADDLE_H + 6, { 130, 130, 255, 60 });

    // Paddles
    DrawRectangle(P1_PADDLE_X, (int)p1Y, PADDLE_W, PADDLE_H, COL_PADDLE);
    DrawRectangle(P2_PADDLE_X, (int)p2Y, PADDLE_W, PADDLE_H, COL_PADDLE);

    // Ball glow + ball
    DrawCircle((int)gameState.ballX, (int)gameState.ballY, BALL_RADIUS + 6, { 255, 220, 80, 50 });
    DrawCircle((int)gameState.ballX, (int)gameState.ballY, BALL_RADIUS, COL_BALL);

    // Controls hint
    DrawText("W / S  to move", 10, ARENA_H - 24, 14, COL_NET);
}
