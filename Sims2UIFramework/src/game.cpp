#include "game.h"
#include "gamedata.h"
#include "log.h"

#include <windows.h>

#include <cstdlib>
#include <cstring>
#include <iterator>
#include <vector>

namespace
{
    constexpr wchar_t kLegacyVersion[] = L"1.18.0.187";
    constexpr wchar_t kLegacy189Version[] = L"1.18.0.189";
    constexpr wchar_t kUltimateVersion[] = L"1.17.0.66";

    uintptr_t s_base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    uintptr_t s_pointerBase = s_base;
    Game::Version s_version = Game::Version::Unknown;

    bool ParsePattern(const char* text, std::vector<int>& pattern)
    {
        pattern.clear();
        const char* p = text;
        while (*p)
        {
            if (*p == ' ')
            {
                ++p;
                continue;
            }
            if (p[0] == '?' && p[1] == '?')
            {
                pattern.push_back(-1);
                p += 2;
                continue;
            }
            char hex[3] = { p[0], p[1], 0 };
            char* end = nullptr;
            long value = strtol(hex, &end, 16);
            if (end != hex + 2)
                return false;
            pattern.push_back(static_cast<int>(value));
            p += 2;
        }
        return true;
    }

    bool MatchSignature(const GameData::Signature& signature, bool quiet)
    {
        std::vector<int> pattern;
        if (!ParsePattern(signature.bytes, pattern))
            return false;

        const BYTE* code = reinterpret_cast<const BYTE*>(s_base + signature.rva);
        for (size_t i = 0; i < pattern.size(); ++i)
        {
            if (pattern[i] >= 0 && code[i] != pattern[i])
            {
                if (!quiet)
                    Log("Signature %s differs at byte %zu (expected %02X, found %02X)", signature.name, i, pattern[i], code[i]);
                return false;
            }
        }
        return true;
    }

    const GameData::Signature& HookSignature()
    {
        switch (s_version)
        {
        case Game::Version::Ultimate:
            return GameData::Signatures::Ultimate::Hook;
        case Game::Version::Legacy189:
            return GameData::Signatures::Legacy189::Hook;
        default:
            return GameData::Signatures::Legacy::Hook;
        }
    }

    bool CheckSignatures(const GameData::Signature* signatures, size_t count)
    {
        for (size_t i = 0; i < count; ++i)
        {
            if (!MatchSignature(signatures[i], false))
                return false;
        }
        return true;
    }

    bool CheckCodeSignatures()
    {
        switch (s_version)
        {
        case Game::Version::Ultimate:
            return CheckSignatures(GameData::Signatures::Ultimate::Code, std::size(GameData::Signatures::Ultimate::Code));
        case Game::Version::Legacy189:
            return CheckSignatures(GameData::Signatures::Legacy189::Code, std::size(GameData::Signatures::Legacy189::Code));
        default:
            return CheckSignatures(GameData::Signatures::Legacy::Code, std::size(GameData::Signatures::Legacy::Code));
        }
    }

    bool CheckSlots(const char* name, const GameData::Rva& vtableRva, const GameData::Method* slots, size_t count)
    {
        void* const* vtable = reinterpret_cast<void* const*>(Game::Address(vtableRva));
        for (size_t i = 0; i < count; ++i)
        {
            uintptr_t expected = s_pointerBase + Game::Pick(slots[i].rva);
            uintptr_t found = reinterpret_cast<uintptr_t>(vtable[slots[i].slot]);
            if (found != expected)
            {
                Log("%s slot %d is %08X, expected %08X", name, slots[i].slot, found, expected);
                return false;
            }
        }
        return true;
    }
}

namespace Game
{
    Version VersionOf(const wchar_t* path)
    {
        DWORD handle = 0;
        DWORD size = GetFileVersionInfoSizeW(path, &handle);
        if (size == 0)
        {
            Log("Could not read the game's version info (error %lu)", GetLastError());
            return Version::Unknown;
        }

        std::vector<BYTE> data(size);
        if (!GetFileVersionInfoW(path, 0, size, data.data()))
            return Version::Unknown;

        struct Translation
        {
            WORD language;
            WORD codePage;
        };

        Translation* translations = nullptr;
        UINT translationsSize = 0;
        if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&translations),
                            &translationsSize) || !translations || translationsSize < sizeof(Translation))
        {
            Log("The game's version info has no translation table");
            return Version::Unknown;
        }

        for (UINT i = 0; i < translationsSize / sizeof(Translation); ++i)
        {
            wchar_t key[64];
            swprintf_s(key, L"\\StringFileInfo\\%04x%04x\\FileVersion", translations[i].language,
                       translations[i].codePage);

            wchar_t* version = nullptr;
            UINT versionLength = 0;
            if (!VerQueryValueW(data.data(), key, reinterpret_cast<void**>(&version), &versionLength) || !version)
                continue;

            Log("Game version %ls", version);
            if (wcscmp(version, kLegacyVersion) == 0)
                return Version::Legacy;
            if (wcscmp(version, kLegacy189Version) == 0)
                return Version::Legacy189;
            if (wcscmp(version, kUltimateVersion) == 0)
                return Version::Ultimate;
            return Version::Unknown;
        }

        Log("The game's version info has no FileVersion string");
        return Version::Unknown;
    }

    bool IsSupportedVersion()
    {
        wchar_t path[MAX_PATH] = {};
        DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return false;

        s_version = VersionOf(path);
        if (s_version == Version::Unknown)
            return false;
        Log("Using the addresses for %s", VersionName(s_version));
        return true;
    }

    bool CodeReady()
    {
        return MatchSignature(HookSignature(), true);
    }

    bool Init()
    {
        if (!MatchSignature(HookSignature(), false))
            return false;

        if (!CheckCodeSignatures())
            return false;

        for (const GameData::MethodTable& table : GameData::Tables)
        {
            if (!CheckSlots(table.name, table.vtable, table.methods, static_cast<size_t>(table.count)))
                return false;
        }

        return true;
    }

    void UseImage(uintptr_t base, uintptr_t pointerBase, Version version)
    {
        s_base = base;
        s_pointerBase = pointerBase;
        s_version = version;
    }

    Version CurrentVersion()
    {
        return s_version;
    }

    const char* VersionName(Version version)
    {
        switch (version)
        {
        case Version::Legacy:
        case Version::Legacy189:
            return "The Sims 2 Legacy Collection";
        case Version::Ultimate:
            return "The Sims 2 Ultimate Collection";
        default:
            return "an unknown version";
        }
    }

    uintptr_t Base()
    {
        return s_base;
    }

    uintptr_t Address(const GameData::Rva& rva)
    {
        return s_base + Pick(rva);
    }

    bool SlotIs(void* object, int slot, const GameData::Rva& rva)
    {
        void* const* vtable = *reinterpret_cast<void* const**>(object);
        return reinterpret_cast<uintptr_t>(vtable[slot]) == s_pointerBase + Pick(rva);
    }
}
