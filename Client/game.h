#pragma once

// ── Game state ────────────────────────────────────────────────────────────────
enum ClientState { STATE_CONNECTING, STATE_WAITING, STATE_PLAYING };

struct PongGameState {
    ClientState state       = STATE_CONNECTING;
    int  myPlayerNumber     = -1;   // 1 = left paddle, 2 = right paddle
    float myPaddleY         = 260.0f;
    float oppPaddleY        = 260.0f;
    float ballX             = 400.0f;
    float ballY             = 300.0f;
    int  score1             = 0;
    int  score2             = 0;
};

extern PongGameState gameState;

// ── Pong constants ────────────────────────────────────────────────────────────
static const int   ARENA_W      = 800;
static const int   ARENA_H      = 600;
static const float PADDLE_SPEED = 400.0f;
static const int   PADDLE_W     = 12;
static const int   PADDLE_H     = 80;
static const int   BALL_RADIUS  = 8;
static const int   P1_PADDLE_X  = 30;
static const int   P2_PADDLE_X  = ARENA_W - 30 - PADDLE_W; // 758

int game();