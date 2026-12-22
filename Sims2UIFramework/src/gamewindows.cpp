/*
* Sims2UIFramework - hook.cpp
*
* Hooks the function where the game sets up its own lua functions so that I can add mine
*
*
* Copyright (c) 2026 0Catt
* Licensed under the MIT License. See LICENSE for details.
*/

#include "gamewindows.h"
#include "game.h"
#include "log.h"
#include <windows.h>
#include <unordered_map>

namespace
{
    int __cdecl LuaScreenSize(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        int32_t area[4] = {};
        if (!Game::GetWindowArea(Game::RootWindow(), area))
            return ReturnError(lua, "the game has no root window");
        lua.PushNumber(area[2] - area[0]);
        lua.PushNumber(area[3] - area[1]);
        return 2;
    }

    struct ShownSearch
    {
        uint32_t id;
        void* found;
        int depth;
    };

    void SearchShown(void* window, void* context)
    {
        ShownSearch* search = static_cast<ShownSearch*>(context);
        if (search->found || !Game::IsWindowShown(window))
            return;
        if (Game::WindowId(window) == search->id)
        {
            search->found = window;
            return;
        }
        if (search->depth >= 12)
            return;
        search->depth++;
        Game::ForEachChild(window, &SearchShown, search);
        search->depth--;
    }


    struct RememberedWindow
    {
        void* window;
        DWORD searched;
    };

    constexpr DWORD kSearchAgainMs = 500;
    std::unordered_map<uint32_t, RememberedWindow> s_gameWindows;

    void ForgetGameWindows()
    {
        for (auto& entry : s_gameWindows)
            Game::Release(entry.second.window);
        s_gameWindows.clear();
    }

    void* RememberedGameWindow(uint32_t id, bool& shown)
    {
        const DWORD now = GetTickCount();
        auto found = s_gameWindows.find(id);
        if (found != s_gameWindows.end())
        {
            RememberedWindow& entry = found->second;
            if (entry.window && !Game::IsWindowAttached(entry.window))
            {
                Game::Release(entry.window);
                entry.window = nullptr;
                entry.searched = 0;
            }
            const bool recent = entry.searched && now - entry.searched < kSearchAgainMs;
            if (entry.window)
            {
                shown = Game::IsWindowShown(entry.window);
                if (shown || recent)
                    return entry.window;
            }
            else if (recent)
            {
                shown = false;
                return nullptr;
            }
        }
        void* window = FindGameWindow(id, shown);
        RememberedWindow& entry = s_gameWindows[id];
        if (entry.window != window)
        {
            Game::AddRef(window);
            Game::Release(entry.window);
            entry.window = window;
        }
        entry.searched = now;
        return window;
    }

    int __cdecl LuaForgetGameWindows(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        ForgetGameWindows();
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaGameWindowArea(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        uint32_t id = 0;
        if (!lua.ToUnsigned(1, id))
            return ReturnError(lua, "not a window id");
        bool shown = false;
        void* window = RememberedGameWindow(id, shown);
        int32_t area[4] = {};
        if (!window || !Game::GetScreenArea(window, area))
        {
            lua.PushNil();
            return 1;
        }
        for (int32_t value : area)
            lua.PushNumber(value);
        lua.PushBoolean(shown);
        return 5;
    }

    struct DumpContext
    {
        int depth;
        int count;
    };

    void DumpWindow(void* window, void* context)
    {
        DumpContext* dump = static_cast<DumpContext*>(context);
        if (dump->count >= 2000 || !Game::IsWindowShown(window))
            return;
        dump->count++;
        int32_t area[4] = {};
        Game::GetScreenArea(window, area);
        Log("%*s%08X (%d,%d,%d,%d) %dx%d", dump->depth * 2, "", Game::WindowId(window), area[0], area[1], area[2],
            area[3], area[2] - area[0], area[3] - area[1]);
        if (dump->depth >= 8)
            return;
        dump->depth++;
        Game::ForEachChild(window, &DumpWindow, dump);
        dump->depth--;
    }

    int __cdecl LuaDumpWindows(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        DumpContext dump{ 0, 0 };
        const char* label = lua.Type(1) == LuaType::String ? lua.ToString(1) : "";
        Log("Game windows (shown only) %s:", label ? label : "");
        Game::ForEachChild(Game::RootWindow(), &DumpWindow, &dump);
        lua.PushNumber(dump.count);
        return 1;
    }
}

void* FindGameWindow(uint32_t id, bool& shown)
{
    void* window = Game::FindWindowById(id);
    shown = window && Game::IsWindowShown(window);
    if (!window || shown)
        return window;
    ShownSearch search{ id, nullptr, 0 };
    Game::ForEachChild(Game::RootWindow(), &SearchShown, &search);
    if (!search.found)
        return window;
    shown = true;
    return search.found;
}

namespace
{
    int __cdecl LuaSetPaused(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        using GetMainFn = void*(__cdecl*)();
        void* toolbar = reinterpret_cast<GetMainFn>(Game::Address(GameData::Toolbar::GetMain))();
        if (!toolbar)
            return ReturnError(lua, "the game has no toolbar");
        bool paused = lua.ToBoolean(1);
        Game::CallVirtual<void>(toolbar, GameData::Toolbar::SetPaused, static_cast<uint8_t>(paused ? 1 : 0),
                                static_cast<uint8_t>(0));
        lua.PushBoolean(true);
        return 1;
    }

    // Lua doesn't know if the simulaton exists so GetSimulatorGlobal crashes if it doesn't, like loading a lot or closing the game. Couldn't be wrapped in a pcall so this is the solution for it
    int __cdecl LuaSimulatorReady(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        using GetGlobalsFn = void* (__cdecl*)();
        void* globals = reinterpret_cast<GetGlobalsFn>(Game::Address(GameData::Globals::Get))();
        void* simulator = globals ? Game::CallVirtual<void*>(globals, GameData::Globals::SimulatorSlot) : nullptr;
        lua.PushBoolean(simulator != nullptr);
        return 1;
    }
}

void RegisterGameWindowFunctions(const Lua& lua)
{
    lua.Register(&LuaSetPaused, "S2UI_SetPaused");
    lua.Register(&LuaScreenSize, "S2UI_ScreenSize");
    lua.Register(&LuaGameWindowArea, "S2UI_GameWindowArea");
    lua.Register(&LuaForgetGameWindows, "S2UI_ForgetGameWindows");
    lua.Register(&LuaDumpWindows, "S2UI_DumpWindows");
    lua.Register(&LuaSimulatorReady, "S2UI_SimulatorReady");
}
