#include "raylib.h"
int ball_x;
int ball_y;
int op_ball_x;
int op_ball_y;

void updatePosition(int x, int y) {
	ball_x = x;
	ball_y = y;
    
}
void updateOpponnentPosition(int x, int y) {
    op_ball_x = x;
    op_ball_y = y;
    DrawCircle(op_ball_x, op_ball_y, 10, RED);
}
void drawBackground(float dt, float A) {
    
    float player_ddt = 0;

    // compute sizes at runtime (after window is initialized)
    int arena_height = GetScreenHeight() - 40;
    int arena_width  = GetScreenWidth() - 40;

    ClearBackground(DARKPURPLE);

    // Arena
    DrawRectangle(20, 20, arena_width, arena_height, BLUE);
    DrawCircle(ball_x, ball_y, 10, RED);
}
