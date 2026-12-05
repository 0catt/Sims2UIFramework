#include "controls.h"
#include "game.h"
#include "log.h"
#include "uiwindows.h"

namespace
{
    constexpr uint32_t kButtonInterface = 0x00008810;
    constexpr int kButtonSlotIsChecked = 0x20 / 4;
    constexpr uintptr_t kButtonIsChecked = 0x0936036;
    constexpr int kButtonSlotSetChecked = 0x24 / 4;
    constexpr uintptr_t kButtonSetChecked = 0x093620F;

    constexpr uint32_t kListInterface = 0x4132242B;
    constexpr int kListSlotRemoveAll = 0x18 / 4;
    constexpr uintptr_t kListRemoveAll = 0x095562D;
    constexpr int kListSlotInsert = 0x1C / 4;
    constexpr uintptr_t kListInsert = 0x0955307;
    constexpr int kListSlotSetSelection = 0x2C / 4;
    constexpr uintptr_t kListSetSelection = 0x09560CA;
    constexpr int kListSlotGetSelection = 0x34 / 4;
    constexpr uintptr_t kListGetSelection = 0x01457D0;
    constexpr int kListSlotCount = 0x7C / 4;
    constexpr uintptr_t kListCount = 0x024BDE0;
    constexpr int kListAppend = -2;

    constexpr uint32_t kSliderInterface = 0x21325207;
    constexpr int kSliderSlotGetValue = 0x10 / 4;
    constexpr uintptr_t kSliderGetValue = 0x0957FA3;
    constexpr int kSliderSlotSetValue = 0x14 / 4;
    constexpr uintptr_t kSliderSetValue = 0x0958268;
    constexpr int kSliderSlotSetMin = 0x18 / 4;
    constexpr uintptr_t kSliderSetMin = 0x09581B4;
    constexpr int kSliderSlotSetMax = 0x20 / 4;
    constexpr uintptr_t kSliderSetMax = 0x095818E;

    constexpr uint32_t kTextEditInterface = 0x231A1C57;
    constexpr int kTextEditSlotGetText = 0xC0 / 4;
    constexpr uintptr_t kTextEditGetText = 0x01C1C80;
    constexpr int kTextEditSlotSetText = 0xCC / 4;
    constexpr uintptr_t kTextEditSetText = 0x09520ED;

    struct Method
    {
        int slot;
        uintptr_t rva;
    };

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

