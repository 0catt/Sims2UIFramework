#pragma once

#include <cstdint>
#include <string>

std::string FrameworkTempFolder();

bool InstallLayoutHook();
uint32_t AddTextLayout(const char* text);
void RemoveTextLayout(uint32_t layout);
