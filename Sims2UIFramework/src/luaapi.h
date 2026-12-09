#pragma once

#include <cstdint>

using LuaFunction = int(__cdecl*)(void* state);

enum class LuaType : int
{
    None = -1,
    Nil = 0,
    Boolean = 1,
    LightUserdata = 2,
    Number = 3,
    String = 4,
    Table = 5,
    Function = 6,
};

class Lua
{
    public:
        static bool CheckInterface(void* lua);
        static Lua FromState(void* state);

        explicit Lua(void* lua) : m_lua(lua) {}

        void* Interface() const { return m_lua; }
        bool Valid() const;

        int Top() const;
        void SetTop(int index) const;
        void PushValue(int index) const;
        LuaType Type(int index) const;
        bool ToBoolean(int index) const;
        const char* ToString(int index) const;
        bool ToUnsigned(int index, uint32_t& value) const;
        int ToInteger(int index) const;

        void PushNil() const;
        void PushNumber(double value) const;
        void PushString(const char* text) const;
        void PushBoolean(bool value) const;

        void Register(LuaFunction function, const char* name) const;
        int Ref() const;
        void PushRef(int ref) const;
        void Unref(int ref) const;

        bool Call(int arguments, int results) const;

    private:
        void* m_lua;
};

int ReturnError(const Lua& lua, const char* message);