        bool Has(const Method& method) const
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
        Control button(lua, kButtonInterface, "Button");
        if (!button.Has({ kButtonSlotIsChecked, kButtonIsChecked }))
            return ReturnError(lua, "S2UI_GetChecked: not a button");
        lua.PushBoolean(Game::CallVirtual<bool>(button.Object(), kButtonSlotIsChecked));
        return 1;
    }

    int __cdecl LuaSetChecked(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control button(lua, kButtonInterface, "Button");
        if (!button.Has({ kButtonSlotSetChecked, kButtonSetChecked }))
            return ReturnError(lua, "S2UI_SetChecked: not a button");
        Game::CallVirtual<uint32_t>(button.Object(), kButtonSlotSetChecked, lua.ToBoolean(3));
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaListClear(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, kListInterface, "List");
        if (!list.Has({ kListSlotRemoveAll, kListRemoveAll }))
            return ReturnError(lua, "S2UI_ListClear: not a list");
        Game::CallVirtual<uint32_t>(list.Object(), kListSlotRemoveAll);
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaListAdd(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, kListInterface, "List");
        const char* text = lua.ToString(3);
        if (!list.Has({ kListSlotInsert, kListInsert }) || !text)
            return ReturnError(lua, "S2UI_ListAdd needs a list and a text");
        void* item = Game::MakeString(text);
        if (!item)
            return ReturnError(lua, "S2UI_ListAdd: out of memory");
        bool added = Game::CallVirtual<bool>(list.Object(), kListSlotInsert, item, kListAppend, 0u);
        Game::ReleaseString(item);
        lua.PushBoolean(added);
        return 1;
    }

    int __cdecl LuaListGetSelected(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, kListInterface, "List");
        if (!list.Has({ kListSlotGetSelection, kListGetSelection }))
            return ReturnError(lua, "S2UI_ListGetSelected: not a list");
        lua.PushNumber(Game::CallVirtual<int>(list.Object(), kListSlotGetSelection));
        return 1;
    }

    int __cdecl LuaListSetSelected(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, kListInterface, "List");
        if (!list.Has({ kListSlotSetSelection, kListSetSelection }))
            return ReturnError(lua, "S2UI_ListSetSelected: not a list");
        Game::CallVirtual<bool>(list.Object(), kListSlotSetSelection, lua.ToInteger(3), false);
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaListCount(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control list(lua, kListInterface, "List");
        if (!list.Has({ kListSlotCount, kListCount }))
            return ReturnError(lua, "S2UI_ListCount: not a list");
        lua.PushNumber(Game::CallVirtual<int>(list.Object(), kListSlotCount));
        return 1;
    }

    int __cdecl LuaGetValue(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control slider(lua, kSliderInterface, "Slider");
        if (!slider.Has({ kSliderSlotGetValue, kSliderGetValue }))
            return ReturnError(lua, "S2UI_GetValue: not a slider");
        lua.PushNumber(Game::CallVirtual<int>(slider.Object(), kSliderSlotGetValue));
        return 1;
    }

    int __cdecl LuaSetValue(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control slider(lua, kSliderInterface, "Slider");
        if (!slider.Has({ kSliderSlotSetValue, kSliderSetValue }))
            return ReturnError(lua, "S2UI_SetValue: not a slider");
        Game::CallVirtual<bool>(slider.Object(), kSliderSlotSetValue, lua.ToInteger(3));
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaSetRange(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control slider(lua, kSliderInterface, "Slider");
        if (!slider.Has({ kSliderSlotSetMin, kSliderSetMin }) || !slider.Has({ kSliderSlotSetMax, kSliderSetMax }))
            return ReturnError(lua, "S2UI_SetRange: not a slider");
        Game::CallVirtual<void>(slider.Object(), kSliderSlotSetMin, lua.ToInteger(3));
        Game::CallVirtual<void>(slider.Object(), kSliderSlotSetMax, lua.ToInteger(4));
        lua.PushBoolean(true);
        return 1;
    }

    int __cdecl LuaGetInput(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control edit(lua, kTextEditInterface, "Text input");
        if (!edit.Has({ kTextEditSlotGetText, kTextEditGetText }))
            return ReturnError(lua, "S2UI_GetInput: not a text input");
        const char* text = Game::CallVirtual<const char*>(edit.Object(), kTextEditSlotGetText);
        lua.PushString(text ? text : "");
        return 1;
    }

    int __cdecl LuaSetInput(void* state)
    {
        Lua lua = Lua::FromState(state);
        if (!lua.Valid())
            return 0;
        Control edit(lua, kTextEditInterface, "Text input");
        const char* text = lua.ToString(3);
        if (!edit.Has({ kTextEditSlotSetText, kTextEditSetText }) || !text)
            return ReturnError(lua, "S2UI_SetInput needs a text input and a text");
        Game::CallVirtual<void>(edit.Object(), kTextEditSlotSetText, text, 0u, 0u);
        lua.PushBoolean(true);
        return 1;
    }
}

int SliderValue(void* window, uint32_t control, int fallback)
{
    void* slider = Game::GetChild(window, control, kSliderInterface);
    if (!slider)
        return fallback;
    int value = fallback;
    if (Game::SlotIs(slider, kSliderSlotGetValue, kSliderGetValue))
        value = Game::CallVirtual<int>(slider, kSliderSlotGetValue);
    Game::Release(slider);
    return value;
}

void RegisterControlFunctions(const Lua& lua)
{
    lua.Register(&LuaGetValue, "S2UI_GetValue");
    lua.Register(&LuaSetValue, "S2UI_SetValue");
    lua.Register(&LuaSetRange, "S2UI_SetRange");
    lua.Register(&LuaGetInput, "S2UI_GetInput");
    lua.Register(&LuaSetInput, "S2UI_SetInput");
    lua.Register(&LuaGetChecked, "S2UI_GetChecked");
    lua.Register(&LuaSetChecked, "S2UI_SetChecked");
    lua.Register(&LuaListClear, "S2UI_ListClear");
    lua.Register(&LuaListAdd, "S2UI_ListAdd");
    lua.Register(&LuaListGetSelected, "S2UI_ListGetSelected");
    lua.Register(&LuaListSetSelected, "S2UI_ListSetSelected");
    lua.Register(&LuaListCount, "S2UI_ListCount");
}
