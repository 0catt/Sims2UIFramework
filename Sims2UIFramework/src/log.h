#pragma once

#include <windows.h>

void LogOpen(HMODULE module);
void Log(const char* format, ...);
