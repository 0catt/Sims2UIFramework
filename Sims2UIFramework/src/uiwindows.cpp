#include "uiwindows.h"
#include "version.h"
#include "controls.h"
#include "gamedata.h"
#include "gamewindows.h"
#include "layouts.h"
#include "game.h"
#include "log.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
#include <windows.h>
#include <vector>

namespace
{
	struct Notification
	{
		uint32_t type;
		uint32_t code;
		uint32_t control;
		int32_t value;
	};

	constexpr long kScaleSampleDistance = 40;
	constexpr uint32_t kAddedFrame = 0x52A1FFFF;

	struct ScrollArea
	{
		uint32_t control = 0;
		int32_t area[4] = {};
		int step = 1;
	};

	struct AddedDialog
	{
		void* dialog = nullptr;
		std::vector<uint32_t> controls;
	};

	struct Window
	{
		std::vector<ScrollArea> scrollAreas;
		std::vector<AddedDialog> addedDialogs;
		std::vector<uint32_t> removedControls;
		std::vector<uint32_t> pendingRemoval;
		int32_t mouseX = 0;
		int32_t mouseY = 0;
		POINT mouseCursor = {};
		bool mouseAnchored = false;
		int32_t anchorX = 0;
		int32_t anchorY = 0;
		POINT anchorCursor = {};
		double scaleX = 1.0;
		double scaleY = 1.0;
		int number = 0;
		void* dialog = nullptr;
		void* window = nullptr;
		Lua lua{ nullptr };
		int handler = 0;
		bool modal = false;
		bool panel = false;
		bool closeRequested = false;
	};

	void* s_vtable[GameData::Template::VtableSlots + 1] = {};
	std::vector<Window*> s_windows;
	std::vector<Window*> s_closedPanels;
	uint32_t s_loadingLayout = 0;
	int s_nextNumber = 1;
	Window* s_hoverWindow = nullptr;
	WNDPROC s_gameProc = nullptr;
	HWND s_gameWindow = nullptr;
	bool s_gameUnicode = false;
	int s_wheelRest = 0;

	Window* FindByDialog(void* dialog)
	{
		for (Window* window : s_windows)
		{
			if (window->dialog == dialog)
				return window;
			for (const AddedDialog& added : window->addedDialogs)
			{
				if (added.dialog == dialog)
					return window;
			}
		}
		return nullptr;
	}

	Window* FindByNumber(int number)
	{
		for (Window* window : s_windows)
		{
			if (window->number == number)
				return window;
		}
		return nullptr;
	}

	void Dispatch(Window& window, const char* event, uint32_t control, int32_t value, uint32_t code)
	{
		const Lua& lua = window.lua;
		lua.PushRef(window.handler);
		lua.PushNumber(window.number);
		lua.PushString(event);
		lua.PushNumber(static_cast<double>(control));
		lua.PushNumber(static_cast<double>(value));
		lua.PushNumber(static_cast<double>(code));
		lua.Call(5, 0);
	}

#ifdef _DEBUG
	bool KnownCode(uint32_t code)
	{
		switch (code)
		{
		case GameData::Notification::ButtonClick:
		case GameData::Notification::ButtonCheck:
		case GameData::Notification::ButtonPress:
		case GameData::Notification::ButtonHover:
		case GameData::Notification::ListSelect:
		case GameData::Notification::ListOther:
		case GameData::Notification::SliderChange:
		case GameData::Notification::SliderRelease:
			return true;
		default:
			return false;
		}
	}
#endif

	const char* EventName(uint32_t code)
	{
		switch (code)
		{
		case GameData::Notification::ButtonClick:
			return "click";
		case GameData::Notification::ButtonCheck:
			return "check";
		case GameData::Notification::ButtonPress:
			return "press";
		case GameData::Notification::ButtonHover:
			return "hover";
		case GameData::Notification::SliderRelease:
			return "release";
		case GameData::Notification::ListSelect:
		case GameData::Notification::ComboSelect:
		case GameData::Notification::OptionSelect:
			return "select";
		case GameData::Notification::SliderChange:
		case GameData::Notification::ScrollChange:
			return "change";
		case GameData::Notification::ScrollRelease:
			return "scrollend";
		default:
			return "notify";
		}
	}

