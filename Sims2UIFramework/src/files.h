#pragma once

#include "luaapi.h"

#include <string>

void RegisterFileFunctions(const Lua& lua);
std::string LuaFilesIn(const std::string& folder);
