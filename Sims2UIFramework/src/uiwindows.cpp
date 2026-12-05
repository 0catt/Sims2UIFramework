#include "uiwindows.h"
#include "controls.h"
#include "layouts.h"
#include "game.h"
#include "log.h"

#include <cstring>
#include <vector>

namespace
{
    constexpr size_t kDialogSize = 0x1C;
    constexpr size_t kSecondVtableOffset = 0x14;
    constexpr size_t kParentOffset = 0x18;
    constexpr int kVtableSlots = 31;
    constexpr int kSlotAddRef = 1;
    constexpr int kSlotRelease = 2;
    constexpr int kSlotAttach = 6;
    constexpr int kSlotNotification = 13;
    constexpr int kSlotLayoutId = 25;
    constexpr uint32_t kModalFlags = 0x100;
    constexpr uint32_t kCloseButton = 0x22222222;

    constexpr uint32_t kCodeButtonClick = 0x287259F6;
    constexpr uint32_t kCodeButtonCheck = 0x287259F7;
    constexpr uint32_t kCodeButtonPress = 0x287259F8;
    constexpr uint32_t kCodeButtonHover = 0x287259F9;
    constexpr uint32_t kCodeSliderRelease = 0x887113A4;
    constexpr uint32_t kCodeListSelect = 0x08710E0F;
    constexpr uint32_t kCodeListOther = 0x08710E10;
    constexpr uint32_t kCodeComboSelect = 0xE8711255;
    constexpr uint32_t kCodeOptionSelect = 0x88710F1C;
    constexpr uint32_t kCodeSliderChange = 0x887113A3;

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
        bool closeRequested = false;
    };

    void* s_vtable[kVtableSlots + 1] = {};
    std::vector<Window*> s_windows;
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

    bool KnownCode(uint32_t code)
    {
        switch (code)
        {
        case kCodeButtonClick:
        case kCodeButtonCheck:
        case kCodeButtonPress:
        case kCodeButtonHover:
        case kCodeListSelect:
        case kCodeListOther:
        case kCodeSliderChange:
        case kCodeSliderRelease:
            return true;
        default:
            return false;
        }
    }

    const char* EventName(uint32_t code)
    {
        switch (code)
        {
        case kCodeButtonClick:
            return "click";
        case kCodeButtonCheck:
            return "check";
        case kCodeButtonPress:
            return "press";
        case kCodeButtonHover:
            return "hover";
        case kCodeSliderRelease:
            return "release";
        case kCodeListSelect:
        case kCodeComboSelect:
        case kCodeOptionSelect:
            return "select";
        case kCodeSliderChange:
            return "change";
        default:
            return "notify";
        }
    }

    void RequestClose(Window& window)
    {
        window.closeRequested = true;
        if (window.modal)
            Game::BaseDialogButton(window.dialog, kCloseButton);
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

        if (!KnownCode(message->code))
            Log("Window %d unknown notification code %08X control %08X value %d", window->number, message->code,
                message->control, message->value);

        int value = message->value;
        if (message->code == kCodeSliderChange || message->code == kCodeSliderRelease)
            value = SliderValue(window->window, message->control, value);
        Dispatch(*window, EventName(message->code), message->control, value, message->code);

        if (message->code == kCodeButtonClick && message->control == kCloseButton && !window->closeRequested)
            RequestClose(*window);
        return true;
    }

    bool ShowWindow(const Lua& lua, uint32_t layout, int handler)
    {
        auto* dialog = static_cast<uint8_t*>(Game::New(kDialogSize));
        if (!dialog)
            return false;

        std::memset(dialog, 0, kDialogSize);
        Game::BaseDialogConstruct(dialog);
        *reinterpret_cast<void**>(dialog) = s_vtable + 1;
        *reinterpret_cast<void**>(dialog + kSecondVtableOffset) = Game::TemplateDialogSecondVtable();
        *reinterpret_cast<void**>(dialog + kParentOffset) = nullptr;
        Game::CallVirtual<uint32_t>(dialog, kSlotAddRef);

        s_loadingLayout = layout;
        bool loaded = Game::DialogLoad(dialog);
        if (!loaded)
        {
            Log("Could not load layout %08X (is its package in Downloads?)", layout);
            Game::CallVirtual<uint32_t>(dialog, kSlotRelease);
            return false;
        }

        auto* window = new Window();
        window->number = s_nextNumber++;
        window->dialog = dialog;
        window->window = Game::DialogWindow(dialog);
        window->lua = lua;
        window->handler = handler;
        s_windows.push_back(window);
        Log("Window %d opened with layout %08X", window->number, layout);

        Dispatch(*window, "open", 0, 0, 0);
        if (!window->closeRequested)
        {
            window->modal = true;
            Game::DialogDoModal(dialog, kModalFlags);
            window->modal = false;
        }
        Dispatch(*window, "close", 0, 0, 0);
        Log("Window %d closed", window->number);

        std::erase(s_windows, window);
        delete window;
        Game::CallVirtual<uint32_t>(dialog, kSlotRelease);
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
        bool shown = ShowWindow(lua, layout, handler);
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
        bool shown = ShowWindow(lua, layout, handler);
        lua.Unref(handler);
        RemoveTextLayout(layout);

        if (!shown)
            return ReturnError(lua, "the game could not build the layout");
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

    int __cdecl LuaVersion(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        lua.PushString("0.1.0");
        return 1;
    }
}

void WindowsInit()
{
    void* const* templateVtable = Game::TemplateDialogVtable();
    std::memcpy(s_vtable, templateVtable - 1, sizeof(s_vtable));

    void** vtable = s_vtable + 1;
    vtable[kSlotAttach] = Game::BaseDialogAttach();
    vtable[kSlotLayoutId] = reinterpret_cast<void*>(&LayoutId);
    vtable[kSlotNotification] = reinterpret_cast<void*>(&OnNotification);

    InstallLayoutHook();
}

void RegisterWindowFunctions(const Lua& lua)
{
    lua.Register(&LuaVersion, "S2UI_Version");
    lua.Register(&LuaOpen, "S2UI_Open");
    lua.Register(&LuaOpenText, "S2UI_OpenText");
    lua.Register(&LuaClose, "S2UI_Close");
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

int ReturnError(const Lua& lua, const char* message)
{
    Log("Lua call failed: %s", message);
    lua.PushNil();
    lua.PushString(message);
    return 2;
}
