#define WIN32_LEAN_AND_MEAN
#pragma comment(lib, "ws2_32.lib")

#include <WinSock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <map>
#include <thread>
#include <mutex>
#include <string>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include "matchMakingService.h"
#include "playerInfo.h"
#include "serverStates.h"

using namespace std;

// ── Globals defined here; declared extern in serverStates.h ──────────────────
map<int, playerInfo> players;
mutex                playersMutex;
SOCKET               serverSocket;
bool                 serverRunning = true;
int                  nextPlayerId  = 1;

// ── Pong constants ────────────────────────────────────────────────────────────
static const float ARENA_W  = 800.0f;
static const float ARENA_H  = 600.0f;
static const float BALL_R   = 8.0f;
static const float PADDLE_H = 80.0f;
static const float PADDLE_W = 12.0f;
static const float P1_PAD_X = 30.0f;
static const float P2_PAD_X = ARENA_W - 30.0f - PADDLE_W; // 758

// ── Packet protocol ───────────────────────────────────────────────────────────
enum packetType {
    HELLO        = 0,
    WELCOME      = 1,
    GAME_DATA    = 2,
    DISCONNECT   = 3,
    POSITION     = 4,
    OPP_POSITION = 5,
    BALL_UPDATE  = 6,
    SCORE_UPDATE = 7,
    GAME_START   = 8
};

struct packet {
    packetType type;
    int        playerId;
    char       message[100];
    float      x;
    float      y;
    float      vx;
    float      vy;
};

// ── Helper: send packet to a connected player ─────────────────────────────────
static void sendToPlayer(int pid, const packet& p) {
    map<int, playerInfo>::iterator it = players.find(pid);
    if (it != players.end() && it->second.isConnected) {
        sendto(serverSocket, (const char*)&p, sizeof(p), 0,
               (struct sockaddr*)&it->second.address,
               sizeof(it->second.address));
    }
}

