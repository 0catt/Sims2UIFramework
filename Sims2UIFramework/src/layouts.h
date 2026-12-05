#pragma once

#include <cstdint>

bool InstallLayoutHook();
uint32_t AddTextLayout(const char* text);
void RemoveTextLayout(uint32_t layout);
