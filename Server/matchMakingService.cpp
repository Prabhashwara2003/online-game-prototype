#include "playerInfo.h"
#include "matchMakingService.h"
#include "serverStates.h"
#include <mutex>

int matchId = 0;
std::map<int, match> matches;
std::queue<int> waitingPlayers;

void CreateMatch(std::map<int, playerInfo>& players) {
    std::lock_guard<std::mutex> lock(playersMutex);

    for (auto& pair : players) {
        if (pair.second.isConnected && pair.second.matchId == 0) {
            waitingPlayers.push(pair.second.id);
        }
    }

    if (waitingPlayers.size() >= 2) {
        match newMatch;

        newMatch.player1Id = waitingPlayers.front();
        waitingPlayers.pop();

        newMatch.player2Id = waitingPlayers.front();
        waitingPlayers.pop();

        players[newMatch.player1Id].matchId = matchId;
        players[newMatch.player2Id].matchId = matchId;

        matches[matchId] = newMatch;
        matchId++;
    }
}