#pragma once

#include "luaapi.h"

#include <cstdint>

void WindowsInit();
void RegisterWindowFunctions(const Lua& lua);

void* WindowArgument(const Lua& lua, int windowIndex, int controlIndex, uint32_t& controlId);
int ReturnError(const Lua& lua, const char* message);
