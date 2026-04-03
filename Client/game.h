#pragma once

class gameCalculator {
public:
	int x;
	int y;
	int velocity;
	void calculatePosition(float A);
	int getY();
};

extern gameCalculator GameCalculator;  // Global instance declaration

int game();