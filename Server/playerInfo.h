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

    // Constructor to initialize all members
    playerInfo() : id(0), name(""), isConnected(false), matchId(0) {
        memset(&address, 0, sizeof(address));
    }
};
