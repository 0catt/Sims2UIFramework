
/*
* Sims2UIFramework - log.cpp
*
* Handles the logging, creates it under the same folder as the asi
*
*
* Copyright (c) 2026 0Catt
* Licensed under the MIT License. See LICENSE for details.
*/

#include "log.h"
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <share.h>
#include <string>

static std::mutex s_logMutex; // Thread safe ensures only one thread writes the log at a time. Locked around s_logFile
static FILE* s_logFile = nullptr;

void LogOpen(HMODULE module)
{
	wchar_t path[MAX_PATH] = {};
	DWORD length = GetModuleFileNameW(module, path, MAX_PATH);
	if (length == 0 || length >= MAX_PATH)
		return;

	std::wstring logPath(path);
	size_t dot = logPath.find_last_of(L'.');
	if (dot != std::wstring::npos)
		logPath.resize(dot);
	logPath += L".log";

	std::lock_guard lock(s_logMutex);
	s_logFile = _wfsopen(logPath.c_str(), L"w", _SH_DENYWR);
}


// Writes into the console, only valid for the address checker tool
void LogToConsole()
{
	std::lock_guard lock(s_logMutex);
	s_logFile = stdout;
}

void Log(const char* format, ...)
{
	char message[1024];
	va_list args;
	va_start(args, format);
	vsnprintf(message, sizeof(message), format, args);
	va_end(args);

	SYSTEMTIME time;
	GetLocalTime(&time);

	std::lock_guard lock(s_logMutex);
	if (!s_logFile)
		return;
	fprintf(s_logFile, "%02u:%02u:%02u.%03u [%5lu] %s\n", time.wHour, time.wMinute, time.wSecond,
		time.wMilliseconds, GetCurrentThreadId(), message);
	fflush(s_logFile);  // is slower but its just so that last log lines still reach the log if the game crashes
}