	void ReleaseDialog(void* dialog, void* shown)
	{
		const bool attached = Game::IsWindowAttached(shown);
		uint32_t left = Game::CallVirtual<uint32_t>(dialog, GameData::Interface::ReleaseSlot);
		if (left == 1 && !attached)
			Game::CallVirtual<uint32_t>(dialog, GameData::Interface::ReleaseSlot);
	}

	void ReleaseAddedDialogs(Window& window)
	{
		for (const AddedDialog& added : window.addedDialogs)
			ReleaseDialog(added.dialog, Game::DialogWindow(added.dialog));
		window.addedDialogs.clear();
	}

	void DestroyClosedPanels()
	{
		for (Window* window : s_closedPanels)
		{
			Game::RemoveFromParent(window->window);
			ReleaseDialog(window->dialog, window->window);
			ReleaseAddedDialogs(*window);
			delete window;
		}
		s_closedPanels.clear();
	}

	void ClosePanel(Window& window)
	{
		if (window.closeRequested)
			return;
		window.closeRequested = true;
		Game::SetWindowVisible(window.window, false);
		Dispatch(window, "close", 0, 0, 0);
		window.lua.Unref(window.handler);
		std::erase(s_windows, &window);
		if (s_hoverWindow == &window)
			s_hoverWindow = nullptr;
		s_closedPanels.push_back(&window);
	}

	void RequestClose(Window& window)
	{
		if (window.panel)
		{
			ClosePanel(window);
			return;
		}
		window.closeRequested = true;
		if (window.modal)
			Game::BaseDialogButton(window.dialog, GameData::Dialog::CloseButton);
	}

	uint32_t __fastcall LayoutId(void*, void*)
	{
		return s_loadingLayout;
	}

	bool __fastcall OnNotification(void* dialog, void*, void*, Notification* message)
	{
		Window* window = FindByDialog(dialog);
		if (!window || !message)
			return false;

#ifdef _DEBUG
		if (!KnownCode(message->code))
			Log("Window %d unknown notification code %08X control %08X value %d", window->number, message->code,
				message->control, message->value);
#endif

		int value = message->value;
		if (message->code == GameData::Notification::SliderChange || message->code == GameData::Notification::SliderRelease)
			value = SliderValue(window->window, message->control, value);
		Dispatch(*window, EventName(message->code), message->control, value, message->code);

		if (message->code == GameData::Notification::ButtonClick && message->control == GameData::Dialog::CloseButton && !window->closeRequested)
			RequestClose(*window);
		return true;
	}

	bool IsOpen(const Window* window)
	{
		return window && std::find(s_windows.begin(), s_windows.end(), window) != s_windows.end() &&
			!window->closeRequested;
	}

	bool StepScroll(Window& window, const ScrollArea& target, int notches)
	{
		void* scroll = Game::GetChild(window.window, target.control, GameData::Scrollbar::Interface);
		if (!scroll)
			return false;
		bool moved = false;
		if (Game::SlotIs(scroll, GameData::Scrollbar::GetValue.slot, GameData::Scrollbar::GetValue.rva) &&
			Game::SlotIs(scroll, GameData::Scrollbar::SetValue.slot, GameData::Scrollbar::SetValue.rva))
		{
			const int before = Game::CallVirtual<int>(scroll, GameData::Scrollbar::GetValue.slot);
			Game::CallVirtual<bool>(scroll, GameData::Scrollbar::SetValue.slot, before - notches * target.step, false);
			const int after = Game::CallVirtual<int>(scroll, GameData::Scrollbar::GetValue.slot);
			moved = after != before;
			if (moved)
			{
				const uint32_t control = target.control;
				Game::Release(scroll);
				Dispatch(window, "change", control, after, GameData::Notification::ScrollChange);
				if (IsOpen(&window))
					Dispatch(window, "scrollend", control, after, GameData::Notification::ScrollRelease);
				return true;
			}
		}
		Game::Release(scroll);
		return true;
	}

