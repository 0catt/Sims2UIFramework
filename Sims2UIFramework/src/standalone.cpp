/*
* Sims2UIFramework - standalone.cpp
*
* Experimental build for games without TS2 Extender (like Sims2RPC).
* Loads the Lua mods itself and offers the Lua functions they expect.
*
*
* Copyright (c) 2026 0Catt
* Licensed under the MIT License. See LICENSE for details.
*/

#include "standalone.h"

#ifdef S2UI_STANDALONE

#include "files.h"
#include "game.h"
#include "gamedata.h"
#include "log.h"
#include "paths.h"

#include <windows.h>
#include <shlobj.h>

#include <cstdio>
#include <ctime>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
	namespace Code = GameData::Signatures::Ultimate::Standalone;

	using LuaReader = const char*(__cdecl*)(void* state, void* data, size_t* size);
	using LuaLoadFn = int(__cdecl*)(void* state, LuaReader reader, void* data, const char* name);
	using LuaPCallFn = int(__cdecl*)(void* state, int arguments, int results, int handler);
	using LuaPushLStringFn = void(__cdecl*)(void* state, const char* text, size_t length);
	using GetGameStateFn = void*(__cdecl*)();
	using GetComDirectoryFn = void*(__cdecl*)();

	constexpr int kDelegateCount = 5;
	constexpr const char* kDelegateNames[kDelegateCount] = {
		"OnBuildPieMenu", "OnModifyVoiceEvent", "OnFrameUpdate", "OnNeighborhoodLoaded", "OnLotLoaded"
	};
	constexpr int kOnFrameUpdate = 2;
	constexpr int kOnNeighborhoodLoaded = 3;
	constexpr int kOnLotLoaded = 4;
	constexpr const char* kExtenderModules[] = { "TS2Extender.asi", "TS2ExtenderUC.asi" };

	constexpr uint32_t kStateLot = 0x0BEA28C2;
	constexpr uint32_t kStateNeighborhood = 0xABEA28C7;
	constexpr uint32_t kStateMainMenu = 0xCBEA28F9;
	constexpr UINT kTickMilliseconds = 15;
	constexpr uint32_t kCheatParserClass = 0x2A4915EA;
	constexpr uint32_t kCheatParserInterface = 0x4A490E00;
	constexpr uint32_t kCheatCommandInterface = 0xAADA39C7;
	constexpr int kArgumentCountSlot = 7;
	constexpr int kArgumentSlot = 4;

	void RunCheat(const std::string& name, void* arguments);
	void RegisterPendingCheats();

	class CheatCommand
	{
	public:
		CheatCommand(const std::string& name, const std::string& help) : m_name(name), m_help(help) {}
		virtual bool QueryInterface(uint32_t id, void** out)
		{
			if (!out || (id != 1 && id != kCheatCommandInterface))
				return false;
			*out = this;
			AddRef();
			return true;
		}
		virtual uint32_t AddRef() { return ++m_refs; }
		virtual uint32_t Release()
		{
			if (m_refs > 1)
				--m_refs;
			return m_refs;
		}
		virtual void SetOwner(void* owner, uint32_t) { m_owner = owner; }
		virtual void Execute(void* arguments) { RunCheat(m_name, arguments); }
		virtual const char* Name() { return m_name.c_str(); }
		virtual const char* Description(uint32_t) { return Help(); }
		virtual bool Hidden() { return false; }
		virtual uint32_t Flags() { return 0; }
		virtual ~CheatCommand() = default;
		virtual const char* Help() { return m_help.c_str(); }
		virtual void* Owner() { return m_owner; }

	private:
		void* m_owner = nullptr;
		uint32_t m_refs = 1;
		std::string m_name;
		std::string m_help;
	};

	struct Callback
	{
		int id;
		int priority;
		int ref;
	};

	bool s_checked = false;
	bool s_enabled = false;
	void* s_state = nullptr;
	Lua s_lua(nullptr);
	std::vector<Lua> s_setups;
	bool s_waitLogged = false;
	int s_nextId = 1;
	std::vector<Callback> s_callbacks[kDelegateCount];
	std::set<int> s_failedCallbacks;
	std::map<std::string, int> s_cheats;
	std::map<std::string, CheatCommand*> s_commands;
	std::vector<CheatCommand*> s_pendingCommands;
	std::string s_userDirectory;
	UINT_PTR s_timer = 0;
	int s_tickDepth = 0;
	constexpr int kMaxTickDepth = 4;
	bool s_ticked = false;
	uint32_t s_gameState = 0;
	std::map<int, FILE*> s_files;
	int s_nextFile = 1;

	struct Chunk
	{
		const std::string* text;
		bool given;
	};

	const char* __cdecl ReadChunk(void*, void* data, size_t* size)
	{
		Chunk* chunk = static_cast<Chunk*>(data);
		if (chunk->given)
		{
			*size = 0;
			return nullptr;
		}
		chunk->given = true;
		*size = chunk->text->size();
		return chunk->text->data();
	}

	void* StateOf(const Lua& lua)
	{
		return *reinterpret_cast<void**>(static_cast<uint8_t*>(lua.Interface()) + GameData::LuaInterface::StateOffset);
	}

	int CallTop(void* state, int arguments, int results = 0)
	{
		return reinterpret_cast<LuaPCallFn>(Game::Address(GameData::LuaPCall))(state, arguments, results, 0);
	}

	int LoadChunk(const Lua& lua, const std::string& text, const std::string& name)
	{
		Chunk chunk{ &text, false };
		auto load = reinterpret_cast<LuaLoadFn>(Game::Base() + Code::LuaLoad.rva);
		return load(StateOf(lua), &ReadChunk, &chunk, name.c_str());
	}

	void PushBytes(const Lua& lua, const std::string& bytes)
	{
		reinterpret_cast<LuaPushLStringFn>(Game::Base() + Code::LuaPushLString.rva)(StateOf(lua), bytes.data(), bytes.size());
	}

	std::string PopMessage(const Lua& lua)
	{
		const char* message = lua.ToString(-1);
		std::string text = message ? message : "(no message)";
		lua.SetTop(-2);
		return text;
	}

	bool RunChunk(const Lua& lua, const std::string& text, const std::string& name)
	{
		int status = LoadChunk(lua, text, "@" + name);
		if (status == 0)
			status = CallTop(StateOf(lua), 0);
		if (status == 0)
			return true;
		Log("Standalone: %s failed: %s", name.c_str(), PopMessage(lua).c_str());
		return false;
	}

	bool ReadWholeFile(const std::string& path, std::string& text)
	{
		HANDLE file = CreateFileW(WidePath(path).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE)
			return false;
		LARGE_INTEGER size = {};
		bool ok = GetFileSizeEx(file, &size) && size.QuadPart < 64 * 1024 * 1024;
		if (ok)
		{
			text.resize(static_cast<size_t>(size.QuadPart));
			DWORD read = 0;
			ok = text.empty() || (ReadFile(file, text.data(), static_cast<DWORD>(text.size()), &read, nullptr) &&
				read == text.size());
		}
		CloseHandle(file);
		return ok;
	}

	std::string FindUserDirectory()
	{
		wchar_t* documents = nullptr;
		if (FAILED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &documents)))
			return {};
		std::wstring folder = documents;
		CoTaskMemFree(documents);

		wchar_t name[MAX_PATH] = L"The Sims 2";
		DWORD size = sizeof(name);
		RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\EA GAMES\\The Sims 2", L"DisplayName",
			RRF_RT_REG_SZ | RRF_SUBKEY_WOW6432KEY, nullptr, name, &size);
		return Utf8Path(folder + L"\\EA Games\\" + name);
	}

	bool IsExtenderFile(const std::string& path)
	{
		size_t slash = path.find_last_of("\\/");
		std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
		return _stricmp(name.c_str(), "TS2Extender.lua") == 0;
	}

	uint32_t ReadGameState()
	{
		__try
		{
			void* game = reinterpret_cast<GetGameStateFn>(Game::Base() + Code::GetGameState.rva)();
			if (!game)
				return 0;
			return Game::CallVirtual<uint32_t>(game, 0x14 / 4);
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return 0;
		}
	}

	bool HasGameScripts(const Lua& lua)
	{
		static const std::string probe = "return type(SimulatorGlobal) == 'table'";
		if (LoadChunk(lua, probe, "=Sims2UIFramework standalone check") != 0 || CallTop(StateOf(lua), 0, 1) != 0)
		{
			PopMessage(lua);
			return false;
		}
		bool found = lua.ToBoolean(-1);
		lua.SetTop(-2);
		return found;
	}

	void LoadMods(const Lua& lua);
	void ForgetState();

	bool TryLoadMods()
	{
		for (size_t i = s_setups.size(); i-- > 0;)
		{
			if (!HasGameScripts(s_setups[i]))
				continue;
			ForgetState();
			s_lua = s_setups[i];
			s_state = StateOf(s_lua);
			Log("Standalone: the game scripts are in setup %zu (state %p), loading the mods there", i + 1, s_state);
			LoadMods(s_lua);
			return true;
		}
		if (!s_waitLogged)
		{
			s_waitLogged = true;
			Log("Standalone: waiting for the game scripts before loading the mods");
		}
		return false;
	}

	bool StillRegistered(int delegate, int id)
	{
		for (const Callback& callback : s_callbacks[delegate])
		{
			if (callback.id == id)
				return true;
		}
		return false;
	}

	void Fire(int delegate)
	{
		std::vector<Callback> snapshot = s_callbacks[delegate];
		for (const Callback& callback : snapshot)
		{
			if (!StillRegistered(delegate, callback.id))
				continue;
			s_lua.PushRef(callback.ref);
			if (CallTop(s_state, 0) == 0)
				continue;
			std::string message = PopMessage(s_lua);
			if (s_failedCallbacks.insert(callback.id).second)
				Log("Standalone: %s callback %d failed: %s", kDelegateNames[delegate], callback.id, message.c_str());
		}
	}

	bool Tickable(uint32_t state)
	{
		return state == kStateLot || state == kStateNeighborhood || state == kStateMainMenu;
	}

	void CALLBACK OnTick(HWND, UINT, UINT_PTR, DWORD)
	{
		if (s_setups.empty() || s_tickDepth >= kMaxTickDepth)
			return;
		if (s_tickDepth > 0)
		{
			if (s_state && Tickable(s_gameState))
			{
				++s_tickDepth;
				Fire(kOnFrameUpdate);
				--s_tickDepth;
			}
			return;
		}
		++s_tickDepth;
		if (!s_ticked)
		{
			s_ticked = true;
			Log("Standalone: ticking on thread %lu", GetCurrentThreadId());
		}
		uint32_t state = ReadGameState();
		if (state != s_gameState)
			Log("Standalone: game state %08X", state);
		if (!s_state && (!Tickable(state) || !TryLoadMods()))
		{
			s_gameState = state;
			--s_tickDepth;
			return;
		}
		if (state != s_gameState)
		{
			s_gameState = state;
			if (state == kStateLot)
				Fire(kOnLotLoaded);
			else if (state == kStateNeighborhood)
				Fire(kOnNeighborhoodLoaded);
		}
		RegisterPendingCheats();
		if (Tickable(state))
			Fire(kOnFrameUpdate);
		--s_tickDepth;
	}

	int __cdecl LuaGetUserDirectory(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		lua.PushString(s_userDirectory.c_str());
		return 1;
	}

	int __cdecl LuaAddGameCallback(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		int delegate = lua.ToInteger(1);
		if (delegate < 0 || delegate >= kDelegateCount || lua.Type(2) != LuaType::Function)
			return ReturnError(lua, "AddGameCallback needs a delegate and a function");
		int priority = lua.Type(3) == LuaType::Number ? lua.ToInteger(3) : 0;
		lua.PushValue(2);
		int ref = lua.Ref();
		std::vector<Callback>& list = s_callbacks[delegate];
		size_t at = 0;
		while (at < list.size() && list[at].priority <= priority)
			++at;
		int id = s_nextId++;
		list.insert(list.begin() + static_cast<std::ptrdiff_t>(at), Callback{ id, priority, ref });
		lua.PushNumber(id);
		return 1;
	}

	int __cdecl LuaRemoveGameCallback(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		int delegate = lua.ToInteger(1);
		int id = lua.ToInteger(2);
		if (delegate < 0 || delegate >= kDelegateCount)
			return 0;
		std::vector<Callback>& list = s_callbacks[delegate];
		for (size_t i = 0; i < list.size(); ++i)
		{
			if (list[i].id == id)
			{
				lua.Unref(list[i].ref);
				list.erase(list.begin() + static_cast<std::ptrdiff_t>(i));
				break;
			}
		}
		return 0;
	}

	std::string Lower(std::string text)
	{
		for (char& c : text)
			c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
		return text;
	}

	void* CheatParser()
	{
		void* directory = reinterpret_cast<GetComDirectoryFn>(Game::Base() + Code::GetComDirectory.rva)();
		if (!directory)
			return nullptr;
		void* parser = nullptr;
		if (!Game::CallVirtual<bool>(directory, 5, kCheatParserClass, kCheatParserInterface, &parser))
			return nullptr;
		return parser;
	}

	bool s_cheatConsoleEnabled = true;

	DWORD GuardedRegister(void* parser, void* command)
	{
		__try
		{
			Game::CallVirtual<bool>(parser, 4, command);
			return 0;
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return GetExceptionCode();
		}
	}

	void* GuardedCheatParser()
	{
		__try
		{
			return CheatParser();
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return nullptr;
		}
	}

	void RegisterPendingCheats()
	{
		if (!s_cheatConsoleEnabled || s_pendingCommands.empty())
			return;
		void* parser = GuardedCheatParser();
		if (!parser)
			return;
		size_t added = 0;
		for (CheatCommand* command : s_pendingCommands)
		{
			DWORD problem = GuardedRegister(parser, command);
			if (problem != 0)
			{
				Log("Standalone: adding cheat \"%s\" failed (exception %08lX), cheats are off for this session",
					command->Name(), problem);
				s_cheatConsoleEnabled = false;
				break;
			}
			++added;
		}
		Game::CallVirtual<uint32_t>(parser, 2);
		Log("Standalone: added %zu cheats to the cheat console", added);
		s_pendingCommands.clear();
	}

	constexpr int kMaxCheatWords = 16;

	int GuardedArguments(void* arguments, const char** words)
	{
		__try
		{
			int count = arguments ? Game::CallVirtual<int>(arguments, kArgumentCountSlot) : 0;
			int used = 0;
			for (int i = 1; i < count && used < kMaxCheatWords; ++i)
				words[used++] = Game::CallVirtual<const char*>(arguments, kArgumentSlot, i);
			return used;
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return -1;
		}
	}

	void RunCheat(const std::string& name, void* arguments)
	{
		auto found = s_cheats.find(Lower(name));
		if (!s_state || found == s_cheats.end())
		{
			Log("Standalone: cheat \"%s\" is not loaded", name.c_str());
			return;
		}
		const char* words[kMaxCheatWords] = {};
		int count = GuardedArguments(arguments, words);
		if (count < 0)
		{
			Log("Standalone: could not read the words typed after \"%s\"", name.c_str());
			count = 0;
		}
		s_lua.PushRef(found->second);
		for (int i = 0; i < count; ++i)
			s_lua.PushString(words[i] ? words[i] : "");
		if (CallTop(s_state, count) != 0)
			Log("Standalone: cheat \"%s\" failed: %s", name.c_str(), PopMessage(s_lua).c_str());
	}

	int __cdecl LuaRegisterCheat(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		const char* name = lua.ToString(1);
		const char* help = lua.ToString(2);
		if (!name || !*name || lua.Type(3) != LuaType::Function || StateOf(lua) != s_state)
			return 0;
		std::string key = Lower(name);
		if (s_cheats.count(key))
			return 0;
		lua.PushValue(3);
		s_cheats[key] = lua.Ref();
		if (!s_commands.count(key))
		{
			CheatCommand* command = new CheatCommand(name, help ? help : "");
			s_commands[key] = command;
			s_pendingCommands.push_back(command);
		}
		return 0;
	}

	int __cdecl LuaGetKey(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		int key = lua.ToInteger(1);
		DWORD process = 0;
		GetWindowThreadProcessId(GetForegroundWindow(), &process);
		bool held = process == GetCurrentProcessId() && key > 0 && key < 256 && (GetAsyncKeyState(key) & 0x8000) != 0;
		lua.PushBoolean(held);
		return 1;
	}

	bool ValidMode(const std::string& mode)
	{
		if (mode.empty() || mode.size() > 3 || (mode[0] != 'r' && mode[0] != 'w' && mode[0] != 'a'))
			return false;
		for (size_t i = 1; i < mode.size(); ++i)
		{
			if (mode[i] != '+' && mode[i] != 'b')
				return false;
		}
		return true;
	}

	FILE* FileArgument(const Lua& lua)
	{
		auto found = s_files.find(lua.ToInteger(1));
		return found == s_files.end() ? nullptr : found->second;
	}

	int __cdecl LuaFileOpen(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		const char* path = lua.ToString(1);
		const char* modeText = lua.ToString(2);
		std::string mode = modeText ? modeText : "r";
		if (!path || !*path || !ValidMode(mode))
		{
			lua.PushNil();
			lua.PushString("bad file name or mode");
			return 2;
		}
		FILE* file = nullptr;
		std::wstring wideMode(mode.begin(), mode.end());
		if (_wfopen_s(&file, WidePath(path).c_str(), wideMode.c_str()) != 0 || !file)
		{
			std::string message = std::string(path) + ": cannot open file";
			lua.PushNil();
			lua.PushString(message.c_str());
			return 2;
		}
		int handle = s_nextFile++;
		s_files[handle] = file;
		lua.PushNumber(handle);
		return 1;
	}

	int __cdecl LuaFileRead(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		FILE* file = FileArgument(lua);
		if (!file)
		{
			lua.PushNil();
			return 1;
		}
		std::string text;
		if (lua.Type(2) == LuaType::Number)
		{
			int count = lua.ToInteger(2);
			if (count < 0)
				count = 0;
			text.resize(static_cast<size_t>(count));
			size_t read = count > 0 ? fread(text.data(), 1, text.size(), file) : 0;
			text.resize(read);
			if (count > 0 && read == 0)
			{
				lua.PushNil();
				return 1;
			}
			PushBytes(lua, text);
			return 1;
		}
		const char* formatText = lua.ToString(2);
		std::string format = formatText ? formatText : "*l";
		if (format.compare(0, 2, "*a") == 0)
		{
			char buffer[4096];
			size_t read = 0;
			while ((read = fread(buffer, 1, sizeof(buffer), file)) > 0)
				text.append(buffer, read);
			PushBytes(lua, text);
			return 1;
		}
		if (format.compare(0, 2, "*n") == 0)
		{
			double number = 0;
			if (fscanf_s(file, "%lf", &number) == 1)
				lua.PushNumber(number);
			else
				lua.PushNil();
			return 1;
		}
		int c = 0;
		bool any = false;
		while ((c = fgetc(file)) != EOF)
		{
			any = true;
			if (c == '\n')
				break;
			text.push_back(static_cast<char>(c));
		}
		if (!any)
		{
			lua.PushNil();
			return 1;
		}
		PushBytes(lua, text);
		return 1;
	}

	int __cdecl LuaFileWrite(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		FILE* file = FileArgument(lua);
		const char* text = lua.ToString(2);
		bool ok = file && text && fputs(text, file) >= 0;
		lua.PushBoolean(ok);
		return 1;
	}

	int __cdecl LuaFileSeek(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		FILE* file = FileArgument(lua);
		const char* whenceText = lua.ToString(2);
		std::string whence = whenceText ? whenceText : "cur";
		int origin = whence == "set" ? SEEK_SET : whence == "end" ? SEEK_END : SEEK_CUR;
		if (!file || _fseeki64(file, lua.ToInteger(3), origin) != 0)
		{
			lua.PushNil();
			return 1;
		}
		lua.PushNumber(static_cast<double>(_ftelli64(file)));
		return 1;
	}

	int __cdecl LuaFileClose(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		auto found = s_files.find(lua.ToInteger(1));
		if (found != s_files.end())
		{
			fclose(found->second);
			s_files.erase(found);
		}
		return 0;
	}

	bool ValidDateFormat(const std::string& format)
	{
		static const std::string allowed = "aAbBcdHIjmMpSUwWxXyYZ%";
		for (size_t i = 0; i < format.size(); ++i)
		{
			if (format[i] != '%')
				continue;
			if (i + 1 >= format.size() || allowed.find(format[i + 1]) == std::string::npos)
				return false;
			++i;
		}
		return true;
	}

	int __cdecl LuaDate(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		const char* formatText = lua.ToString(1);
		std::string format = formatText ? formatText : "%c";
		bool utc = !format.empty() && format[0] == '!';
		if (utc)
			format.erase(0, 1);
		if (format.empty() || format[0] == '*' || !ValidDateFormat(format))
		{
			lua.PushNil();
			return 1;
		}
		time_t now = lua.Type(2) == LuaType::Number ? static_cast<time_t>(lua.ToInteger(2)) : time(nullptr);
		tm parts = {};
		if ((utc ? gmtime_s(&parts, &now) : localtime_s(&parts, &now)) != 0)
		{
			lua.PushNil();
			return 1;
		}
		char buffer[256];
		size_t length = strftime(buffer, sizeof(buffer), format.c_str(), &parts);
		lua.PushString(length > 0 ? buffer : "");
		return 1;
	}

	int __cdecl LuaTime(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		lua.PushNumber(static_cast<double>(time(nullptr)));
		return 1;
	}

	int __cdecl LuaClock(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		lua.PushNumber(static_cast<double>(clock()) / CLOCKS_PER_SEC);
		return 1;
	}

	int ReturnChunk(const Lua& lua, const std::string& text, const std::string& name)
	{
		if (LoadChunk(lua, text, name) == 0)
			return 1;
		std::string message = PopMessage(lua);
		lua.PushNil();
		lua.PushString(message.c_str());
		return 2;
	}

	int __cdecl LuaLoadFile(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		const char* path = lua.ToString(1);
		std::string text;
		if (!path || !ReadWholeFile(path, text))
		{
			std::string message = std::string("cannot read ") + (path ? path : "(no file)");
			lua.PushNil();
			lua.PushString(message.c_str());
			return 2;
		}
		return ReturnChunk(lua, text, std::string("@") + path);
	}

	int __cdecl LuaLoadString(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		const char* text = lua.ToString(1);
		const char* name = lua.ToString(2);
		return ReturnChunk(lua, text ? text : "", name ? name : "=loadstring");
	}

	bool ExtenderLoaded()
	{
		for (const char* module : kExtenderModules)
		{
			if (GetModuleHandleA(module))
				return true;
		}
		return false;
	}

	bool CodeMatches()
	{
		for (const GameData::Signature& signature : Code::All)
		{
			if (!Game::CheckSignature(signature))
				return false;
		}
		return true;
	}

	void Check()
	{
		s_checked = true;
		if (Game::CurrentVersion() != Game::Version::Ultimate)
		{
			Log("Standalone: only the Ultimate Collection is supported, staying off");
			return;
		}
		if (ExtenderLoaded())
		{
			Log("Standalone: TS2 Extender is installed, staying off so mods don't load twice");
			return;
		}
		if (!CodeMatches())
		{
			Log("Standalone: the game's code does not match, staying off");
			return;
		}
		s_userDirectory = FindUserDirectory();
		Log("Standalone: on, user folder %s", s_userDirectory.c_str());
		s_enabled = true;
	}

	std::string DelegatesChunk()
	{
		std::string text = "Delegates = {}\n";
		for (int i = 0; i < kDelegateCount; ++i)
			text += std::string("Delegates.") + kDelegateNames[i] + " = " + std::to_string(i) + "\n";
		return text;
	}

	constexpr const char kLibraries[] =
		"local open, read, write, seek, close = S2UI_FileOpen, S2UI_FileRead, S2UI_FileWrite, S2UI_FileSeek, S2UI_FileClose\n"
		"local methods = {}\n"
		"function methods:read(format) return read(self.handle, format or '*l') end\n"
		"function methods:write(...)\n"
		"  for i = 1, table.getn(arg) do write(self.handle, tostring(arg[i])) end\n"
		"  return true\n"
		"end\n"
		"function methods:seek(whence, offset) return seek(self.handle, whence or 'cur', offset or 0) end\n"
		"function methods:lines() return function() return read(self.handle, '*l') end end\n"
		"function methods:flush() return true end\n"
		"function methods:close()\n"
		"  if self.handle then close(self.handle) self.handle = nil end\n"
		"  return true\n"
		"end\n"
		"io = io or {}\n"
		"io.open = io.open or function(path, mode)\n"
		"  local handle, problem = open(tostring(path), mode or 'r')\n"
		"  if not handle then return nil, problem end\n"
		"  local file = { handle = handle }\n"
		"  for name, method in pairs(methods) do file[name] = method end\n"
		"  return file\n"
		"end\n"
		"os = os or {}\n"
		"os.date = os.date or S2UI_Date\n"
		"os.time = os.time or S2UI_Time\n"
		"os.clock = os.clock or S2UI_Clock\n"
		"loadfile = loadfile or S2UI_LoadFile\n"
		"loadstring = loadstring or S2UI_LoadString\n"
		"dofile = dofile or function(path)\n"
		"  local chunk, problem = S2UI_LoadFile(path)\n"
		"  if not chunk then error(problem, 2) end\n"
		"  return chunk()\n"
		"end\n";

	void LoadMods(const Lua& lua)
	{
		std::string list = LuaFilesIn(s_userDirectory + "\\Lua");
		int loaded = 0;
		int failed = 0;
		size_t start = 0;
		while (start < list.size())
		{
			size_t end = list.find('\n', start);
			if (end == std::string::npos)
				end = list.size();
			std::string path = list.substr(start, end - start);
			start = end + 1;
			if (path.empty() || IsExtenderFile(path))
				continue;
			std::string text;
			if (!ReadWholeFile(path, text))
			{
				Log("Standalone: could not read %s", path.c_str());
				++failed;
				continue;
			}
			if (RunChunk(lua, text, path))
				++loaded;
			else
				++failed;
		}
		Log("Standalone: loaded %d Lua files, %d failed, %zu cheats", loaded, failed, s_cheats.size());
		RegisterPendingCheats();
	}

	void ForgetState()
	{
		for (std::vector<Callback>& list : s_callbacks)
			list.clear();
		s_failedCallbacks.clear();
		s_cheats.clear();
	}
}

