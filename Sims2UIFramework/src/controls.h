#pragma once

#include "luaapi.h"

#include <cstdint>

void RegisterControlFunctions(const Lua& lua);
int SliderValue(void* window, uint32_t control, int fallback);
int ScrollValue(void* window, uint32_t control, int fallback);