	bool HandleWheel(int delta)
	{
		Window* window = s_hoverWindow;
		if (!IsOpen(window) || window->scrollAreas.empty())
			return false;
		POINT cursor = {};
		if (!GetCursorPos(&cursor))
			return false;
		const int32_t x = window->mouseX + static_cast<int32_t>((cursor.x - window->mouseCursor.x) * window->scaleX);
		const int32_t y = window->mouseY + static_cast<int32_t>((cursor.y - window->mouseCursor.y) * window->scaleY);
		for (const ScrollArea& area : window->scrollAreas)
		{
			if (x < area.area[0] || x >= area.area[2] || y < area.area[1] || y >= area.area[3])
				continue;
			const ScrollArea target = area;
			s_wheelRest += delta;
			const int notches = s_wheelRest / WHEEL_DELTA;
			s_wheelRest -= notches * WHEEL_DELTA;
			if (notches != 0)
				StepScroll(*window, target, notches);
			return true;
		}
		return false;
	}

	LRESULT CALLBACK WheelProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
	{
		if (message == WM_MOUSEWHEEL && HandleWheel(GET_WHEEL_DELTA_WPARAM(wparam)))
			return 0;
		return s_gameUnicode ? CallWindowProcW(s_gameProc, hwnd, message, wparam, lparam)
			: CallWindowProcA(s_gameProc, hwnd, message, wparam, lparam);
	}

