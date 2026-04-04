#pragma once
#include <map>
#include <queue>
#include "playerInfo.h"
#include "serverStates.h"

struct match {
    int player1Id  = 0;
    int player2Id  = 0;
    float ballX    = 400.0f;
    float ballY    = 300.0f;
    float ballVX   = 300.0f;
    float ballVY   = 200.0f;
    int score1     = 0;
    int score2     = 0;
    bool active    = false;
    bool simStarted = false;  // has ball-sim thread been launched?
};

extern int nextMatchId;
extern std::map<int, match> matches;
extern std::queue<int> waitingPlayers;

void CreateMatch(std::map<int, playerInfo>& players);