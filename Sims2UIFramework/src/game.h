#pragma once

#include <cstdint>

namespace Game
{
    bool IsSupportedVersion();
    bool CodeReady();
    bool Init();
    void UseImage(uintptr_t base, uintptr_t pointerBase);

    uintptr_t Address(uintptr_t rva);
    bool SlotIs(void* object, int slot, uintptr_t rva);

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

    void* GetChild(void* window, uint32_t childId, uint32_t interfaceId);
    void Release(void* object);

    bool SetChildText(void* window, uint32_t childId, const char* text);
    bool SetChildVisible(void* window, uint32_t childId, bool visible);

    template <typename R, typename... Args>
    R CallVirtual(void* object, int slot, Args... args)
    {
        using Fn = R(__thiscall*)(void*, Args...);
        Fn* vtable = *reinterpret_cast<Fn**>(object);
        return vtable[slot](object, args...);
    }
}
