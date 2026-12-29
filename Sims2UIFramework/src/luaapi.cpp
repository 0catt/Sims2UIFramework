/*
* Sims2UIFramework - luaapi.cpp
*
* Wraps the game's Lua interface object so that it can push, read and call Lua values.
*
*
* Copyright (c) 2026 0Catt
* Licensed under the MIT License. See LICENSE for details.
*/

#include "luaapi.h"
#include "game.h"
#include "gamedata.h"
#include "log.h"

#include <cstdlib>

namespace
{
	namespace Api = GameData::LuaInterface;

	//read the vtable pointer and checks it against the ones in gamedata.h. 2 per game version because there are 2 interface classes with the same methods.
	bool KnownVtable(void* lua)
	{
		uintptr_t vtable = *static_cast<uintptr_t*>(lua);
		for (const GameData::Rva& rva : Api::Vtables)
		{
			if (vtable == Game::Address(rva))
				return true;
		}
		return false;
	}
}

bool Lua::CheckInterface(void* lua)
{
	if (!lua)
		return false;
	if (!KnownVtable(lua))
	{
		Log("Lua interface has unknown vtable %p", *static_cast<void**>(lua));
		return false;
	}
	for (const GameData::Method& method : Api::Methods)
	{
		if (!Game::SlotIs(lua, method.slot, method.rva))
		{
			Log("Lua interface slot %d does not match", method.slot);
			return false;
		}
	}
	return true;
}

Lua Lua::FromState(void* state)
{
	return Lua(*reinterpret_cast<void**>(static_cast<uint8_t*>(state) - GameData::LuaInterface::InterfaceBeforeState));
}

bool Lua::Valid() const
{
	if (!m_lua)
		return false;
	if (KnownVtable(m_lua))
		return true;
	Log("Called from a Lua state with an unexpected interface (vtable %p)", *static_cast<void**>(m_lua));
	return false;
}

int Lua::Top() const
{
	return Game::CallVirtual<int>(m_lua, Api::GetTop.slot);
}

void Lua::SetTop(int index) const
{
	Game::CallVirtual<void>(m_lua, Api::SetTop.slot, index);
}

void Lua::PushValue(int index) const
{
	Game::CallVirtual<void>(m_lua, Api::PushValue.slot, index);
}

LuaType Lua::Type(int index) const
{
	return static_cast<LuaType>(Game::CallVirtual<int>(m_lua, Api::Type.slot, index));
}

bool Lua::ToBoolean(int index) const
{
	return Game::CallVirtual<bool>(m_lua, Api::ToBoolean.slot, index);
}

const char* Lua::ToString(int index) const
{
	return Game::CallVirtual<const char*>(m_lua, Api::ToString.slot, index);
}

bool Lua::ToUnsigned(int index, uint32_t& value) const
{
	LuaType type = Type(index);
	if (type != LuaType::Number && type != LuaType::String)
		return false;
	const char* text = ToString(index);
	if (!text)
		return false;
	char* end = nullptr;
	unsigned long parsed = std::strtoul(text, &end, 0);
	if (end == text)
		return false;
	value = static_cast<uint32_t>(parsed);
	return true;
}

int Lua::ToInteger(int index) const
{
	return Game::CallVirtual<int>(m_lua, Api::ToInteger.slot, index);
}

void Lua::PushNil() const
{
	Game::CallVirtual<void>(m_lua, Api::PushNil.slot);
}

void Lua::PushNumber(double value) const
{
	Game::CallVirtual<void>(m_lua, Api::PushNumber.slot, value);
}

void Lua::PushString(const char* text) const
{
	Game::CallVirtual<void>(m_lua, Api::PushString.slot, text);
}

void Lua::PushBoolean(bool value) const
{
	Game::CallVirtual<void>(m_lua, Api::PushBoolean.slot, value ? 1 : 0);
}

void Lua::Register(LuaFunction function, const char* name) const
{
	Game::CallVirtual<void>(m_lua, Api::Register.slot, function, name);
}

int Lua::Ref() const
{
	return Game::CallVirtual<int>(m_lua, Api::Ref.slot);
}

void Lua::PushRef(int ref) const
{
	Game::CallVirtual<void>(m_lua, Api::PushRef.slot, ref);
}

void Lua::Unref(int ref) const
{
	Game::CallVirtual<void>(m_lua, Api::Unref.slot, ref);
}

bool Lua::Call(int arguments, int results) const
{
	using PCall = int(__cdecl*)(void*, int, int, int);
	void* state = *reinterpret_cast<void**>(static_cast<uint8_t*>(m_lua) + GameData::LuaInterface::StateOffset);
	int status = reinterpret_cast<PCall>(Game::Address(GameData::LuaPCall))(state, arguments, results, 0);
	if (status == 0)
		return true;

	const char* message = ToString(-1);
	Log("Lua handler failed: %s", message ? message : "(no message)");
	SetTop(-2);
	return false;
}

int ReturnError(const Lua& lua, const char* message)
{
	Log("Lua call failed: %s", message);
	lua.PushNil();
	lua.PushString(message);
	return 2;
}
