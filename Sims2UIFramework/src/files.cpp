#include "files.h"

#include <windows.h>

#include <algorithm>
#include <string>
#include <vector>

namespace
{
    constexpr int kMaxDepth = 8;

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
        WIN32_FIND_DATAA found = {};
        HANDLE search = FindFirstFileA((folder + "\\*").c_str(), &found);
        if (search == INVALID_HANDLE_VALUE)
            return;
        do
        {
            std::string name = found.cFileName;
            if (name == "." || name == "..")
                continue;
            if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                folders.push_back(name);
            else if (EndsWithLua(name))
                files.push_back(name);
        } while (FindNextFileA(search, &found));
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
}

void RegisterFileFunctions(const Lua& lua)
{
    lua.Register(&LuaListLuaFiles, "S2UI_ListLuaFiles");
}
