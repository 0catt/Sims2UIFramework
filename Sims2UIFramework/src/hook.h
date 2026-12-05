#pragma once

using LuaSetupCallback = void (*)(void* lua);

bool InstallLuaSetupHook(LuaSetupCallback callback);
