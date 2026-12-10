#include "controls.h"
#include "game.h"
#include "gamedata.h"
#include "log.h"
#include "uiwindows.h"

namespace
{
    using namespace GameData;


    class Control
    {
    public:
        Control(const Lua& lua, uint32_t interfaceId, const char* kind)
        {
            uint32_t controlId = 0;
            void* window = WindowArgument(lua, 1, 2, controlId);
            if (!window)
                return;
            m_object = Game::GetChild(window, controlId, interfaceId);
            if (!m_object)
                Log("%s %08X not found", kind, controlId);
            m_id = controlId;
            m_kind = kind;
        }

        ~Control()
        {
            Game::Release(m_object);
        }

        Control(const Control&) = delete;
        Control& operator=(const Control&) = delete;

        bool Has(const GameData::Method& method) const
        {
            if (!m_object)
                return false;
            if (Game::SlotIs(m_object, method.slot, method.rva))
                return true;
            Log("%s %08X does not have the expected method at slot %d", m_kind, m_id, method.slot);
            return false;
        }

        void* Object() const { return m_object; }

    private:
        void* m_object = nullptr;
        uint32_t m_id = 0;
        const char* m_kind = "";
    };

    int __cdecl LuaGetChecked(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control button(lua, Button::Interface, "Button");
        if (!button.Has(Button::IsChecked))
            return ReturnError(lua, "S2UI_GetChecked: not a button");
        lua.PushBoolean(Game::CallVirtual<bool>(button.Object(), Button::IsChecked.slot));
        return 1;
    }

    int __cdecl LuaSetChecked(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control button(lua, Button::Interface, "Button");
        if (!button.Has(Button::SetChecked))
            return ReturnError(lua, "S2UI_SetChecked: not a button");
        Game::CallVirtual<uint32_t>(button.Object(), Button::SetChecked.slot, lua.ToBoolean(3));
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaListClear(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, List::Interface, "List");
        if (!list.Has(List::RemoveAll))
            return ReturnError(lua, "S2UI_ListClear: not a list");
        Game::CallVirtual<uint32_t>(list.Object(), List::RemoveAll.slot);
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaListAdd(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, List::Interface, "List");
        const char* text = lua.ToString(3);
        if (!list.Has(List::Insert) || !text)
            return ReturnError(lua, "S2UI_ListAdd needs a list and a text");
        void* item = Game::MakeString(text);
        if (!item)
            return ReturnError(lua, "S2UI_ListAdd: out of memory");
        bool added = Game::CallVirtual<bool>(list.Object(), List::Insert.slot, item, GameData::List::Append, 0u);
        Game::ReleaseString(item);
        lua.PushBoolean(added);
        return 1;
    }

