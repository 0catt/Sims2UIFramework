#include "paths.h"

#include <windows.h>

#include <algorithm>

namespace
{
    bool IsAscii(const std::wstring& text)
    {
        return std::all_of(text.begin(), text.end(), [](wchar_t c) { return c < 0x80; });
    }

    bool Widen(UINT codePage, DWORD flags, const std::string& text, std::wstring& out)
    {
        int length = MultiByteToWideChar(codePage, flags, text.data(), static_cast<int>(text.size()), nullptr, 0);
        if (length <= 0)
            return false;
        out.resize(static_cast<size_t>(length));
        MultiByteToWideChar(codePage, flags, text.data(), static_cast<int>(text.size()), out.data(), length);
        return true;
    }

    std::string Narrow(UINT codePage, const std::wstring& text)
    {
        int length = WideCharToMultiByte(codePage, 0, text.data(), static_cast<int>(text.size()), nullptr, 0,
                                         nullptr, nullptr);
        if (length <= 0)
            return {};
        std::string out(static_cast<size_t>(length), '\0');
        WideCharToMultiByte(codePage, 0, text.data(), static_cast<int>(text.size()), out.data(), length, nullptr,
                            nullptr);
        return out;
    }

    std::wstring ShortPath(const std::wstring& path)
    {
        DWORD needed = GetShortPathNameW(path.c_str(), nullptr, 0);
        if (needed == 0)
            return path;
        std::wstring out(needed, L'\0');
        DWORD length = GetShortPathNameW(path.c_str(), out.data(), needed);
        if (length == 0 || length >= needed)
            return path;
        out.resize(length);
        return out;
    }

    std::wstring ShortPathOfFile(const std::wstring& path)
    {
        if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES)
            return ShortPath(path);
        size_t slash = path.find_last_of(L"\\/");
        if (slash == std::wstring::npos)
            return path;
        return ShortPath(path.substr(0, slash)) + path.substr(slash);
    }
}

std::wstring WidePath(const std::string& path)
{
    std::wstring out;
    if (path.empty() || Widen(CP_UTF8, MB_ERR_INVALID_CHARS, path, out))
        return out;
    Widen(CP_ACP, 0, path, out);
    return out;
}

std::string Utf8Path(const std::wstring& path)
{
    return Narrow(CP_UTF8, path);
}

std::string GamePath(const std::wstring& path)
{
    if (IsAscii(path))
        return Utf8Path(path);
    std::wstring shorter = ShortPathOfFile(path);
    return Utf8Path(IsAscii(shorter) ? shorter : path);
}

std::string LuaPath(const std::wstring& path)
{
    std::string ansi = Narrow(CP_ACP, path);
    std::wstring back;
    if (Widen(CP_ACP, 0, ansi, back) && back == path)
        return ansi;
    return Narrow(CP_ACP, ShortPathOfFile(path));
}
