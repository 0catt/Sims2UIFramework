#pragma once

#include "luaapi.h"

#include <cstdint>

void* FindGameWindow(uint32_t id, bool& shown);
void RegisterGameWindowFunctions(const Lua& lua);
