#pragma once
#include <map>
#include <queue>
#include "playerInfo.h"
#include "serverStates.h"

struct match {
	int player1Id;
	int player2Id;
};

extern int matchId;
extern std::map<int, match> matches;
extern std::queue<int> waitingPlayers;

void CreateMatch(std::map<int, playerInfo>& players);