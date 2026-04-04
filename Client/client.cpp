#define WIN32_LEAN_AND_MEAN
#define NOGDI
#pragma comment(lib, "ws2_32.lib")

#include <WinSock2.h>
#include <ws2tcpip.h>
#include <tchar.h>
#include <iostream>
#include <string>
#include <thread>
#include <cstdio>
#include "game.h"
#include "draw.h"

using namespace std;

// ── Network globals ───────────────────────────────────────────────────────────
SOCKET      clientSocket;
int         myPlayerId = -1;
sockaddr_in serverAddress;

// ── Packet protocol (must match server) ──────────────────────────────────────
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

// ── Send helpers ──────────────────────────────────────────────────────────────
static void sendPacket(const packet& p) {
    sendto(clientSocket, (const char*)&p, sizeof(p), 0,
           (const sockaddr*)&serverAddress, sizeof(serverAddress));
}

// ── Network receive thread ────────────────────────────────────────────────────
void networkThread() {
    while (true) {
        packet      p;
        sockaddr_in from;
        int         fromLen = sizeof(from);

        int bytes = recvfrom(clientSocket, (char*)&p, sizeof(p), 0,
                             (struct sockaddr*)&from, &fromLen);
        if (bytes <= 0) continue;

        switch (p.type) {

        case WELCOME:
            myPlayerId = p.playerId;
            gameState.state = STATE_WAITING;
            cout << "[SERVER] " << p.message << "  (You are Player " << myPlayerId << ")\n";
            break;

        case GAME_START:
            gameState.myPlayerNumber = p.playerId; // 1 or 2 (our side)
            gameState.state          = STATE_PLAYING;
            cout << "[INFO] Game started! You are Player " << p.playerId << "\n";
            break;

        case OPP_POSITION:
            gameState.oppPaddleY = p.y;
            break;

        case BALL_UPDATE:
            gameState.ballX = p.x;
            gameState.ballY = p.y;
            break;

        case SCORE_UPDATE: {
            int s1 = 0, s2 = 0;
            sscanf_s(p.message, "%d:%d", &s1, &s2);
            gameState.score1 = s1;
            gameState.score2 = s2;
            break;
        }

        default: break;
        }
    }
}

// ── Position send loop (~60 Hz) ───────────────────────────────────────────────
void sendLoop() {
    while (true) {
        if (myPlayerId != -1 && gameState.state == STATE_PLAYING) {
            packet p = {};
            p.type     = POSITION;
            p.playerId = myPlayerId;
            p.y        = gameState.myPaddleY;
            sendPacket(p);
        }
        Sleep(16);
    }
}

// ── Main ──────────────────────────────────────────────────────────────────────
int main() {
    cout << "=== PONG CLIENT ===\n\n";

    // Winsock init
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "[ERROR] WSAStartup failed\n"; return 1;
    }

    // Create UDP socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (clientSocket == INVALID_SOCKET) {
        cout << "[ERROR] socket() failed\n"; WSACleanup(); return 1;
    }

    // Non-blocking so recvfrom doesn't stall the network thread on empty queue
    u_long nb = 1;
    ioctlsocket(clientSocket, FIONBIO, &nb);

    // Server address
    serverAddress.sin_family = AF_INET;
    InetPton(AF_INET, _T("127.0.0.1"), &serverAddress.sin_addr.s_addr);
    serverAddress.sin_port = htons(5051);

    // Send HELLO
    packet hello = {};
    hello.type = HELLO;
    strcpy_s(hello.message, "Hello!");
    sendPacket(hello);
    cout << "[INFO] HELLO sent — waiting for server...\n";

    // Start background threads
    thread(networkThread).detach();
    thread(sendLoop).detach();

    // Run game (raylib blocks here until window closed)
    game();

    // Graceful disconnect
    if (myPlayerId != -1) {
        packet bye = {};
        bye.type     = DISCONNECT;
        bye.playerId = myPlayerId;
        strcpy_s(bye.message, "Goodbye!");
        sendPacket(bye);
    }

    closesocket(clientSocket);
    WSACleanup();
    cout << "[INFO] Disconnected\n";
    return 0;
}