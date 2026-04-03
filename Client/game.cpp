#include "game.h"
#include <iostream>
#include <string>
#include "raylib.h"
#include "draw.h"

using namespace std;

gameCalculator GameCalculator;

void gameCalculator::calculatePosition(float A) {
    velocity = velocity + A * GetFrameTime();  // v = u + at
    y = y + (int)(velocity * GetFrameTime());  // s = s0 + vt
}

int gameCalculator::getY() {
    return this->y;
}

int game(void)
{
    const int screenWidth = 800;
    const int screenHeight = 450;

    float A = 0; 
	float dt = 0;
	float acceleration;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(screenWidth, screenHeight, "raylib [core] example - basic window");

    SetTargetFPS(60);               
	
    // Main game loop
    while (!WindowShouldClose())    
    {
		dt = GetFrameTime();

        if (IsKeyPressed(KEY_ESCAPE)) {
            break;  
		}
        if (IsKeyPressed(KEY_F11)) {
            ToggleFullscreen();  
		}
        if (IsKeyPressed(KEY_W)) {
			GameCalculator.calculatePosition(1.0f);
        }
        // Update
        
        // TODO: Update your variables here

        BeginDrawing();
        drawBackground(dt , A);
        EndDrawing();
    }
    CloseWindow();

    return 0;
}
