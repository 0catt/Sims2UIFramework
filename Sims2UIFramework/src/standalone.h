#pragma once

#include "luaapi.h"

bool StandaloneEnabled();
void StandaloneSetup(const Lua& lua, int setup);