// ── Ball simulation (one thread per active match) ─────────────────────────────
void BallSimulationLoop(int mId) {
    using namespace chrono;

    float ballX, ballY, ballVX, ballVY;
    int   p1Id = 0, p2Id = 0;
    int   score1 = 0, score2 = 0;

    {
        lock_guard<mutex> lk(playersMutex);
        if (!matches.count(mId)) return;
        match& m = matches[mId];
        ballX = m.ballX; ballY = m.ballY;
        ballVX = m.ballVX; ballVY = m.ballVY;
        p1Id = m.player1Id; p2Id = m.player2Id;
    }

    auto lastTime = high_resolution_clock::now();

    while (serverRunning) {
        auto  now = high_resolution_clock::now();
        float dt  = duration<float>(now - lastTime).count();
        lastTime  = now;

        // Read paddle positions
        float p1Y = 260.0f, p2Y = 260.0f;
        bool  active = false;
        {
            lock_guard<mutex> lk(playersMutex);
            if (!matches.count(mId)) break;
            active = matches[mId].active;
            p1Y = players[p1Id].paddleY;
            p2Y = players[p2Id].paddleY;
        }
        if (!active) break;

        // ── Physics ──────────────────────────────────────────────────────────
        ballX += ballVX * dt;
        ballY += ballVY * dt;

        if (ballY - BALL_R <= 0.0f)   { ballY = BALL_R;           ballVY =  fabsf(ballVY); }
        if (ballY + BALL_R >= ARENA_H) { ballY = ARENA_H - BALL_R; ballVY = -fabsf(ballVY); }

        // Left paddle (player 1)
        if (ballVX < 0.0f &&
            ballX - BALL_R <= P1_PAD_X + PADDLE_W &&
            ballX - BALL_R >= P1_PAD_X - 8.0f &&
            ballY >= p1Y && ballY <= p1Y + PADDLE_H)
        {
            ballX  = P1_PAD_X + PADDLE_W + BALL_R;
            ballVX = fabsf(ballVX) * 1.05f;
            float rel = (ballY - p1Y) / PADDLE_H - 0.5f;
            ballVY = rel * 500.0f;
        }

        // Right paddle (player 2)
        if (ballVX > 0.0f &&
            ballX + BALL_R >= P2_PAD_X &&
            ballX + BALL_R <= P2_PAD_X + PADDLE_W + 8.0f &&
            ballY >= p2Y && ballY <= p2Y + PADDLE_H)
        {
            ballX  = P2_PAD_X - BALL_R;
            ballVX = -fabsf(ballVX) * 1.05f;
            float rel = (ballY - p2Y) / PADDLE_H - 0.5f;
            ballVY = rel * 500.0f;
        }

        // Cap speed
        float spd = sqrtf(ballVX * ballVX + ballVY * ballVY);
        if (spd > 800.0f) { ballVX = ballVX / spd * 800.0f; ballVY = ballVY / spd * 800.0f; }

        // ── Scoring ──────────────────────────────────────────────────────────
        bool scored = false;
        bool p2scored = false;
        if (ballX - BALL_R <= 0.0f) {
            score2++; scored = true; p2scored = true;
            cout << "[SCORE] P2 scores: " << score1 << ":" << score2 << "\n";
        }
        if (ballX + BALL_R >= ARENA_W) {
            score1++; scored = true;
            cout << "[SCORE] P1 scores: " << score1 << ":" << score2 << "\n";
        }
        if (scored) {
            ballX  = ARENA_W / 2.0f;
            ballY  = ARENA_H / 2.0f;
            ballVX = p2scored ? 300.0f : -300.0f;
            ballVY = (rand() % 2 ? 1.0f : -1.0f) * 200.0f;
        }

        // ── Write back & broadcast ────────────────────────────────────────────
        {
            lock_guard<mutex> lk(playersMutex);
            if (!matches.count(mId)) break;
            match& m = matches[mId];
            m.ballX = ballX; m.ballY = ballY;
            m.ballVX = ballVX; m.ballVY = ballVY;
            m.score1 = score1; m.score2 = score2;

            packet bp;
            memset(&bp, 0, sizeof(bp));
            bp.type = BALL_UPDATE;
            bp.x = ballX; bp.y = ballY;
            sendToPlayer(p1Id, bp);
            sendToPlayer(p2Id, bp);

            if (scored) {
                packet sp;
                memset(&sp, 0, sizeof(sp));
                sp.type = SCORE_UPDATE;
                sprintf_s(sp.message, sizeof(sp.message), "%d:%d", score1, score2);
                sendToPlayer(p1Id, sp);
                sendToPlayer(p2Id, sp);
            }
        }

        this_thread::sleep_for(chrono::milliseconds(16));
    }

    cout << "[BALL SIM] Match " << mId << " ended.\n";
}

// ── Receive thread ────────────────────────────────────────────────────────────
void receiveData() {
    cout << "[Net] Listening for packets...\n";
    while (serverRunning) {
        packet      p;
        sockaddr_in from;
        int         fromLen = sizeof(from);

        int bytes = recvfrom(serverSocket, (char*)&p, sizeof(p), 0,
                             (struct sockaddr*)&from, &fromLen);
        if (bytes <= 0) {
            if (bytes == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK)
                cout << "[ERROR] recvfrom: " << WSAGetLastError() << "\n";
            continue;
        }

        lock_guard<mutex> lk(playersMutex);

        switch (p.type) {

        case HELLO: {
            // Check if already registered (no C++17 structured bindings)
            bool exists = false;
            for (map<int,playerInfo>::iterator it = players.begin(); it != players.end(); ++it) {
                if (it->second.address.sin_port       == from.sin_port &&
                    it->second.address.sin_addr.s_addr == from.sin_addr.s_addr) {
                    exists = true;
                    break;
                }
            }
            if (!exists) {
                playerInfo np;
                np.id          = nextPlayerId;
                np.name        = "Player" + to_string(nextPlayerId);
                np.address     = from;
                np.isConnected = true;
                np.matchId     = 0;
                np.paddleY     = (ARENA_H - PADDLE_H) / 2.0f;

                players[nextPlayerId] = np;
                waitingPlayers.push(nextPlayerId);

                cout << "[NEW] " << np.name << " connected (port "
                     << ntohs(from.sin_port) << ")\n";

                packet wlc;
                memset(&wlc, 0, sizeof(wlc));
                wlc.type     = WELCOME;
                wlc.playerId = nextPlayerId;
                sprintf_s(wlc.message, sizeof(wlc.message), "Welcome, %s!", np.name.c_str());
                sendto(serverSocket, (const char*)&wlc, sizeof(wlc), 0,
                       (struct sockaddr*)&from, fromLen);

                nextPlayerId++;
            }
            break;
        }

        case POSITION: {
            if (!players.count(p.playerId)) break;
            players[p.playerId].paddleY = p.y;

            int mId = players[p.playerId].matchId;
            if (mId && matches.count(mId)) {
                match& m  = matches[mId];
                int oppId = (m.player1Id == p.playerId) ? m.player2Id : m.player1Id;
                packet op;
                memset(&op, 0, sizeof(op));
                op.type     = OPP_POSITION;
                op.playerId = p.playerId;
                op.y        = p.y;
                sendToPlayer(oppId, op);
            }
            break;
        }

        case DISCONNECT: {
            cout << "[DISC] Player " << p.playerId << " disconnected\n";
            if (players.count(p.playerId)) {
                players[p.playerId].isConnected = false;
                int mId = players[p.playerId].matchId;
                if (mId && matches.count(mId))
                    matches[mId].active = false;
            }
            break;
        }

        default: break;
        }
    }
}

