#pragma once

#include <string>

std::wstring WidePath(const std::string& path);
std::string Utf8Path(const std::wstring& path);
std::string GamePath(const std::wstring& path);
std::string LuaPath(const std::wstring& path);
