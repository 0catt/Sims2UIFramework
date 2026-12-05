#pragma once

#include <windows.h>

void LogOpen(HMODULE module);
void LogToConsole();
void Log(const char* format, ...);
