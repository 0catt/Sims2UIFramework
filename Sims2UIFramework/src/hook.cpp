/*
* Sims2UIFramework - hook.cpp
*
* Hooks the function where the game sets up its own lua functions so that I can add mine
*
*
* Copyright (c) 2026 0Catt
* Licensed under the MIT License. See LICENSE for details.
*/

#include "hook.h"
#include "game.h"
#include "gamedata.h"
#include "log.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace
{
	constexpr size_t kStolenBytes = 7; // for 3 instructions, the 5-byte jump can't cut one in half
	constexpr size_t kJumpSize = 5;
	constexpr uint8_t kJump = 0xE9;
	constexpr uint8_t kNop = 0x90;

	using RegisterFn = bool(__cdecl*)(void* lua);

	RegisterFn s_original = nullptr;
	LuaSetupCallback s_callback = nullptr;

	bool __cdecl RegisterSimulatorLuaHook(void* lua)
	{
		bool result = s_original(lua);
		if (s_callback)
			s_callback(lua);
		return result;
	}

	void WriteJump(uint8_t* from, const void* to)
	{
		from[0] = kJump;
		int32_t offset = static_cast<int32_t>(reinterpret_cast<uintptr_t>(to) - (reinterpret_cast<uintptr_t>(from) + kJumpSize));
		std::memcpy(from + 1, &offset, sizeof(offset));
	}
}

bool InstallLuaSetupHook(LuaSetupCallback callback)
{
	auto* target = reinterpret_cast<uint8_t*>(Game::Address(GameData::RegisterSimulatorLua)); // finds the game's lua function

	auto* trampoline = static_cast<uint8_t*>(VirtualAlloc(nullptr, kStolenBytes + kJumpSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE)); 
	if (!trampoline)
	{
		Log("Could not allocate the Lua hook");
		return false;
	}
	std::memcpy(trampoline, target, kStolenBytes);
	WriteJump(trampoline + kStolenBytes, target + kStolenBytes);
	FlushInstructionCache(GetCurrentProcess(), trampoline, kStolenBytes + kJumpSize);

	s_callback = callback;
	s_original = reinterpret_cast<RegisterFn>(trampoline);

	DWORD oldProtect = 0;
	if (!VirtualProtect(target, kStolenBytes, PAGE_EXECUTE_READWRITE, &oldProtect))
	{
		Log("Could not unprotect the Lua setup function");
		return false;
	}
	WriteJump(target, reinterpret_cast<const void*>(&RegisterSimulatorLuaHook));
	for (size_t i = kJumpSize; i < kStolenBytes; ++i)
		target[i] = kNop;
	VirtualProtect(target, kStolenBytes, oldProtect, &oldProtect);
	FlushInstructionCache(GetCurrentProcess(), target, kStolenBytes);

	return true;
}