bool StandaloneEnabled()
{
	return s_enabled;
}

void StandaloneSetup(const Lua& lua, int setup)
{
	if (!s_checked)
		Check();
	if (!s_enabled)
		return;

	Log("Standalone: Lua setup %d on thread %lu, state %p", setup, GetCurrentThreadId(), StateOf(lua));
	if (s_state)
		Log("Standalone: the mods are already loaded in state %p, this state gets the functions only", s_state);
	s_setups.push_back(lua);

	lua.Register(&LuaGetUserDirectory, "GetUserDirectory");
	lua.Register(&LuaAddGameCallback, "AddGameCallback");
	lua.Register(&LuaRemoveGameCallback, "RemoveGameCallback");
	lua.Register(&LuaRegisterCheat, "RegisterCheat");
	lua.Register(&LuaGetKey, "KBM_GetKey");
	lua.Register(&LuaFileOpen, "S2UI_FileOpen");
	lua.Register(&LuaFileRead, "S2UI_FileRead");
	lua.Register(&LuaFileWrite, "S2UI_FileWrite");
	lua.Register(&LuaFileSeek, "S2UI_FileSeek");
	lua.Register(&LuaFileClose, "S2UI_FileClose");
	lua.Register(&LuaLoadFile, "S2UI_LoadFile");
	lua.Register(&LuaLoadString, "S2UI_LoadString");
	lua.Register(&LuaDate, "S2UI_Date");
	lua.Register(&LuaTime, "S2UI_Time");
	lua.Register(&LuaClock, "S2UI_Clock");
	RunChunk(lua, DelegatesChunk(), "Sims2UIFramework standalone delegates");
	RunChunk(lua, kLibraries, "Sims2UIFramework standalone libraries");

	if (!s_timer)
	{
		s_timer = SetTimer(nullptr, 0, kTickMilliseconds, &OnTick);
		if (!s_timer)
			Log("Standalone: could not start the frame timer (error %lu)", GetLastError());
	}
}

#else

bool StandaloneEnabled()
{
	return false;
}

void StandaloneSetup(const Lua&, int)
{
}

#endif
