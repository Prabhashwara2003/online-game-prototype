#include <WinSock2.h>
#include <iostream>
#include <ws2tcpip.h>
#include <tchar.h>
#include <map>
#include <thread>
#include <mutex>
#include <string>
#include "matchMakingService.h"
#include "playerInfo.h"

using namespace std;

// Global variables
map<int, playerInfo> players;
mutex playersMutex;  
SOCKET serverSocket;
bool serverRunning = true;
int nextPlayerId = 1;

// Packet types for communication
enum packetType {
    HELLO = 0,      
    WELCOME = 1,    
    GAME_DATA = 2,  
    DISCONNECT = 3,  
	POSITION = 4,
	OPP_POSITION = 5
};

// Base packet structure
struct packet {
    packetType type;
    int playerId;
    char message[100];
	int x;  
	int y;  
};

// Function to receive data in background (runs in separate thread)
void receiveData() {
    cout << "[Receive Thread] Started listening for packets...\n";

    while (serverRunning) {
        packet p;
        sockaddr_in clientAddress;
        int clientAddressSize = sizeof(clientAddress);

        // Receive packet from any client
        int bytesReceived = recvfrom(serverSocket, (char*)&p, sizeof(p), 0,
            (struct sockaddr*)&clientAddress, &clientAddressSize);

        if (bytesReceived > 0) {
            int clientPort = ntohs(clientAddress.sin_port);

            // Lock mutex to safely access players map
            playersMutex.lock();

            // Handle different packet types
            switch (p.type) {
            case HELLO: {
                cout << "\n[NEW CONNECTION] Client from port " << clientPort << "\n";

                // Check if player already exists
                bool playerExists = false;
                for (auto& pair : players) {
                    if (pair.second.address.sin_port == clientAddress.sin_port &&
                        pair.second.address.sin_addr.s_addr == clientAddress.sin_addr.s_addr) {
                        playerExists = true;
                        cout << "[INFO] Player already registered as ID: " << pair.first << "\n";
                        break;
                    }
                }

                if (!playerExists) {
                    // Create new player
                    playerInfo newPlayer;
                    newPlayer.id = nextPlayerId;
                    newPlayer.name = "Player" + to_string(nextPlayerId);
                    newPlayer.address = clientAddress;
                    newPlayer.isConnected = true;

                    players[nextPlayerId] = newPlayer;

                    cout << "[SUCCESS] Registered " << newPlayer.name
                        << " with ID: " << nextPlayerId << "\n";

                    // Send WELCOME packet back
                    packet welcomePacket;
                    welcomePacket.type = WELCOME;
                    welcomePacket.playerId = nextPlayerId;
                    sprintf_s(welcomePacket.message, sizeof(welcomePacket.message),
                        "Welcome %s!", newPlayer.name.c_str());

                    sendto(serverSocket, (const char*)&welcomePacket, sizeof(welcomePacket), 0,
                        (struct sockaddr*)&clientAddress, clientAddressSize);

                    cout << "[SENT] WELCOME packet to " << newPlayer.name << "\n";

                    nextPlayerId++;
                }
                break;
            }
                
            case GAME_DATA: {
                cout << "\n[GAME DATA] From Player " << p.playerId
                    << ": " << p.message << "\n";

                // Broadcast to all other players
                for (auto& pair : players) {
                    if (pair.first != p.playerId && pair.second.isConnected) {
                        sendto(serverSocket, (const char*)&p, sizeof(p), 0,
                            (struct sockaddr*)&pair.second.address,
                            sizeof(pair.second.address));
                    }
                }
                cout << "[BROADCAST] Sent game data to other players\n";
                break;
            }

            case DISCONNECT: {
                cout << "\n[DISCONNECT] Player " << p.playerId << " leaving\n";

                if (players.find(p.playerId) != players.end()) {
                    players[p.playerId].isConnected = false;
                    cout << "[INFO] Player " << p.playerId << " marked as disconnected\n";
                }
                break;
            }

            case POSITION : {
				//echo position update
                sendto(serverSocket, (const char*)&p, sizeof(p), 0,
					(struct sockaddr*)&clientAddress, clientAddressSize);

				//send position update to opponent if in a match
                if (players[p.playerId].matchId != 0) {
                    if(matches[players[p.playerId].matchId].player1Id == p.playerId)
						p.playerId = matches[players[p.playerId].matchId].player2Id;
                    else
						p.playerId = matches[players[p.playerId].matchId].player1Id;

					p.type = OPP_POSITION; 
					sendto(serverSocket, (const char*)&p, sizeof(p), 0,
						(struct sockaddr*)&players[p.playerId].address, sizeof(players[p.playerId].address));
                }
				break;
            }

            default:
                cout << "\n[WARNING] Unknown packet type received\n";
                break;
            }

            playersMutex.unlock();
        }
        else if (bytesReceived == SOCKET_ERROR) {
            int error = WSAGetLastError();
            if (error != WSAEWOULDBLOCK) {
                cout << "[ERROR] Receive error: " << error << "\n";
            }
        }
    }

    cout << "[Receive Thread] Stopped\n";
}

