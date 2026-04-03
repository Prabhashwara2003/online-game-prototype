#define WIN32_LEAN_AND_MEAN
#define NOGDI
#pragma comment(lib, "ws2_32.lib")

#include <WinSock2.h>
#include <iostream>
#include <ws2tcpip.h>
#include <tchar.h>
#include <string>
#include <conio.h>
#include "game.h"
#include "draw.h"
#include <thread>

using namespace std;

// Global variables
SOCKET clientSocket;
int myPlayerId = -1;
sockaddr_in serverAddress;

// Packet types
enum packetType {
    HELLO = 0,
    WELCOME = 1,
    GAME_DATA = 2,
    DISCONNECT = 3,
    POSITION = 4,
	OPP_POSITION = 5
};

// Packet structure
struct packet {
    packetType type;
    int playerId;
    char message[100];
	int x;  
	int y;  
};

// Send packet to server
void sendPacket(packet& p) {
    sendto(clientSocket, (const char*)&p, sizeof(p), 0,
        (const sockaddr*)&serverAddress, sizeof(serverAddress));
}

void sendPosition(int x, int y) {
    packet p;
    p.type = POSITION;
    p.playerId = myPlayerId;
    p.x = 50;
    p.y = 50;
    sendPacket(p);
}

// Check for incoming packets (non-blocking)
void checkForPackets() {
    while (true)
    {
        packet p;
        sockaddr_in fromAddress;
        int fromAddressSize = sizeof(fromAddress);

        int bytesReceived = recvfrom(clientSocket, (char*)&p, sizeof(p), 0,
            (struct sockaddr*)&fromAddress, &fromAddressSize);

        if (bytesReceived > 0) {
            switch (p.type) {
            case WELCOME:
                myPlayerId = p.playerId;
                cout << "\n[SERVER] " << p.message << "\n";
                cout << "[INFO] You are Player " << myPlayerId << "\n";
                break;

            case GAME_DATA:
                cout << "\n[Player " << p.playerId << "] " << p.message << "\n> ";
                break;

            case POSITION:
                updatePosition(p.x, p.y);
                break;

            case OPP_POSITION:
                updateOpponnentPosition(p.x, p.y);
				break;
            }
        }
    }
}

int main() {
    WSADATA wsaData;
    WORD wVersionRequested = MAKEWORD(2, 2);

    cout << "=== MULTIPLAYER GAME CLIENT ===\n\n";

    // Initialize Winsock
    if (WSAStartup(wVersionRequested, &wsaData) != 0) {
        cout << "[ERROR] Winsock initialization failed\n";
        return 0;
    }
    cout << "[OK] Winsock initialized\n";

    // Create socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (clientSocket == INVALID_SOCKET) {
        cout << "[ERROR] Socket creation failed\n";
        WSACleanup();
        return 0;
    }
    cout << "[OK] Socket created\n";

    // Set non-blocking mode
    u_long mode = 1;
    ioctlsocket(clientSocket, FIONBIO, &mode);

    // Setup server address
    serverAddress.sin_family = AF_INET;
    InetPton(AF_INET, _T("127.0.0.1"), &serverAddress.sin_addr.s_addr);
    serverAddress.sin_port = htons(5051);

    // Connect to server
    cout << "[INFO] Connecting to server...\n";
    packet helloPacket;
    helloPacket.type = HELLO;
    helloPacket.playerId = 0;
    strcpy_s(helloPacket.message, "Hello Server!");
    sendPacket(helloPacket);

    cout << "[INFO] Waiting for response...\n\n";
    

    // Main loop
    cout << "Commands: Type message to send, 'quit' to exit\n\n";

    string input;
    bool running = true;

    thread networkThread(checkForPackets);
	thread gameThread(game);

    while (running) {

        // Check if user typed something
        if (_kbhit()) { 
            cout << "> ";
            getline(cin, input);

            if (input == "quit") {
                packet p;
                p.type = DISCONNECT;
                p.playerId = myPlayerId;
                strcpy_s(p.message, "Goodbye!");
                sendPacket(p);
                running = false;
            }
            else if (!input.empty() && myPlayerId != -1) {
                packet p;
                p.type = GAME_DATA;
                p.playerId = myPlayerId;
                strncpy_s(p.message, input.c_str(), 99);
                sendPacket(p);
            }
        }
        // positions
		sendPosition(50, GameCalculator.getY());
        
        Sleep(50);
    }
	networkThread.join();
	gameThread.join();

    // Cleanup
    closesocket(clientSocket);
    WSACleanup();
    cout << "[INFO] Disconnected\n";

    return 0;
}