#include "images.h"
#include "game.h"
#include "gamedata.h"
#include "layouts.h"
#include "log.h"
#include "paths.h"
#include "uiwindows.h"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace
{
    namespace Res = GameData::Resources;

    constexpr uint32_t kImageGroup = 0xA99D8A12;
    constexpr size_t kMaxImageBytes = 16 * 1024 * 1024;
    constexpr size_t kHeaderSize = 96;

    struct Entry
    {
        uint32_t instance;
        std::vector<uint8_t> data;
    };

    struct Loaded
    {
        uint32_t instance;
        uint64_t stamp;
    };

    std::map<std::string, Loaded> s_images;
    uint32_t s_nextInstance = 1;
    int s_nextPackage = 1;
    bool s_cleaned = false;

    std::string Normalize(std::string path)
    {
        std::replace(path.begin(), path.end(), '/', '\\');
        for (char& c : path)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return path;
    }

    uint64_t FileStamp(const std::string& path)
    {
        WIN32_FILE_ATTRIBUTE_DATA info = {};
        if (!GetFileAttributesExW(WidePath(path).c_str(), GetFileExInfoStandard, &info))
            return 0;
        uint64_t written = (static_cast<uint64_t>(info.ftLastWriteTime.dwHighDateTime) << 32) |
                           info.ftLastWriteTime.dwLowDateTime;
        return written ^ (static_cast<uint64_t>(info.nFileSizeLow) << 40);
    }

    bool ReadImage(const std::string& path, std::vector<uint8_t>& data)
    {
        FILE* file = nullptr;
        if (_wfopen_s(&file, WidePath(path).c_str(), L"rb") != 0 || !file)
        {
            Log("Image %s: file not found", path.c_str());
            return false;
        }
        std::fseek(file, 0, SEEK_END);
        long size = std::ftell(file);
        std::fseek(file, 0, SEEK_SET);
        if (size <= 0 || static_cast<size_t>(size) > kMaxImageBytes)
        {
            std::fclose(file);
            Log("Image %s: empty or larger than 16 MB", path.c_str());
            return false;
        }
        data.resize(static_cast<size_t>(size));
        size_t read = std::fread(data.data(), 1, data.size(), file);
        std::fclose(file);
        return read == data.size();
    }

    bool KnownFormat(const std::string& normalized, const std::vector<uint8_t>& data)
    {
        static const uint8_t png[] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
        if (data.size() >= sizeof(png) && std::memcmp(data.data(), png, sizeof(png)) == 0)
            return true;
        if (data.size() >= 3 && data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF)
            return true;
        if (data.size() >= 2 && data[0] == 'B' && data[1] == 'M')
            return true;
        return normalized.size() > 4 && normalized.compare(normalized.size() - 4, 4, ".tga") == 0;
    }

    void Put(std::vector<uint8_t>& out, size_t at, uint32_t value)
    {
        std::memcpy(out.data() + at, &value, sizeof(value));
    }

    void Append(std::vector<uint8_t>& out, uint32_t value)
    {
        size_t at = out.size();
        out.resize(at + sizeof(value));
        Put(out, at, value);
    }

    bool WritePackage(const std::string& path, const std::vector<Entry>& entries)
    {
        std::vector<uint8_t> data(kHeaderSize, 0);
        std::vector<uint8_t> index;
        for (const Entry& entry : entries)
        {
            Append(index, Res::ImageType);
            Append(index, kImageGroup);
            Append(index, entry.instance);
            Append(index, static_cast<uint32_t>(data.size()));
            Append(index, static_cast<uint32_t>(entry.data.size()));
            data.insert(data.end(), entry.data.begin(), entry.data.end());
        }
        uint32_t indexOffset = static_cast<uint32_t>(data.size());
        data.insert(data.end(), index.begin(), index.end());

        std::memcpy(data.data(), "DBPF", 4);
        Put(data, 0x04, 1);
        Put(data, 0x08, 1);
        Put(data, 0x20, 7);
        Put(data, 0x24, static_cast<uint32_t>(entries.size()));
        Put(data, 0x28, indexOffset);
        Put(data, 0x2C, static_cast<uint32_t>(index.size()));
        Put(data, 0x3C, 1);

        FILE* file = nullptr;
        if (_wfopen_s(&file, WidePath(path).c_str(), L"wb") != 0 || !file)
        {
            Log("Could not write %s", path.c_str());
            return false;
        }
        size_t written = std::fwrite(data.data(), 1, data.size(), file);
        std::fclose(file);
        return written == data.size();
    }

    void RemoveOldPackages(const std::string& folder)
    {
        std::wstring wide = WidePath(folder);
        WIN32_FIND_DATAW found = {};
        HANDLE search = FindFirstFileW((wide + L"\\images_*.package").c_str(), &found);
        if (search == INVALID_HANDLE_VALUE)
            return;
        do
        {
            DeleteFileW((wide + L"\\" + found.cFileName).c_str());
        } while (FindNextFileW(search, &found));
        FindClose(search);
    }

    std::string NextPackagePath()
    {
        std::string folder = FrameworkTempFolder();
        if (folder.empty())
            return {};
        if (!s_cleaned)
        {
            RemoveOldPackages(folder);
            s_cleaned = true;
        }
        char name[40];
        std::snprintf(name, sizeof(name), "\\images_%d.package", s_nextPackage++);
        return folder + name;
    }

    bool OpenPackage(const std::string& path)
    {
        using GetterFn = void*(__cdecl*)();
        void* manager = reinterpret_cast<GetterFn>(Game::Address(Res::GetManager))();
        void* director = reinterpret_cast<GetterFn>(Game::Address(Res::GetDirector))();
        if (!manager || !director)
        {
            Log("Images: the game's resource manager is not ready");
            return false;
        }
        if (!Game::SlotIs(manager, Res::RegisterPackage.slot, Res::RegisterPackage.rva) ||
            !Game::SlotIs(director, Res::GetClassObject.slot, Res::GetClassObject.rva))
        {
            Log("Images: unexpected resource manager or object factory");
            return false;
        }

        void* package = nullptr;
        if (!Game::CallVirtual<bool>(director, Res::GetClassObject.slot, Res::PackageClass, Res::PackageInterface,
                                     &package) ||
            !package)
        {
            Log("Images: the game could not create a package file");
            return false;
        }
        if (!Game::SlotIs(package, Res::PackageInit.slot, Res::PackageInit.rva) ||
            !Game::SlotIs(package, Res::PackageSetPath.slot, Res::PackageSetPath.rva))
        {
            Log("Images: unexpected package file object");
            Game::Release(package);
            return false;
        }

        void* text = Game::MakeString(path.c_str());
        if (!text)
        {
            Game::Release(package);
            return false;
        }
        bool pathSet = Game::CallVirtual<bool>(package, Res::PackageSetPath.slot, text);
        Game::ReleaseString(text);
        if (!pathSet)
        {
            Log("Images: the game refused the package path %s", path.c_str());
            Game::Release(package);
            return false;
        }
        Game::CallVirtual<bool>(package, Res::PackageInit.slot);
        Game::CallVirtual<bool>(manager, Res::RegisterPackage.slot, package);
        return true;
    }

    std::vector<std::string> SplitLines(const char* text)
    {
        std::vector<std::string> lines;
        std::string line;
        for (const char* c = text; *c; ++c)
        {
            if (*c == '\n')
            {
                lines.push_back(line);
                line.clear();
            }
            else if (*c != '\r')
            {
                line += *c;
            }
        }
        if (!line.empty())
            lines.push_back(line);
        return lines;
    }

    int __cdecl LuaLoadImages(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        const char* list = lua.ToString(1);
        if (!list)
            return ReturnError(lua, "S2UI_LoadImages needs a list of files");

        std::vector<std::string> paths = SplitLines(list);
        std::vector<uint32_t> instances(paths.size(), 0);
        std::vector<Entry> fresh;
        std::vector<std::string> freshNames;
        std::map<std::string, Loaded> replaced;

        for (size_t i = 0; i < paths.size(); ++i)
        {
            if (paths[i].empty())
                continue;
            std::string normalized = Normalize(paths[i]);
            uint64_t stamp = FileStamp(paths[i]);
            auto known = s_images.find(normalized);
            if (known != s_images.end())
            {
                if (known->second.stamp == stamp)
                {
                    instances[i] = known->second.instance;
                    continue;
                }
                replaced[normalized] = known->second;
            }
            Entry entry;
            if (!ReadImage(paths[i], entry.data))
                continue;
            if (!KnownFormat(normalized, entry.data))
            {
                Log("Image %s: not a PNG, TGA, BMP or JPG file", paths[i].c_str());
                continue;
            }
            entry.instance = s_nextInstance++;
            instances[i] = entry.instance;
            s_images[normalized] = { entry.instance, stamp };
            freshNames.push_back(normalized);
            fresh.push_back(std::move(entry));
        }

        if (!fresh.empty())
        {
            std::string path = NextPackagePath();
            if (path.empty() || !WritePackage(path, fresh) || !OpenPackage(path))
            {
                for (size_t i = 0; i < fresh.size(); ++i)
                {
                    auto old = replaced.find(freshNames[i]);
                    uint32_t fallback = 0;
                    if (old != replaced.end())
                    {
                        s_images[freshNames[i]] = old->second;
                        fallback = old->second.instance;
                    }
                    else
                    {
                        s_images.erase(freshNames[i]);
                    }
                    for (uint32_t& instance : instances)
                    {
                        if (instance == fresh[i].instance)
                            instance = fallback;
                    }
                }
            }
        }

        std::string out;
        for (uint32_t instance : instances)
        {
            if (instance)
            {
                char key[32];
                std::snprintf(key, sizeof(key), "{%08x,%08x}", kImageGroup, instance);
                out += key;
            }
            out += '\n';
        }
        lua.PushString(out.c_str());
        return 1;
    }
}

void RegisterImageFunctions(const Lua& lua)
{
    lua.Register(&LuaLoadImages, "S2UI_LoadImages");
}
