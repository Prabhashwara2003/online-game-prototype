#include "playerInfo.h"
#include "matchMakingService.h"
#include "serverStates.h"
#include <mutex>
#include <iostream>

// Start at 1 — 0 is the "no match" sentinel in playerInfo::matchId
int nextMatchId = 1;
std::map<int, match> matches;
std::queue<int> waitingPlayers;

void CreateMatch(std::map<int, playerInfo>& players) {
    std::lock_guard<std::mutex> lock(playersMutex);

    if (waitingPlayers.size() < 2) return;

    int p1Id = waitingPlayers.front(); waitingPlayers.pop();
    int p2Id = waitingPlayers.front(); waitingPlayers.pop();

    // Re-queue if a player disconnected while waiting
    bool p1ok = players.count(p1Id) && players[p1Id].isConnected && players[p1Id].matchId == 0;
    bool p2ok = players.count(p2Id) && players[p2Id].isConnected && players[p2Id].matchId == 0;

    if (!p1ok && p2ok) { waitingPlayers.push(p2Id); return; }
    if (!p2ok && p1ok) { waitingPlayers.push(p1Id); return; }
    if (!p1ok && !p2ok) return;

    match newMatch;
    newMatch.player1Id = p1Id;
    newMatch.player2Id = p2Id;
    newMatch.active    = true;

    players[p1Id].matchId = nextMatchId;
    players[p2Id].matchId = nextMatchId;
    matches[nextMatchId]  = newMatch;

    std::cout << "[MATCH] Match " << nextMatchId
              << " created: Player " << p1Id << " vs Player " << p2Id << "\n";

    nextMatchId++;
}