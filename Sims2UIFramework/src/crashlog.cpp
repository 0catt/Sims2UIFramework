/*
* Sims2UIFramework - crashlog.cpp
*
* Framework records in the log when a game crash/errors happened 
* Debug only
*
* Copyright (c) 2026 0Catt
* Licensed under the MIT License. See LICENSE for details.
*/

#include "crashlog.h"
#include "game.h"
#include "log.h"

#include <windows.h>

namespace
{
    constexpr LONG kMaxReports = 8;

    LONG s_reports = 0;

    LONG CALLBACK OnException(EXCEPTION_POINTERS* info)
    {
        const EXCEPTION_RECORD* record = info->ExceptionRecord;
        if (record->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
            return EXCEPTION_CONTINUE_SEARCH;
        if (InterlockedIncrement(&s_reports) > kMaxReports)
            return EXCEPTION_CONTINUE_SEARCH;

        auto address = reinterpret_cast<uintptr_t>(record->ExceptionAddress);
        uintptr_t base = Game::Base();
        const char* access = record->ExceptionInformation[0] == 0 ? "reading" : "writing";
        Log("Access violation at %p (game RVA %08X) %s %p", record->ExceptionAddress,
            address >= base ? static_cast<unsigned>(address - base) : 0u, access,
            reinterpret_cast<void*>(record->ExceptionInformation[1]));
        return EXCEPTION_CONTINUE_SEARCH;
    }
}

void InstallCrashLog()
{
    AddVectoredExceptionHandler(0, &OnException); // asks windows to call OnException before the game's own error handler
}
