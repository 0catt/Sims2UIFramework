#include "layouts.h"
#include "game.h"
#include "gamedata.h"
#include "log.h"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <map>
#include <string>

namespace
{
    namespace Service = GameData::ScriptService;

    constexpr uint32_t kLayoutGroup = 0xA99D8A11;
    constexpr uint32_t kFirstTextLayout = 0x52A20000;
    constexpr uint32_t kLastTextLayout = 0x52A2FFFF;

    struct ResourceKey
    {
        uint32_t type;
        uint32_t group;
        uint32_t instance;
        uint32_t extra;
    };

    using ParseKeyFn = void*(__thiscall*)(void*, const ResourceKey*);
    using ParseFileFn = void*(__thiscall*)(void*, void*);

    ParseKeyFn s_originalParseKey = nullptr;
    std::map<uint32_t, std::string> s_files;
    uint32_t s_nextLayout = kFirstTextLayout;

    std::string LayoutFolder()
    {
        char temp[MAX_PATH] = {};
        DWORD length = GetTempPathA(MAX_PATH, temp);
        if (length == 0 || length >= MAX_PATH)
            return {};
        std::string folder = std::string(temp) + "Sims2UIFramework";
        CreateDirectoryA(folder.c_str(), nullptr);
        return folder;
    }

    void* __fastcall ParseKey(void* service, void*, const ResourceKey* key)
    {
        if (key && key->group == kLayoutGroup)
        {
            auto found = s_files.find(key->instance);
            if (found != s_files.end())
            {
                void* path = Game::MakeString(found->second.c_str());
                if (!path)
                    return nullptr;
                auto parseFile = reinterpret_cast<ParseFileFn>(Game::Address(Service::ParseFile.rva));
                void* script = parseFile(service, path);
                Game::ReleaseString(path);
                if (!script)
                    Log("The game could not parse layout %08X", key->instance);
                return script;
            }
        }
        return s_originalParseKey(service, key);
    }
}

bool InstallLayoutHook()
{
    auto* slot = reinterpret_cast<void**>(Game::Address(Service::Vtable)) + Service::ParseKey.slot;
    DWORD oldProtect = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &oldProtect))
    {
        Log("Could not hook layout loading (error %lu)", GetLastError());
        return false;
    }
    s_originalParseKey = reinterpret_cast<ParseKeyFn>(*slot);
    *slot = reinterpret_cast<void*>(&ParseKey);
    VirtualProtect(slot, sizeof(void*), oldProtect, &oldProtect);
    Log("Layout hook installed");
    return true;
}

uint32_t AddTextLayout(const char* text)
{
    if (!s_originalParseKey)
        return 0;
    std::string folder = LayoutFolder();
    if (folder.empty())
        return 0;

    uint32_t layout = s_nextLayout;
    s_nextLayout = s_nextLayout == kLastTextLayout ? kFirstTextLayout : s_nextLayout + 1;

    char name[32];
    std::snprintf(name, sizeof(name), "\\layout_%08X.txt", layout);
    std::string path = folder + name;

    FILE* file = nullptr;
    if (fopen_s(&file, path.c_str(), "wb") != 0 || !file)
    {
        Log("Could not write layout file %s", path.c_str());
        return 0;
    }
    std::fwrite(text, 1, std::strlen(text), file);
    std::fclose(file);

    s_files[layout] = path;
    return layout;
}

void RemoveTextLayout(uint32_t layout)
{
    auto found = s_files.find(layout);
    if (found == s_files.end())
        return;
    DeleteFileA(found->second.c_str());
    s_files.erase(found);
}