// ── Matchmaking + game-start loop ─────────────────────────────────────────────
void CreateMatchLoop() {
    while (serverRunning) {
        CreateMatch(players);

        {
            lock_guard<mutex> lk(playersMutex);
            for (map<int,match>::iterator it = matches.begin(); it != matches.end(); ++it) {
                int  mId = it->first;
                match& m = it->second;
                if (!m.active || m.simStarted) continue;

                packet gs;
                memset(&gs, 0, sizeof(gs));
                gs.type = GAME_START;
                strcpy_s(gs.message, "Game Start!");

                gs.playerId = 1;
                sendToPlayer(m.player1Id, gs);
                gs.playerId = 2;
                sendToPlayer(m.player2Id, gs);

                cout << "[START] Match " << mId
                     << ": P" << m.player1Id << " vs P" << m.player2Id << "\n";

                m.simStarted = true;
                thread simThread(BallSimulationLoop, mId);
                simThread.detach();
            }
        }

        this_thread::sleep_for(chrono::milliseconds(100));
    }
}

// ── Main ──────────────────────────────────────────────────────────────────────
int main() {
    cout << "========================================\n"
         << "       ONLINE PONG SERVER\n"
         << "========================================\n\n";

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "[ERROR] WSAStartup failed\n"; return 1;
    }

    serverSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (serverSocket == INVALID_SOCKET) {
        cout << "[ERROR] socket() failed\n"; WSACleanup(); return 1;
    }

    u_long nb = 1;
    ioctlsocket(serverSocket, FIONBIO, &nb);

    int reuse = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse));

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons(5051);

    if (bind(serverSocket, (SOCKADDR*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "[ERROR] bind() failed: " << WSAGetLastError() << "\n";
        closesocket(serverSocket); WSACleanup(); return 1;
    }

    cout << "[OK] Listening on port 5051\n"
         << "Commands: 'players' | 'quit'\n\n";

    thread recvThread(receiveData);
    recvThread.detach();

    thread matchThread(CreateMatchLoop);
    matchThread.detach();

    string cmd;
    while (serverRunning) {
        cout << "> ";
        getline(cin, cmd);
        if (cmd == "quit") {
            serverRunning = false;
        }
        else if (cmd == "players") {
            lock_guard<mutex> lk(playersMutex);
            cout << "\n-- Players --\n";
            for (map<int,playerInfo>::iterator it = players.begin(); it != players.end(); ++it) {
                cout << "  P" << it->first << " " << it->second.name
                     << " match=" << it->second.matchId
                     << (it->second.isConnected ? " [online]" : " [offline]") << "\n";
            }
            cout << "-- Matches --\n";
            for (map<int,match>::iterator it = matches.begin(); it != matches.end(); ++it) {
                cout << "  M" << it->first
                     << " P" << it->second.player1Id << " vs P" << it->second.player2Id
                     << " score=" << it->second.score1 << ":" << it->second.score2
                     << (it->second.active ? " [active]" : " [ended]") << "\n";
            }
            cout << "\n";
        }
        else if (!cmd.empty()) {
            cout << "[?] Unknown command\n";
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    cout << "[INFO] Server stopped\n";
    return 0;
}