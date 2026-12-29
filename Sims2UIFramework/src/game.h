#pragma once

#include "gamedata.h"

#include <cstdint>

namespace Game
{
    enum class Version
    {
        Unknown,
        Legacy,
        Ultimate,
        Legacy189,
    };

    Version VersionOf(const wchar_t* exePath);
    bool IsSupportedVersion();
    bool CodeReady();
    bool Init();
    void UseImage(uintptr_t base, uintptr_t pointerBase, Version version);

    Version CurrentVersion();
    const char* VersionName(Version version);
    uintptr_t Base();
    uintptr_t Address(const GameData::Rva& rva);
    bool CheckSignature(const GameData::Signature& signature);
    bool SlotIs(void* object, int slot, const GameData::Rva& rva);

    template <typename T>
    T Pick(const GameData::PerVersion<T>& value)
    {
        switch (CurrentVersion())
        {
        case Version::Ultimate:
            return value.ultimate;
        case Version::Legacy189:
            return value.legacy189;
        default:
            return value.legacy;
        }
    }

    void* New(size_t size);
    void* BaseDialogConstruct(void* dialog);
    bool DialogLoad(void* dialog);
    int DialogDoModal(void* dialog, uint32_t flags);
    bool BaseDialogButton(void* dialog, uint32_t buttonId);
    void* DialogWindow(void* dialog);

    void* const* TemplateDialogVtable();
    void* TemplateDialogSecondVtable();
    void* BaseDialogAttach();

    void* MakeString(const char* text);
    void ReleaseString(void* text);
    const char* StringText(void* text);

    void* GetChild(void* window, uint32_t childId, uint32_t interfaceId);
    void AddRef(void* object);
    void Release(void* object);

    bool SetChildText(void* window, uint32_t childId, const char* text);
    bool SetChildTip(void* window, uint32_t childId, const char* text);
    bool SetChildVisible(void* window, uint32_t childId, bool visible);
    bool SetChildArea(void* window, uint32_t childId, const int32_t area[4]);

    void* RootWindow();
    bool AddChildWindow(void* parent, void* child);
    void RemoveFromParent(void* window);
    bool GetWindowArea(void* window, int32_t area[4]);
    void SetWindowArea(void* window, const int32_t area[4]);
    void SetWindowVisible(void* window, bool visible);
    void* FindWindowById(uint32_t id);
    uint32_t WindowId(void* window);
    bool IsWindowShown(void* window);
    bool IsWindowAttached(void* window);
    bool GetScreenArea(void* window, int32_t area[4]);
    void ForEachChild(void* window, void (*visit)(void* child, void* context), void* context);
    bool LayerBelow(void* window, void* other);
    bool LayerUnderArea(void* window, const int32_t area[4]);
    bool RaiseToTop(void* window);
    bool AttachToRoot(void* window);
    bool SetScreenArea(void* window, const int32_t area[4]);

    template <typename R, typename... Args>
    R CallVirtual(void* object, int slot, Args... args)
    {
        using Fn = R(__thiscall*)(void*, Args...);
        Fn* vtable = *reinterpret_cast<Fn**>(object);
        return vtable[slot](object, args...);
    }
}
