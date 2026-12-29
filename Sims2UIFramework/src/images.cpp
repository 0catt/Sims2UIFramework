#include "images.h"
#include "game.h"
#include "gamedata.h"
#include "layouts.h"
#include "log.h"
#include "paths.h"
#include "uiwindows.h"

#include <windows.h>

#include <algorithm>
#include <share.h>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../../third_party/stb/stb_image.h"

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

	uint32_t Read32(const std::vector<uint8_t>& data, size_t at)
	{
		uint32_t value = 0;
		std::memcpy(&value, data.data() + at, sizeof(value));
		return value;
	}

	bool ReadAt(FILE* file, uint32_t offset, uint32_t size, std::vector<uint8_t>& data)
	{
		data.resize(size);
		if (size == 0)
			return true;
		if (std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0)
			return false;
		return std::fread(data.data(), 1, size, file) == size;
	}

	//safety net for package resources that are QFS-Compressed 
	bool Decompress(const std::vector<uint8_t>& in, std::vector<uint8_t>& out)
	{
		if (in.size() < 9 || in[4] != 0x10 || in[5] != 0xFB)
			return false;
		size_t size = (static_cast<size_t>(in[6]) << 16) | (static_cast<size_t>(in[7]) << 8) | in[8];
		if (size == 0 || size > kMaxImageBytes)
			return false;
		out.clear();
		out.reserve(size);
		size_t at = 9;
		while (at < in.size())
		{
			uint8_t c0 = in[at];
			size_t plain = 0;
			size_t copy = 0;
			size_t offset = 0;
			bool last = false;
			if (c0 < 0x80)
			{
				if (at + 2 > in.size())
					return false;
				uint8_t c1 = in[at + 1];
				plain = c0 & 0x03;
				copy = ((c0 & 0x1C) >> 2) + 3;
				offset = ((c0 & 0x60) << 3) + c1 + 1;
				at += 2;
			}
			else if (c0 < 0xC0)
			{
				if (at + 3 > in.size())
					return false;
				uint8_t c1 = in[at + 1];
				uint8_t c2 = in[at + 2];
				plain = (c1 >> 6) & 0x03;
				copy = (c0 & 0x3F) + 4;
				offset = ((c1 & 0x3F) << 8) + c2 + 1;
				at += 3;
			}
			else if (c0 < 0xE0)
			{
				if (at + 4 > in.size())
					return false;
				uint8_t c1 = in[at + 1];
				uint8_t c2 = in[at + 2];
				uint8_t c3 = in[at + 3];
				plain = c0 & 0x03;
				copy = ((c0 & 0x0C) << 6) + c3 + 5;
				offset = ((c0 & 0x10) << 12) + (c1 << 8) + c2 + 1;
				at += 4;
			}
			else if (c0 < 0xFC)
			{
				plain = ((c0 & 0x1F) << 2) + 4;
				at += 1;
			}
			else
			{
				plain = c0 & 0x03;
				last = true;
				at += 1;
			}
			if (at + plain > in.size() || out.size() + plain + copy > size)
				return false;
			out.insert(out.end(), in.begin() + at, in.begin() + at + plain);
			at += plain;
			if (copy)
			{
				if (offset > out.size())
					return false;
				size_t from = out.size() - offset;
				for (size_t i = 0; i < copy; ++i)
					out.push_back(out[from + i]);
			}
			if (last)
				break;
		}
		return out.size() == size;
	}

	//finds the jpeg image as bytes inside the package file.
	bool ReadPackageImage(const std::string& path, uint32_t type, uint32_t instance, uint32_t mask, std::vector<uint8_t>& data)
	{
		FILE* file = _wfsopen(WidePath(path).c_str(), L"rb", _SH_DENYNO);
		if (!file)
		{
			Log("Package %s: file not found", path.c_str());
			return false;
		}
		std::vector<uint8_t> header;
		bool ok = ReadAt(file, 0, kHeaderSize, header) && std::memcmp(header.data(), "DBPF", 4) == 0;
		uint32_t count = ok ? Read32(header, 0x24) : 0;
		uint32_t indexOffset = ok ? Read32(header, 0x28) : 0;
		uint32_t indexSize = ok ? Read32(header, 0x2C) : 0;
		size_t entrySize = 0;
		if (count && indexSize % count == 0)
			entrySize = indexSize / count;
		std::vector<uint8_t> index;
		ok = ok && (entrySize == 20 || entrySize == 24) && indexSize <= kMaxImageBytes &&
			ReadAt(file, indexOffset, indexSize, index);
		bool matched = false;
		uint32_t best = 0;
		size_t bestAt = 0;
		for (uint32_t i = 0; ok && i < count; ++i)
		{
			size_t at = i * entrySize;
			uint32_t entryInstance = Read32(index, at + 8);
			if (Read32(index, at) != type || (entryInstance & mask) != instance)
				continue;
			if (!matched || entryInstance > best)
			{
				matched = true;
				best = entryInstance;
				bestAt = at;
			}
		}
		bool found = false;
		if (matched)
		{
			uint32_t offset = Read32(index, bestAt + entrySize - 8);
			uint32_t size = Read32(index, bestAt + entrySize - 4);
			found = size > 0 && size <= kMaxImageBytes && ReadAt(file, offset, size, data);
		}
		std::fclose(file);
		if (!found)
		{
			Log("Package %s: no image %08X %08X", path.c_str(), type, instance);
			return false;
		}
		std::vector<uint8_t> unpacked;
		if (Decompress(data, unpacked))
			data.swap(unpacked);
		return true;
	}

	void Write16(std::vector<uint8_t>& out, uint16_t value)
	{
		out.push_back(static_cast<uint8_t>(value));
		out.push_back(static_cast<uint8_t>(value >> 8));
	}

	void Write32(std::vector<uint8_t>& out, uint32_t value)
	{
		Write16(out, static_cast<uint16_t>(value));
		Write16(out, static_cast<uint16_t>(value >> 16));
	}

	bool CropImage(const std::vector<uint8_t>& in, uint32_t size, std::vector<uint8_t>& out)
	{
		int width = 0;
		int height = 0;
		int channels = 0;
		stbi_uc* pixels = stbi_load_from_memory(in.data(), static_cast<int>(in.size()), &width, &height, &channels, 3);
		if (!pixels)
			return false;
		uint32_t newWidth = (std::min)(static_cast<uint32_t>(width), size);
		uint32_t newHeight = (std::min)(static_cast<uint32_t>(height), size);
		uint32_t left = (static_cast<uint32_t>(width) - newWidth) / 2;
		uint32_t top = (static_cast<uint32_t>(height) - newHeight) / 2;
		uint32_t rowBytes = (newWidth * 3 + 3) & ~3u;
		uint32_t pixelBytes = rowBytes * newHeight;

		out.clear();
		out.reserve(54 + pixelBytes);
		out.push_back('B');
		out.push_back('M');
		Write32(out, 54 + pixelBytes);
		Write32(out, 0);
		Write32(out, 54);
		Write32(out, 40);
		Write32(out, newWidth);
		Write32(out, newHeight);
		Write16(out, 1);
		Write16(out, 24);
		Write32(out, 0);
		Write32(out, pixelBytes);
		Write32(out, 2835);
		Write32(out, 2835);
		Write32(out, 0);
		Write32(out, 0);
		for (uint32_t row = newHeight; row-- > 0;)
		{
			const stbi_uc* source = pixels + ((static_cast<size_t>(top) + row) * width + left) * 3;
			for (uint32_t x = 0; x < newWidth; ++x)
			{
				out.push_back(source[x * 3 + 2]);
				out.push_back(source[x * 3 + 1]);
				out.push_back(source[x * 3]);
			}
			for (uint32_t pad = newWidth * 3; pad < rowBytes; ++pad)
				out.push_back(0);
		}
		stbi_image_free(pixels);
		return true;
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
		using GetterFn = void* (__cdecl*)();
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

	int __cdecl LuaLoadPackageImage(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		const char* path = lua.ToString(1);
		if (!path)
			return ReturnError(lua, "S2UI_LoadPackageImage needs a package file");
		uint32_t type = 0;
		uint32_t instance = 0;
		if (!lua.ToUnsigned(2, type) || !lua.ToUnsigned(3, instance))
			return ReturnError(lua, "S2UI_LoadPackageImage needs a resource type and instance");
		uint32_t mask = 0xFFFFFFFF;
		if (lua.Type(4) != LuaType::None && lua.Type(4) != LuaType::Nil && !lua.ToUnsigned(4, mask))
			return ReturnError(lua, "S2UI_LoadPackageImage instance mask must be a number");
		instance &= mask;
		uint32_t size = 0;
		if (lua.Type(5) != LuaType::None && lua.Type(5) != LuaType::Nil && (!lua.ToUnsigned(5, size) || size > 1024))
			return ReturnError(lua, "S2UI_LoadPackageImage size must be a number up to 1024");

		char id[48];
		std::snprintf(id, sizeof(id), "|%08x|%08x|%08x|%u", type, instance, mask, size);
		std::string normalized = Normalize(path) + id;
		uint64_t stamp = FileStamp(path);
		auto known = s_images.find(normalized);
		if (known == s_images.end() || known->second.stamp != stamp)
		{
			Entry entry;
			if (!ReadPackageImage(path, type, instance, mask, entry.data))
				return ReturnError(lua, "the image is not in that package");
			if (size)
			{
				std::vector<uint8_t> cropped;
				if (!CropImage(entry.data, size, cropped))
					return ReturnError(lua, "could not crop the image");
				entry.data.swap(cropped);
			}
			if (!KnownFormat(normalized, entry.data))
				return ReturnError(lua, "the resource is not a PNG, BMP or JPG image");
			entry.instance = s_nextInstance++;
			std::string packagePath = NextPackagePath();
			std::vector<Entry> fresh;
			fresh.push_back(std::move(entry));
			if (packagePath.empty() || !WritePackage(packagePath, fresh) || !OpenPackage(packagePath))
				return ReturnError(lua, "could not load the image into the game");
			s_images[normalized] = { fresh[0].instance, stamp };
			known = s_images.find(normalized);
		}

		char key[32];
		std::snprintf(key, sizeof(key), "{%08x,%08x}", kImageGroup, known->second.instance);
		lua.PushString(key);
		return 1;
	}

	int __cdecl LuaLotFileName(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		int lot = lua.ToInteger(1);
		if (lot <= 0)
			return ReturnError(lua, "S2UI_LotFileName needs a lot number");

		using GetterFn = void* (__cdecl*)();
		void* service = reinterpret_cast<GetterFn>(Game::Address(GameData::Neighborhood::GetService))();
		void* hood = service ? Game::CallVirtual<void*>(service, GameData::Neighborhood::CurrentSlot) : nullptr;
		if (!hood)
			return ReturnError(lua, "no neighborhood is loaded");

		void* name = Game::MakeString("");
		if (!name)
			return ReturnError(lua, "could not make a game string");
		using GetLotNameFn = bool(__stdcall*)(void*, int, void*);
		reinterpret_cast<GetLotNameFn>(Game::Address(GameData::Neighborhood::GetLotName))(name, lot, hood);
		const char* text = Game::StringText(name);
		std::string result = text ? text : "";
		Game::ReleaseString(name);
		if (result.empty())
			return ReturnError(lua, "the game gave no file name for that lot");
		lua.PushString(result.c_str());
		return 1;
	}
}

void RegisterImageFunctions(const Lua& lua)
{
	lua.Register(&LuaLoadImages, "S2UI_LoadImages");
	lua.Register(&LuaLoadPackageImage, "S2UI_LoadPackageImage");
	lua.Register(&LuaLotFileName, "S2UI_LotFileName");
}
