#include "files.h"
#include "log.h"
#include "paths.h"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace
{
    constexpr int kMaxDepth = 8;

    struct Status
    {
        const char* name;
        const char* message;
    };

    constexpr Status kStatuses[] = {
        { "frames-running", "OnFrameUpdate is running" },
        { "lot-frames", "Lot loaded, OnFrameUpdate ok" },
        { "lot-no-frames", "Lot loaded, OnFrameUpdate has not run yet" },
        { "tick-failed", "Frame update failed" },
        { "bar-opened", "Mod bar opened" },
        { "bar-failed", "Mod bar could not open" },
    };

    bool LessIgnoringCase(const std::string& left, const std::string& right)
    {
        return _stricmp(left.c_str(), right.c_str()) < 0;
    }

    bool EndsWithLua(const std::string& name)
    {
        return name.size() > 4 && _stricmp(name.c_str() + name.size() - 4, ".lua") == 0;
    }

    void ListLuaFiles(const std::string& folder, int depth, std::string& out)
    {
        std::vector<std::string> files;
        std::vector<std::string> folders;
        WIN32_FIND_DATAW found = {};
        HANDLE search = FindFirstFileW(WidePath(folder + "\\*").c_str(), &found);
        if (search == INVALID_HANDLE_VALUE)
            return;
        do
        {
            std::string name = Utf8Path(found.cFileName);
            if (name == "." || name == "..")
                continue;
            if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                folders.push_back(name);
            else if (EndsWithLua(name))
                files.push_back(name);
        } while (FindNextFileW(search, &found));
        FindClose(search);

        std::sort(files.begin(), files.end(), LessIgnoringCase);
        std::sort(folders.begin(), folders.end(), LessIgnoringCase);
        for (const std::string& file : files)
            out += folder + "\\" + file + "\n";
        if (depth < kMaxDepth)
        {
            for (const std::string& child : folders)
                ListLuaFiles(folder + "\\" + child, depth + 1, out);
        }
    }

    int __cdecl LuaListLuaFiles(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        const char* folder = lua.ToString(1);
        if (!folder || !*folder)
        {
            lua.PushNil();
            return 1;
        }
        std::string root = folder;
        std::replace(root.begin(), root.end(), '/', '\\');
        while (!root.empty() && root.back() == '\\')
            root.pop_back();
        std::string out;
        ListLuaFiles(root, 0, out);
        lua.PushString(out.c_str());
        return 1;
    }

    int __cdecl LuaFilePath(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        const char* path = lua.ToString(1);
        if (!path || !*path)
        {
            lua.PushNil();
            return 1;
        }
        std::string result = LuaPath(WidePath(path));
        lua.PushString(result.empty() ? path : result.c_str());
        return 1;
    }

    int __cdecl LuaLogStatus(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        const char* name = lua.ToString(1);
        if (!name)
            return 0;
        for (const Status& status : kStatuses)
        {
            if (strcmp(status.name, name) == 0)
                Log("%s", status.message);
        }
        return 0;
    }
}

void RegisterFileFunctions(const Lua& lua)
{
    lua.Register(&LuaListLuaFiles, "S2UI_ListLuaFiles");
    lua.Register(&LuaFilePath, "S2UI_FilePath");
    lua.Register(&LuaLogStatus, "S2UI_LogStatus");
}