// Function to show connected players
void showPlayers() {
    playersMutex.lock();

    cout << "\n========== CONNECTED PLAYERS ==========\n";
    if (players.empty()) {
        cout << "No players connected\n";
    }
    else {
        for (auto& pair : players) {
            cout << "ID: " << pair.first
                << " | Name: " << pair.second.name
                << " | Status: " << (pair.second.isConnected ? "Connected" : "Disconnected")
                << "\n";
        }
    }
    cout << "======================================\n\n";

    playersMutex.unlock();
}

void CreateMatchLoop() {
    while (serverRunning) {
        CreateMatch(players);
    }
}

int main() {
    int port = 5051;
    WSADATA wsaData;
    WORD wVersionRequest = MAKEWORD(2, 2);

    cout << "========================================\n";
    cout << "    MULTIPLAYER GAME SERVER\n";
    cout << "========================================\n\n";

    // Initialize Winsock
    if (WSAStartup(wVersionRequest, &wsaData) != 0) {
        cout << "[ERROR] Winsock DLL not found\n";
        return 0;
    }
    cout << "[OK] Winsock initialized\n";

    // Create UDP socket
    serverSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (serverSocket == INVALID_SOCKET) {
        cout << "[ERROR] Failed to create socket\n";
        WSACleanup();
        return 0;
    }
    cout << "[OK] Socket created\n";

    // Set socket to non-blocking mode (optional, helps with clean shutdown)
    u_long mode = 1;
    ioctlsocket(serverSocket, FIONBIO, &mode);

    // Enable address reuse
    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    // Bind socket
    sockaddr_in service;
    service.sin_family = AF_INET;
    service.sin_addr.s_addr = INADDR_ANY;  // Listen on all interfaces
    service.sin_port = htons(port);

    if (bind(serverSocket, (SOCKADDR*)&service, sizeof(service)) == SOCKET_ERROR) {
        cout << "[ERROR] Bind failed (Error: " << WSAGetLastError() << ")\n";
        closesocket(serverSocket);
        WSACleanup();
        return 0;
    }
    cout << "[OK] Server bound to port " << port << "\n\n";

    // Start background thread for receiving data
    thread receiveThread(receiveData);
    cout << "[INFO] Background receiver started\n";
    cout << "[INFO] Server is ready for connections!\n\n";

	//Start background matchmaking thread
	thread matchmakingThread(CreateMatchLoop);

    // Main command loop
    cout << "Commands:\n";
    cout << "  'players' - Show connected players\n";
    cout << "  'quit'    - Stop server\n\n";

    string command;
    while (serverRunning) {
        cout << "> ";
        getline(cin, command);

        if (command == "players") {
            showPlayers();
        }
        else if (command == "quit") {
            cout << "\n[INFO] Shutting down server...\n";
            serverRunning = false;
        }
        else if (!command.empty()) {
            cout << "[WARNING] Unknown command: " << command << "\n";
        }
    }

    // Wait for receive thread to finish
    receiveThread.join();

	// Wait for matchmaking thread to finish
	matchmakingThread.join();

    // Cleanup
    closesocket(serverSocket);
    WSACleanup();

    cout << "[INFO] Server stopped\n";
    return 0;
}