	void InstallWheelHook()
	{
		if (s_gameProc && IsWindow(s_gameWindow))
			return;
		s_gameProc = nullptr;
		s_gameWindow = nullptr;
		HWND hwnd = GetActiveWindow();
		if (!hwnd)
			return;
		s_gameUnicode = IsWindowUnicode(hwnd) != FALSE;
		LONG_PTR previous = s_gameUnicode
			? SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&WheelProc))
			: SetWindowLongPtrA(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&WheelProc));
		if (!previous)
			return;
		s_gameProc = reinterpret_cast<WNDPROC>(previous);
		s_gameWindow = hwnd;
		Log("Mouse wheel hook installed");
	}

	void NoteMouse(void* dialog, const Notification* message)
	{
		Window* window = FindByDialog(dialog);
		if (!window)
			return;
		const int32_t mouseX = static_cast<int32_t>(message->code);
		const int32_t mouseY = static_cast<int32_t>(message->control);
		window->mouseX = mouseX;
		window->mouseY = mouseY;
		GetCursorPos(&window->mouseCursor);
		if (!window->mouseAnchored)
		{
			window->mouseAnchored = true;
			window->anchorX = window->mouseX;
			window->anchorY = window->mouseY;
			window->anchorCursor = window->mouseCursor;
		}
		const long movedX = window->mouseCursor.x - window->anchorCursor.x;
		const long movedY = window->mouseCursor.y - window->anchorCursor.y;
		if (std::abs(movedX) >= kScaleSampleDistance && window->mouseX != window->anchorX)
			window->scaleX = static_cast<double>(window->mouseX - window->anchorX) / movedX;
		if (std::abs(movedY) >= kScaleSampleDistance && window->mouseY != window->anchorY)
			window->scaleY = static_cast<double>(window->mouseY - window->anchorY) / movedY;
		if (s_hoverWindow != window)
			s_wheelRest = 0;
		s_hoverWindow = window;
		if (!window->scrollAreas.empty())
			InstallWheelHook();
	}

	int __cdecl LuaScrollArea(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		uint32_t control = 0;
		if (!window || !lua.ToUnsigned(2, control))
			return ReturnError(lua, "S2UI_ScrollArea needs a window, a control id, an area and a step");
		ScrollArea target;
		target.control = control;
		for (int index = 0; index < 4; ++index)
			target.area[index] = lua.ToInteger(3 + index);
		target.step = lua.ToInteger(7) > 0 ? lua.ToInteger(7) : 1;
		std::erase_if(window->scrollAreas, [control](const ScrollArea& old) { return old.control == control; });
		window->scrollAreas.push_back(target);
		lua.PushBoolean(true);
		return 1;
	}

	using DoMessageFn = bool(__thiscall*)(void*, void*, Notification*);
	DoMessageFn s_baseDoMessage = nullptr;

	bool __fastcall OnMessage(void* dialog, void*, void* source, Notification* message)
	{
		if (message && message->type == GameData::Notification::MouseMove)
			NoteMouse(dialog, message);
		if (message && (message->type == GameData::Notification::ScrollChange ||
			message->type == GameData::Notification::ScrollRelease))
		{
			Window* window = FindByDialog(dialog);
			if (window)
			{
				const int value = ScrollValue(window->window, message->control, message->value);
				Dispatch(*window, EventName(message->type), message->control, value, message->type);
				return true;
			}
		}
		return s_baseDoMessage(dialog, source, message);
	}

	void* LoadDialog(uint32_t layout)
	{
		auto* dialog = static_cast<uint8_t*>(Game::New(GameData::Dialog::Size));
		if (!dialog)
			return nullptr;

		std::memset(dialog, 0, GameData::Dialog::Size);
		Game::BaseDialogConstruct(dialog);
		*reinterpret_cast<void**>(dialog) = s_vtable + 1;
		*reinterpret_cast<void**>(dialog + GameData::Dialog::SecondVtableOffset) = Game::TemplateDialogSecondVtable();
		*reinterpret_cast<void**>(dialog + GameData::Dialog::ParentOffset) = nullptr;
		Game::CallVirtual<uint32_t>(dialog, GameData::Interface::AddRefSlot);

		s_loadingLayout = layout;
		if (!Game::DialogLoad(dialog))
		{
			Log("Could not load layout %08X", layout);
			Game::CallVirtual<uint32_t>(dialog, GameData::Interface::ReleaseSlot);
			return nullptr;
		}
		return dialog;
	}

	void CollectChild(void* child, void* context)
	{
		Game::AddRef(child);
		static_cast<std::vector<void*>*>(context)->push_back(child);
	}

	int AddControls(Window& window, uint32_t layout)
	{
		void* dialog = LoadDialog(layout);
		if (!dialog)
			return -1;
		window.addedDialogs.push_back({ dialog, {} });
		std::vector<uint32_t>& owned = window.addedDialogs.back().controls;
		std::vector<void*> children;
		Game::ForEachChild(Game::DialogWindow(dialog), &CollectChild, &children);
		const bool framed = children.size() == 1 && Game::WindowId(children[0]) == kAddedFrame;
		if (framed)
		{
			void* frame = children[0];
			children.clear();
			Game::ForEachChild(frame, &CollectChild, &children);
			Game::Release(frame);
		}
		int added = 0;
		for (auto it = children.rbegin(); it != children.rend(); ++it)
		{
			void* child = *it;
			const uint32_t id = Game::WindowId(child);
			if (std::find(window.removedControls.begin(), window.removedControls.end(), id) != window.removedControls.end())
			{
				Log("Window %d: control %08X was removed before, calls may reach the old one", window.number, id);
				std::erase(window.removedControls, id);
			}
			Game::RemoveFromParent(child);
			if (Game::AddChildWindow(window.window, child))
			{
				++added;
				owned.push_back(id);
			}
			else
				Log("Window %d: could not add control %08X", window.number, id);
			Game::Release(child);
		}
		Log("Window %d: added %d controls%s", window.number, added, framed ? " from the frame" : "");
		return added;
	}

	int OpenPanel(const Lua& lua, uint32_t layout, int handler)
	{
		DestroyClosedPanels();
		void* root = Game::RootWindow();
		if (!root)
		{
			Log("Panel: the game has no root window");
			return 0;
		}
		void* dialog = LoadDialog(layout);
		if (!dialog)
			return 0;

		auto* window = new Window();
		window->number = s_nextNumber++;
		window->dialog = dialog;
		window->window = Game::DialogWindow(dialog);
		window->lua = lua;
		window->handler = handler;
		window->panel = true;
		s_windows.push_back(window);
		Dispatch(*window, "open", 0, 0, 0);
		if (!Game::AddChildWindow(root, window->window))
		{
			Log("Panel %d: the root window refused it", window->number);
			std::erase(s_windows, window);
			if (s_hoverWindow == window)
				s_hoverWindow = nullptr;
			Game::CallVirtual<uint32_t>(dialog, GameData::Interface::ReleaseSlot);
			delete window;
			return 0;
		}
		Game::SetWindowVisible(window->window, true);
		return window->number;
	}

	bool OpenWindow(const Lua& lua, uint32_t layout, int handler)
	{
		auto* dialog = static_cast<uint8_t*>(Game::New(GameData::Dialog::Size));
		if (!dialog)
			return false;

		std::memset(dialog, 0, GameData::Dialog::Size);
		Game::BaseDialogConstruct(dialog);
		*reinterpret_cast<void**>(dialog) = s_vtable + 1;
		*reinterpret_cast<void**>(dialog + GameData::Dialog::SecondVtableOffset) = Game::TemplateDialogSecondVtable();
		*reinterpret_cast<void**>(dialog + GameData::Dialog::ParentOffset) = nullptr;
		Game::CallVirtual<uint32_t>(dialog, GameData::Interface::AddRefSlot);

		s_loadingLayout = layout;
		bool loaded = Game::DialogLoad(dialog);
		if (!loaded)
		{
			Log("Could not load layout %08X", layout);
			Game::CallVirtual<uint32_t>(dialog, GameData::Interface::ReleaseSlot);
			return false;
		}

		auto* window = new Window();
		window->number = s_nextNumber++;
		window->dialog = dialog;
		window->window = Game::DialogWindow(dialog);
		window->lua = lua;
		window->handler = handler;
		s_windows.push_back(window);

		Dispatch(*window, "open", 0, 0, 0);
		if (!window->closeRequested)
		{
			window->modal = true;
			Game::DialogDoModal(dialog, GameData::Dialog::ModalFlags);
			window->modal = false;
		}
		Dispatch(*window, "close", 0, 0, 0);

		void* shownWindow = window->window;
		std::erase(s_windows, window);
		if (s_hoverWindow == window)
			s_hoverWindow = nullptr;
		ReleaseDialog(dialog, shownWindow);
		ReleaseAddedDialogs(*window);
		delete window;
		return true;
	}

	int __cdecl LuaOpen(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		uint32_t layout = 0;
		if (!lua.ToUnsigned(1, layout) || lua.Type(2) != LuaType::Function)
			return ReturnError(lua, "S2UI_Open needs a layout id and a handler function");

		lua.PushValue(2);
		int handler = lua.Ref();
		bool shown = OpenWindow(lua, layout, handler);
		lua.Unref(handler);

		if (!shown)
			return ReturnError(lua, "the layout could not be loaded");
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaOpenText(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		const char* text = lua.Type(1) == LuaType::String ? lua.ToString(1) : nullptr;
		if (!text || lua.Type(2) != LuaType::Function)
			return ReturnError(lua, "S2UI_OpenText needs layout text and a handler function");

		uint32_t layout = AddTextLayout(text);
		if (!layout)
			return ReturnError(lua, "the layout text could not be prepared");

		lua.PushValue(2);
		int handler = lua.Ref();
		bool shown = OpenWindow(lua, layout, handler);
		lua.Unref(handler);
		RemoveTextLayout(layout);

		if (!shown)
			return ReturnError(lua, "the game could not build the layout");
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaOpenPanel(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		const char* text = lua.Type(1) == LuaType::String ? lua.ToString(1) : nullptr;
		if (!text || lua.Type(2) != LuaType::Function)
			return ReturnError(lua, "S2UI_OpenPanel needs layout text and a handler function");

		uint32_t layout = AddTextLayout(text);
		if (!layout)
			return ReturnError(lua, "the layout text could not be prepared");

		lua.PushValue(2);
		int handler = lua.Ref();
		int number = OpenPanel(lua, layout, handler);
		RemoveTextLayout(layout);
		if (!number)
		{
			lua.Unref(handler);
			return ReturnError(lua, "the game could not build the panel");
		}
		lua.PushNumber(number);
		return 1;
	}

	int __cdecl LuaGetArea(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		int32_t area[4] = {};
		if (!window || !Game::GetScreenArea(window->window, area))
			return ReturnError(lua, "no such window");
		for (int32_t value : area)
			lua.PushNumber(value);
		return 4;
	}

	int __cdecl LuaSetArea(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		if (!window)
			return ReturnError(lua, "no such window");
		int32_t area[4] = { lua.ToInteger(2), lua.ToInteger(3), lua.ToInteger(4), lua.ToInteger(5) };
		Game::SetScreenArea(window->window, area);
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaLayerBelow(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		if (!window || !window->panel)
			return ReturnError(lua, "no such panel");
		uint32_t id = 0;
		if (!lua.ToUnsigned(2, id))
			return ReturnError(lua, "not a window id");
		bool shown = false;
		void* other = FindGameWindow(id, shown);
		if (!other)
			return ReturnError(lua, "the game has no such window");
		if (!Game::LayerBelow(window->window, other))
			return ReturnError(lua, "could not move the panel below that window");
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaLayerUnder(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		if (!window || !window->panel)
			return ReturnError(lua, "no such panel");
		int32_t area[4] = { lua.ToInteger(2), lua.ToInteger(3), lua.ToInteger(4), lua.ToInteger(5) };
		if (!Game::LayerUnderArea(window->window, area))
			return ReturnError(lua, "could not move the panel under that area");
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaReattachPanel(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		if (!window || !window->panel)
			return ReturnError(lua, "no such panel");
		if (!Game::AttachToRoot(window->window))
			return ReturnError(lua, "could not attach the panel to the game's root window");
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaRaisePanel(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		if (!window || !window->panel)
			return ReturnError(lua, "no such panel");
		if (!Game::RaiseToTop(window->window))
			return ReturnError(lua, "could not move the panel to the top");
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaShowPanel(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		if (!window || !window->panel)
			return ReturnError(lua, "no such panel");
		Game::SetWindowVisible(window->window, lua.ToBoolean(2));
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaClose(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		if (!window)
			return ReturnError(lua, "no such window");
		RequestClose(*window);
		lua.PushBoolean(true);
		return 1;
	}

	int __cdecl LuaSetText(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		uint32_t control = 0;
		void* window = WindowArgument(lua, 1, 2, control);
		const char* text = lua.Type(3) == LuaType::Nil ? "" : lua.ToString(3);
		if (!window || !text)
			return ReturnError(lua, "S2UI_SetText needs a window, a control id and a text");
		lua.PushBoolean(Game::SetChildText(window, control, text));
		return 1;
	}

	int __cdecl LuaSetTip(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		uint32_t control = 0;
		void* window = WindowArgument(lua, 1, 2, control);
		const char* text = lua.Type(3) == LuaType::Nil ? "" : lua.ToString(3);
		if (!window || !text)
			return ReturnError(lua, "S2UI_SetTip needs a window, a control id and a text");
		lua.PushBoolean(Game::SetChildTip(window, control, text));
		return 1;
	}

	int __cdecl LuaSetVisible(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		uint32_t control = 0;
		void* window = WindowArgument(lua, 1, 2, control);
		if (!window)
			return ReturnError(lua, "S2UI_SetVisible needs a window and a control id");
		lua.PushBoolean(Game::SetChildVisible(window, control, lua.ToBoolean(3)));
		return 1;
	}

	int __cdecl LuaSetControlArea(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		uint32_t control = 0;
		void* window = WindowArgument(lua, 1, 2, control);
		if (!window)
			return ReturnError(lua, "S2UI_SetControlArea needs a window, a control id and an area");
		int32_t area[4] = { lua.ToInteger(3), lua.ToInteger(4), lua.ToInteger(5), lua.ToInteger(6) };
		lua.PushBoolean(Game::SetChildArea(window, control, area));
		return 1;
	}

	int __cdecl LuaAddControls(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		const char* text = lua.Type(2) == LuaType::String ? lua.ToString(2) : nullptr;
		if (!IsOpen(window) || !text)
			return ReturnError(lua, "S2UI_AddControls needs an open window and layout text");

		uint32_t layout = AddTextLayout(text);
		if (!layout)
			return ReturnError(lua, "the layout text could not be prepared");
		int added = AddControls(*window, layout);
		RemoveTextLayout(layout);
		if (added < 0)
			return ReturnError(lua, "the game could not build the controls");
		lua.PushNumber(added);
		return 1;
	}

	int __cdecl LuaRemoveControl(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		Window* window = FindByNumber(lua.ToInteger(1));
		uint32_t control = 0;
		if (!IsOpen(window) || !lua.ToUnsigned(2, control))
			return ReturnError(lua, "S2UI_RemoveControl needs an open window and a control id");
		if (std::find(window->removedControls.begin(), window->removedControls.end(), control) != window->removedControls.end())
		{
			lua.PushBoolean(false);
			return 1;
		}
		bool hidden = Game::SetChildVisible(window->window, control, false);
		if (hidden)
		{
			window->removedControls.push_back(control);
			window->pendingRemoval.push_back(control);
		}
		lua.PushBoolean(hidden);
		return 1;
	}

	void FreeRemoved(Window& window)
	{
		int removed = 0;
		for (uint32_t control : window.pendingRemoval)
		{
			void* child = Game::GetChild(window.window, control, GameData::Window::Interface);
			if (!child)
				continue;
			Game::RemoveFromParent(child);
			Game::Release(child);
			std::erase(window.removedControls, control);
			for (AddedDialog& added : window.addedDialogs)
				std::erase(added.controls, control);
			++removed;
		}
		window.pendingRemoval.clear();

		int released = 0;
		for (auto it = window.addedDialogs.begin(); it != window.addedDialogs.end();)
		{
			if (it->controls.empty())
			{
				ReleaseDialog(it->dialog, Game::DialogWindow(it->dialog));
				it = window.addedDialogs.erase(it);
				++released;
			}
			else
				++it;
		}
		Log("Window %d: removed %d controls, freed %d added dialogs", window.number, removed, released);
	}

	int __cdecl LuaFlushRemoved(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		if ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON) | GetAsyncKeyState(VK_MBUTTON)) & 0x8000)
			return 0;
		for (Window* window : s_windows)
		{
			if (!window->closeRequested && !window->pendingRemoval.empty())
				FreeRemoved(*window);
		}
		return 0;
	}

	int __cdecl LuaVersion(void* state)
	{
		Lua lua = Lua::FromState(state);
		if (!lua.Valid())
			return 0;
		lua.PushString(kFrameworkVersion);
		return 1;
	}
}

void WindowsInit()
{
	void* const* templateVtable = Game::TemplateDialogVtable();
	std::memcpy(s_vtable, templateVtable - 1, sizeof(s_vtable));

	void** vtable = s_vtable + 1;
	vtable[GameData::Template::Attach.slot] = Game::BaseDialogAttach();
	vtable[GameData::Template::LayoutId.slot] = reinterpret_cast<void*>(&LayoutId);
	vtable[GameData::Template::OnNotification.slot] = reinterpret_cast<void*>(&OnNotification);
	s_baseDoMessage = reinterpret_cast<DoMessageFn>(vtable[GameData::Template::DoMessageSlot]);
	vtable[GameData::Template::DoMessageSlot] = reinterpret_cast<void*>(&OnMessage);

	InstallLayoutHook();
}

void RegisterWindowFunctions(const Lua& lua)
{
	lua.Register(&LuaVersion, "S2UI_Version");
	lua.Register(&LuaOpen, "S2UI_Open");
	lua.Register(&LuaOpenText, "S2UI_OpenText");
	lua.Register(&LuaClose, "S2UI_Close");
	lua.Register(&LuaOpenPanel, "S2UI_OpenPanel");
	lua.Register(&LuaShowPanel, "S2UI_ShowPanel");
	lua.Register(&LuaLayerBelow, "S2UI_PlaceBelow");
	lua.Register(&LuaLayerUnder, "S2UI_PlaceUnder");
	lua.Register(&LuaRaisePanel, "S2UI_RaisePanel");
	lua.Register(&LuaReattachPanel, "S2UI_ReattachPanel");
	lua.Register(&LuaGetArea, "S2UI_GetArea");
	lua.Register(&LuaSetArea, "S2UI_SetArea");
	lua.Register(&LuaSetControlArea, "S2UI_SetControlArea");
	lua.Register(&LuaScrollArea, "S2UI_ScrollArea");
	lua.Register(&LuaSetText, "S2UI_SetText");
	lua.Register(&LuaSetTip, "S2UI_SetTip");
	lua.Register(&LuaSetVisible, "S2UI_SetVisible");
	lua.Register(&LuaAddControls, "S2UI_AddControls");
	lua.Register(&LuaRemoveControl, "S2UI_RemoveControl");
	lua.Register(&LuaFlushRemoved, "S2UI_FlushRemoved");
}

void* WindowArgument(const Lua& lua, int windowIndex, int controlIndex, uint32_t& controlId)
{
	Window* window = FindByNumber(lua.ToInteger(windowIndex));
	if (!window || !lua.ToUnsigned(controlIndex, controlId))
		return nullptr;
	if (std::find(window->removedControls.begin(), window->removedControls.end(), controlId) != window->removedControls.end())
		return nullptr;
	return window->window;
}
