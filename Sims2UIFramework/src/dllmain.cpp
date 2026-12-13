#include <windows.h>

#include "controls.h"
#include "crashlog.h"
#include "files.h"
#include "game.h"
#include "gamewindows.h"
#include "hook.h"
#include "images.h"
#include "log.h"
#include "luaapi.h"
#include "uiwindows.h"
#include "version.h"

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
        RegisterGameWindowFunctions(api);
        RegisterControlFunctions(api);
        RegisterFileFunctions(api);
        RegisterImageFunctions(api);
        if (s_setups == 1)
        {
            Log("Sims2UIFramework ready");
            if (GetModuleHandleW(L"TS2Hook.dll"))
                Log("TS2Hook.dll is present");
        }
    }

    DWORD WINAPI InitThread(LPVOID parameter)
    {
        LogOpen(static_cast<HMODULE>(parameter));
        Log("Sims2UIFramework %s starting", kFrameworkVersion);

        if (!Game::IsSupportedVersion())
        {
            Log("Unsupported game version (supported: Legacy Collection 1.18.0.187, Ultimate Collection 1.17.0.66)");
            return 0;
        }

        DWORD waited = 0;
        while (!Game::CodeReady())
        {
            if (waited >= kCodeTimeoutMilliseconds)
            {
                Log("Game code never became ready");
                return 0;
            }
            Sleep(kPollMilliseconds);
            waited += kPollMilliseconds;
        }

        if (!Game::Init())
        {
            Log("Game code does not match");
            return 0;
        }

#ifdef _DEBUG
        InstallCrashLog();
#endif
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
