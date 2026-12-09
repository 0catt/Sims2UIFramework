#include "uiwindows.h"
#include "version.h"
#include "controls.h"
#include "gamedata.h"
#include "gamewindows.h"
#include "layouts.h"
#include "game.h"
#include "log.h"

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

    struct Window
    {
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

    Window* FindByDialog(void* dialog)
    {
        for (Window* window : s_windows)
        {
            if (window->dialog == dialog)
                return window;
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
            return "change";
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

    void DestroyClosedPanels()
    {
        for (Window* window : s_closedPanels)
        {
            Game::RemoveFromParent(window->window);
            ReleaseDialog(window->dialog, window->window);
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
        delete window;
        ReleaseDialog(dialog, shownWindow);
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
    lua.Register(&LuaSetText, "S2UI_SetText");
    lua.Register(&LuaSetVisible, "S2UI_SetVisible");
}

void* WindowArgument(const Lua& lua, int windowIndex, int controlIndex, uint32_t& controlId)
{
    Window* window = FindByNumber(lua.ToInteger(windowIndex));
    if (!window || !lua.ToUnsigned(controlIndex, controlId))
        return nullptr;
    return window->window;
}
