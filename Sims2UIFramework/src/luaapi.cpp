#include "luaapi.h"
#include "game.h"
#include "log.h"

#include <cstdlib>

namespace
{
    constexpr uintptr_t kInterfaceVtables[] = { 0x0EA0678, 0x0EA0878 };
    constexpr uintptr_t kLuaPCall = 0x0C7E3A0;
    constexpr size_t kStateOffset = 0x8;
    constexpr size_t kInterfaceBeforeState = 0x4;

    constexpr int kSlotGetTop = 0x38 / 4;
    constexpr int kSlotSetTop = 0x3C / 4;
    constexpr int kSlotPushValue = 0x40 / 4;
    constexpr int kSlotType = 0x60 / 4;
    constexpr int kSlotToInteger = 0xA4 / 4;
    constexpr int kSlotToBoolean = 0xAC / 4;
    constexpr int kSlotToString = 0xB0 / 4;
    constexpr int kSlotPushNil = 0xC8 / 4;
    constexpr int kSlotPushNumber = 0xCC / 4;
    constexpr int kSlotPushString = 0xD4 / 4;
    constexpr int kSlotPushBoolean = 0xDC / 4;
    constexpr int kSlotRegister = 0x150 / 4;
    constexpr int kSlotRef = 0x160 / 4;
    constexpr int kSlotPushRef = 0x164 / 4;
    constexpr int kSlotUnref = 0x168 / 4;

    bool KnownVtable(void* lua)
    {
        uintptr_t vtable = *static_cast<uintptr_t*>(lua);
        for (uintptr_t rva : kInterfaceVtables)
        {
            if (vtable == Game::Address(rva))
                return true;
        }
        return false;
    }

    struct Slot
    {
        int slot;
        uintptr_t rva;
    };

    constexpr Slot kSlots[] = {
        { kSlotGetTop, 0x0C77EE0 },
        { kSlotSetTop, 0x0C797C0 },
        { kSlotPushValue, 0x0C78FF0 },
        { kSlotType, 0x0C79CF0 },
        { kSlotToInteger, 0x0C79B30 },
        { kSlotToBoolean, 0x0C799C0 },
        { kSlotToString, 0x0C79BB0 },
        { kSlotPushNil, 0x0C78EB0 },
        { kSlotPushNumber, 0x0C78EF0 },
        { kSlotPushString, 0x0C78F50 },
        { kSlotPushBoolean, 0x0C78CE0 },
        { kSlotRegister, 0x0C79300 },
        { kSlotRef, 0x0C792B0 },
        { kSlotPushRef, 0x0C77D10 },
        { kSlotUnref, 0x0C79D90 },
    };
}

bool Lua::CheckInterface(void* lua)
{
    if (!lua)
        return false;
    if (!KnownVtable(lua))
    {
        Log("Lua interface has unknown vtable %p", *static_cast<void**>(lua));
        return false;
    }
    for (const Slot& slot : kSlots)
    {
        if (!Game::SlotIs(lua, slot.slot, slot.rva))
        {
            Log("Lua interface slot %d does not match", slot.slot);
            return false;
        }
    }
    return true;
}

Lua Lua::FromState(void* state)
{
    return Lua(*reinterpret_cast<void**>(static_cast<uint8_t*>(state) - kInterfaceBeforeState));
}

bool Lua::Valid() const
{
    if (!m_lua)
        return false;
    if (KnownVtable(m_lua))
        return true;
    Log("Called from a Lua state with an unexpected interface (vtable %p)", *static_cast<void**>(m_lua));
    return false;
}

int Lua::Top() const
{
    return Game::CallVirtual<int>(m_lua, kSlotGetTop);
}

void Lua::SetTop(int index) const
{
    Game::CallVirtual<void>(m_lua, kSlotSetTop, index);
}

void Lua::PushValue(int index) const
{
    Game::CallVirtual<void>(m_lua, kSlotPushValue, index);
}

LuaType Lua::Type(int index) const
{
    return static_cast<LuaType>(Game::CallVirtual<int>(m_lua, kSlotType, index));
}

bool Lua::ToBoolean(int index) const
{
    return Game::CallVirtual<bool>(m_lua, kSlotToBoolean, index);
}

const char* Lua::ToString(int index) const
{
    return Game::CallVirtual<const char*>(m_lua, kSlotToString, index);
}

bool Lua::ToUnsigned(int index, uint32_t& value) const
{
    LuaType type = Type(index);
    if (type != LuaType::Number && type != LuaType::String)
        return false;
    const char* text = ToString(index);
    if (!text)
        return false;
    char* end = nullptr;
    unsigned long parsed = std::strtoul(text, &end, 0);
    if (end == text)
        return false;
    value = static_cast<uint32_t>(parsed);
    return true;
}

int Lua::ToInteger(int index) const
{
    return Game::CallVirtual<int>(m_lua, kSlotToInteger, index);
}

void Lua::PushNil() const
{
    Game::CallVirtual<void>(m_lua, kSlotPushNil);
}

void Lua::PushNumber(double value) const
{
    Game::CallVirtual<void>(m_lua, kSlotPushNumber, value);
}

void Lua::PushString(const char* text) const
{
    Game::CallVirtual<void>(m_lua, kSlotPushString, text);
}

void Lua::PushBoolean(bool value) const
{
    Game::CallVirtual<void>(m_lua, kSlotPushBoolean, value ? 1 : 0);
}

void Lua::Register(LuaFunction function, const char* name) const
{
    Game::CallVirtual<void>(m_lua, kSlotRegister, function, name);
}

int Lua::Ref() const
{
    return Game::CallVirtual<int>(m_lua, kSlotRef);
}

void Lua::PushRef(int ref) const
{
    Game::CallVirtual<void>(m_lua, kSlotPushRef, ref);
}

void Lua::Unref(int ref) const
{
    Game::CallVirtual<void>(m_lua, kSlotUnref, ref);
}

bool Lua::Call(int arguments, int results) const
{
    using PCall = int(__cdecl*)(void*, int, int, int);
    void* state = *reinterpret_cast<void**>(static_cast<uint8_t*>(m_lua) + kStateOffset);
    int status = reinterpret_cast<PCall>(Game::Address(kLuaPCall))(state, arguments, results, 0);
    if (status == 0)
        return true;

    const char* message = ToString(-1);
    Log("Lua handler failed: %s", message ? message : "(no message)");
    SetTop(-2);
    return false;
}