    int __cdecl LuaListGetSelected(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, List::Interface, "List");
        if (!list.Has(List::GetSelection))
            return ReturnError(lua, "S2UI_ListGetSelected: not a list");
        lua.PushNumber(Game::CallVirtual<int>(list.Object(), List::GetSelection.slot));
        return 1;
    }

    int __cdecl LuaListSetSelected(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, List::Interface, "List");
        if (!list.Has(List::SetSelection))
            return ReturnError(lua, "S2UI_ListSetSelected: not a list");
        Game::CallVirtual<bool>(list.Object(), List::SetSelection.slot, lua.ToInteger(3), false);
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaListCount(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, List::Interface, "List");
        if (!list.Has(List::Count))
            return ReturnError(lua, "S2UI_ListCount: not a list");
        lua.PushNumber(Game::CallVirtual<int>(list.Object(), List::Count.slot));
        return 1;
    }

    void* FindScrollbar(const Lua& lua, uint32_t& controlId)
    {
        void* window = WindowArgument(lua, 1, 2, controlId);
        if (!window)
            return nullptr;
        void* scroll = Game::GetChild(window, controlId, Scrollbar::Interface);
        if (scroll && !Game::SlotIs(scroll, Scrollbar::GetValue.slot, Scrollbar::GetValue.rva))
        {
            Log("Scroll bar %08X does not have the expected methods", controlId);
            Game::Release(scroll);
            return nullptr;
        }
        return scroll;
    }

    bool SetScrollNotify(void* window, uint32_t controlId)
    {
        void* child = Game::GetChild(window, controlId, Window::Interface);
        if (!child)
            return false;
        bool ok = Game::SlotIs(child, Window::SetFlag.slot, Window::SetFlag.rva);
        if (ok)
            Game::CallVirtual<uint32_t>(child, Window::SetFlag.slot, Scrollbar::FlagNotify, true);
        Game::Release(child);
        return ok;
    }

    int __cdecl LuaScrollSetup(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        uint32_t controlId = 0;
        void* scroll = FindScrollbar(lua, controlId);
        if (!scroll)
            return ReturnError(lua, "S2UI_ScrollSetup: not a scroll bar");
        const int maximum = lua.ToInteger(3);
        const int visible = lua.ToInteger(4);
        const int value = lua.ToInteger(5);
        Game::CallVirtual<bool>(scroll, Scrollbar::SetMin.slot, 0, false);
        Game::CallVirtual<bool>(scroll, Scrollbar::SetMax.slot, maximum, false);
        Game::CallVirtual<bool>(scroll, Scrollbar::SetVisibleRange.slot, visible, false);
        Game::CallVirtual<bool>(scroll, Scrollbar::SetValue.slot, value, false);
        Game::Release(scroll);
        uint32_t ignored = 0;
        void* window = WindowArgument(lua, 1, 2, ignored);
        lua.PushBoolean(window && SetScrollNotify(window, controlId));
        return 1;
    }

    int __cdecl LuaGetValue(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        uint32_t scrollId = 0;
        if (void* scroll = FindScrollbar(lua, scrollId))
        {
            lua.PushNumber(Game::CallVirtual<int>(scroll, Scrollbar::GetValue.slot));
            Game::Release(scroll);
            return 1;
        }
        Control slider(lua, Slider::Interface, "Slider");
        if (!slider.Has(Slider::GetValue))
            return ReturnError(lua, "S2UI_GetValue: not a slider");
        lua.PushNumber(Game::CallVirtual<int>(slider.Object(), Slider::GetValue.slot));
        return 1;
    }

    int __cdecl LuaSetValue(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        uint32_t scrollId = 0;
        if (void* scroll = FindScrollbar(lua, scrollId))
        {
            Game::CallVirtual<bool>(scroll, Scrollbar::SetValue.slot, lua.ToInteger(3), false);
            Game::Release(scroll);
            lua.PushBoolean(true);
            return 1;
        }
        Control slider(lua, Slider::Interface, "Slider");
        if (!slider.Has(Slider::SetValue))
            return ReturnError(lua, "S2UI_SetValue: not a slider");
        Game::CallVirtual<bool>(slider.Object(), Slider::SetValue.slot, lua.ToInteger(3));
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaSetRange(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control slider(lua, Slider::Interface, "Slider");
        if (!slider.Has(Slider::SetMin) || !slider.Has(Slider::SetMax))
            return ReturnError(lua, "S2UI_SetRange: not a slider");
        Game::CallVirtual<void>(slider.Object(), Slider::SetMin.slot, lua.ToInteger(3));
        Game::CallVirtual<void>(slider.Object(), Slider::SetMax.slot, lua.ToInteger(4));
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaGetInput(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control edit(lua, TextEdit::Interface, "Text input");
        if (!edit.Has(TextEdit::GetText))
            return ReturnError(lua, "S2UI_GetInput: not a text input");
        const char* text = Game::CallVirtual<const char*>(edit.Object(), TextEdit::GetText.slot);
        lua.PushString(text ? text : "");
        return 1;
    }

    int __cdecl LuaSetInput(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control edit(lua, TextEdit::Interface, "Text input");
        const char* text = lua.ToString(3);
        if (!edit.Has(TextEdit::SetText) || !text)
            return ReturnError(lua, "S2UI_SetInput needs a text input and a text");
        Game::CallVirtual<void>(edit.Object(), TextEdit::SetText.slot, text, 0u, 0u);
        lua.PushBoolean(true);
        return 1;
    }

    void* ThumbnailService()
    {
        using Fn = void*(__cdecl*)();
        void* manager = reinterpret_cast<Fn>(Game::Address(Thumbnails::ServiceManager))();
        if (!manager || !Game::SlotIs(manager, Thumbnails::GetService.slot, Thumbnails::GetService.rva))
            return nullptr;
        void* service = Game::CallVirtual<void*>(manager, Thumbnails::GetService.slot);
        if (!service || !Game::SlotIs(service, Thumbnails::RenderSimThumbnail.slot, Thumbnails::RenderSimThumbnail.rva))
            return nullptr;
        return service;
    }

    bool ControlSize(void* window, uint32_t control, int& width, int& height)
    {
        void* child = Game::GetChild(window, control, Window::Interface);
        if (!child)
            return false;
        bool ok = Game::SlotIs(child, Window::Width.slot, Window::Width.rva) &&
                  Game::SlotIs(child, Window::Height.slot, Window::Height.rva);
        if (ok)
        {
            width = Game::CallVirtual<int>(child, Window::Width.slot);
            height = Game::CallVirtual<int>(child, Window::Height.slot);
        }
        Game::Release(child);
        return ok && width > 0 && height > 0;
    }

    int __cdecl LuaSetSimThumbnail(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control image(lua, Image::Interface, "Image");
        if (!image.Has(Image::SetImage))
            return ReturnError(lua, "S2UI_SetSimThumbnail: not an image");
        uint32_t control = 0;
        void* window = WindowArgument(lua, 1, 2, control);
        int width = 0;
        int height = 0;
        if (!window || !ControlSize(window, control, width, height))
            return ReturnError(lua, "S2UI_SetSimThumbnail: could not read the image size");
        void* service = ThumbnailService();
        if (!service)
            return ReturnError(lua, "S2UI_SetSimThumbnail: the thumbnail service is not available");
        uint32_t sim = 0;
        if (!lua.ToUnsigned(3, sim))
            return ReturnError(lua, "S2UI_SetSimThumbnail: the Sim GUID is not a number");
        void* head = nullptr;
        bool rendered = Game::CallVirtual<bool>(service, Thumbnails::RenderSimThumbnail.slot, sim, width, height,
                                                Thumbnails::ImageInterface, &head, 1u, 1u);
        if (!rendered || !head)
        {
            Log("SetSimThumbnail: no thumbnail for Sim %u at %dx%d (render returned %d, image %p)", sim, width, height,
                rendered ? 1 : 0, head);
            Game::Release(head);
            lua.PushBoolean(false);
            return 1;
        }
        Game::CallVirtual<void>(image.Object(), Image::SetImage.slot, head);
        Game::Release(head);
        lua.PushBoolean(true);
        return 1;
    }
}

int ScrollValue(void* window, uint32_t control, int fallback)
{
    void* scroll = Game::GetChild(window, control, Scrollbar::Interface);
    if (!scroll)
        return fallback;
    int value = fallback;
    if (Game::SlotIs(scroll, Scrollbar::GetValue.slot, Scrollbar::GetValue.rva))
        value = Game::CallVirtual<int>(scroll, Scrollbar::GetValue.slot);
    Game::Release(scroll);
    return value;
}

int SliderValue(void* window, uint32_t control, int fallback)
{
    void* slider = Game::GetChild(window, control, Slider::Interface);
    if (!slider)
        return fallback;
    int value = fallback;
    if (Game::SlotIs(slider, Slider::GetValue.slot, Slider::GetValue.rva))
        value = Game::CallVirtual<int>(slider, Slider::GetValue.slot);
    Game::Release(slider);
    return value;
}

void RegisterControlFunctions(const Lua& lua)
{
    lua.Register(&LuaGetValue, "S2UI_GetValue");
    lua.Register(&LuaSetValue, "S2UI_SetValue");
    lua.Register(&LuaSetRange, "S2UI_SetRange");
    lua.Register(&LuaScrollSetup, "S2UI_ScrollSetup");
    lua.Register(&LuaGetInput, "S2UI_GetInput");
    lua.Register(&LuaSetInput, "S2UI_SetInput");
    lua.Register(&LuaGetChecked, "S2UI_GetChecked");
    lua.Register(&LuaSetChecked, "S2UI_SetChecked");
    lua.Register(&LuaListClear, "S2UI_ListClear");
    lua.Register(&LuaListAdd, "S2UI_ListAdd");
    lua.Register(&LuaListGetSelected, "S2UI_ListGetSelected");
    lua.Register(&LuaListSetSelected, "S2UI_ListSetSelected");
    lua.Register(&LuaListCount, "S2UI_ListCount");
    lua.Register(&LuaSetSimThumbnail, "S2UI_SetSimThumbnail");
}
