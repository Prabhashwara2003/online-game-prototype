#pragma once
#include "playerInfo.h"
#include <map>
#include <mutex>

extern std::map<int, playerInfo> players;
extern std::mutex playersMutex;

