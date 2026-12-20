#include "ticker.h"
#include "log.h"
#include <windows.h>

namespace
{
	Lua s_lua{ nullptr };
	int s_handler = 0;
	UINT_PTR s_timer = 0;
	bool s_busy = false;

	void CALLBACK TickerProc(HWND, UINT, UINT_PTR, DWORD)
	{
		if (s_busy || !s_timer)
			return;
		s_busy = true;
		s_lua.PushRef(s_handler);
		s_lua.Call(0, 0);
		s_busy = false;
	}

	int __cdecl LuaStartTicker(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		if (lua.Type(1) != LuaType::Function)
			return ReturnError(lua, "S2UI_StartTicker needs a function and a delay in milliseconds");
		const int delay = lua.ToInteger(2) > 0 ? lua.ToInteger(2) : 150;
		lua.PushValue(1);
		const int handler = lua.Ref();
		if (!s_timer)
		{
			s_timer = SetTimer(nullptr, 0, static_cast<UINT>(delay), &TickerProc);
			if (!s_timer)
			{
				lua.Unref(handler);
				return ReturnError(lua, "SetTimer failed");
			}
			Log("Ticker started, every %d ms", delay);
		}
		s_lua = lua;
		s_handler = handler;
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaStopTicker(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid() || !s_timer)
			return 0;
		KillTimer(nullptr, s_timer);
		s_lua.Unref(s_handler);
		s_timer = 0;
		s_handler = 0;
		Log("Ticker stopped");
		return 0;
	}
}

void RegisterTickerFunctions(const Lua& lua)
{
	lua.Register(&LuaStartTicker, "S2UI_StartTicker");
	lua.Register(&LuaStopTicker, "S2UI_StopTicker");
}
