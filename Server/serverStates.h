#pragma once
#include "playerInfo.h"
#include <WinSock2.h>
#include <map>
#include <mutex>

extern std::map<int, playerInfo> players;
extern std::mutex playersMutex;
extern SOCKET serverSocket;
