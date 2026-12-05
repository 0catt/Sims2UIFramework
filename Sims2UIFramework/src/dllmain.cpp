#include <windows.h>

#include "controls.h"
#include "crashlog.h"
#include "game.h"
#include "hook.h"
#include "log.h"
#include "luaapi.h"
#include "uiwindows.h"

namespace
{
    constexpr DWORD kPollMilliseconds = 1;
    constexpr DWORD kCodeTimeoutMilliseconds = 5 * 60 * 1000;

    int s_setups = 0;

    void OnLuaSetup(void* lua)
    {
        ++s_setups;
        if (!Lua::CheckInterface(lua))
        {
            Log("Lua setup %d: unexpected Lua interface, functions not added", s_setups);
            return;
        }
        Lua api(lua);
        RegisterWindowFunctions(api);
        RegisterControlFunctions(api);
        Log("Lua setup %d: Sims2UI functions added", s_setups);
    }

    DWORD WINAPI InitThread(LPVOID parameter)
    {
        LogOpen(static_cast<HMODULE>(parameter));
        Log("Sims2UIFramework starting");

        if (!Game::IsSupportedVersion())
        {
            Log("Unsupported game version, Sims2UIFramework stays off (only The Sims 2 Legacy 1.18.0.187 is supported)");
            return 0;
        }

        DWORD waited = 0;
        while (!Game::CodeReady())
        {
            if (waited >= kCodeTimeoutMilliseconds)
            {
                Log("Game code never became ready, Sims2UIFramework stays off");
                return 0;
            }
            Sleep(kPollMilliseconds);
            waited += kPollMilliseconds;
        }
        Log("Game code ready after about %lu ms", waited);

        if (!Game::Init())
        {
            Log("Game code does not match, Sims2UIFramework stays off");
            return 0;
        }

        InstallCrashLog();
        WindowsInit();
        InstallLuaSetupHook(&OnLuaSetup);
        return 0;
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(module);
        HANDLE thread = CreateThread(nullptr, 0, InitThread, module, 0, nullptr);
        if (thread)
            CloseHandle(thread);
    }
    return TRUE;
}
