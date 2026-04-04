#pragma once
#include <WinSock2.h>
#include <string>

using namespace std;

struct playerInfo {
    int id;
    string name;
    sockaddr_in address;
    bool isConnected;
    int matchId;
    float paddleY;   // latest received paddle Y from client

    playerInfo() : id(0), name(""), isConnected(false), matchId(0), paddleY(260.0f) {
        memset(&address, 0, sizeof(address));
    }
};
