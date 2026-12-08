#include "game.h"
#include "gamedata.h"
#include "log.h"

#include <windows.h>

#include <cstring>
#include <string>
#include <vector>

namespace
{
    struct Signature
    {
        const char* name;
        uintptr_t rva;
        const char* bytes;
    };

    constexpr Signature kHookSignature = {
        "RegisterSimulatorLua", 0x056E280, "56 8B 74 24 08 32 C0 85 F6 0F 84 D8 06 00 00 8B 06 8B CE 53 57 FF 50 10"
    };

    constexpr Signature kSignatures[] = {
        { "LuaPCall", 0x0C7E3A0, "8B 4C 24 10 83 EC 08 56 8B 74 24 10 85 C9 75 04 33 D2 EB 1C 7E 0B C1 E1" },
        { "GameNew", 0x0824632, "55 8B EC EB 0D FF 75 08 E8 52 E4 01 00 59 85 C0 74 0F FF 75 08 E8 23 D4" },
        { "BaseDialogCtor", 0x07BAA07, "B8 ?? ?? ?? ?? E8 9F 9E 06 00 51 56 8B F1 89 75 F0 E8 03 2F 3B 00 33 C0 89 46 08 8B 4D F4 C7 06" },
        { "DialogLoad", 0x07BAAC4, "B8 ?? ?? ?? ?? E8 E2 9D 06 00 51 53 56 57 8B F9 33 DB 8D 77 0C 8B 0E 85 C9 74 07 89 1E 8B 01 FF" },
        { "DialogDoModal", 0x07BAA5C, "53 56 8B F1 33 DB 39 5E 08 74 52 38 5E 10 75 4D 57 E8 64 B1 20 00 8B F8 85 FF 74 40 C6 46 10 01" },
        { "BaseDialogAttach", 0x07B2617, "56 FF 74 24 08 8D 71 08 8B CE E8 5A FA 98 FF 83 3E 00 5E 0F 95 C0 C2 08" },
        { "BaseDialogButton", 0x07B24F0, "81 7C 24 04 11 11 11 11 74 15 81 7C 24 04 22 22 22 22 74 04 32 C0 EB 0C 8B 01 FF 50 70 EB 05 8B" },
        { "BaseNotification", 0x07B2630, "8B 54 24 08 81 7A 04 F6 59 72 28 74 04 32 C0 EB 08 8B 01 FF 72 08 FF 50 68" },
        { "TemplateLayoutId", 0x06CA3A6, "B8 00 32 ED FE C3" },
        { "TemplateDestructor", 0x06C96E1, "56 8B F1 E8 38 FD FF FF F6 44 24 08 01 74 0A 6A 1C 56 E8 2C AF 15 00 59 59 8B C6 5E" },
        { "TemplateButton", 0x07BFF11, "81 7C 24 04 00 20 00 00 0F 85 D1 25 FF FF E8 05 00 00 00 B0" },
        { "UIServiceManager", 0x020E031, "55 8B EC 51 A1 ?? ?? ?? ?? 85 C0 75 1C 8D 4D FC E8" },
        { "WindowManager", 0x09C5BD6, "55 8B EC 51 A1 ?? ?? ?? ?? 85 C0 75 1D 8D 4D FC E8" },
        { "RenderSimThumbnail", 0x0729F2E, "B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 EC 3C 53 56 57 8B D9 E8" },
    };

    constexpr uintptr_t kStringVtable = 0x0D9B470;
    constexpr size_t kStringSize = 0x20;
    constexpr size_t kStringCapacityOffset = 0x18;
    constexpr uint32_t kStringInlineCapacity = 0xF;
    constexpr int kStringSlotAddRef = 1;
    constexpr int kStringSlotRelease = 2;
    constexpr int kStringSlotFromChar = 4;

    constexpr size_t kDialogWindowOffset = 0x8;
    constexpr int kWindowSlotGetChildAs = 45;
    constexpr int kInterfaceSlotAddRef = 1;
    constexpr int kInterfaceSlotRelease = 2;
    constexpr uint32_t kTextInterface = 0x212CDC1F;
    constexpr int kTextSlotSetCaption = 4;
    constexpr uintptr_t kTextSetCaption = 0x094A4C1;
    constexpr uint32_t kWindowInterface = 0x22BA0121;
    constexpr int kWindowSlotSetFlag = 83;
    constexpr uintptr_t kWindowSetFlag = 0x0932C88;
    constexpr uintptr_t kButtonSetFlag = 0x093621D;
    constexpr uintptr_t kTextEditSetFlag = 0x09514E0;
    constexpr uint32_t kWindowFlagVisible = 0x1;

    constexpr uintptr_t kWindowManager = 0x09C5BD6;
    constexpr uintptr_t kWindowManagerVtable = 0x0E5B240;
    constexpr int kManagerSlotRoot = 3;
    constexpr uintptr_t kWindowVtable = 0x0E52F54;
    constexpr int kWindowSlotParent = 11;
    constexpr int kWindowSlotAddChild = 19;
    constexpr int kWindowSlotRemoveChild = 20;
    constexpr int kWindowSlotArea = 56;
    constexpr int kWindowSlotSetArea = 63;
    constexpr int kWindowSlotFindRecursive = 39;
    constexpr int kWindowSlotForEachChild = 40;
    constexpr int kWindowSlotId = 78;
    constexpr int kWindowSlotHasFlag = 82;
    constexpr int kWindowSlotMoveChildDown = 34;

    constexpr uintptr_t kGameNew = 0x0824632;
    constexpr uintptr_t kBaseDialogCtor = 0x07BAA07;
    constexpr uintptr_t kDialogLoad = 0x07BAAC4;
    constexpr uintptr_t kDialogDoModal = 0x07BAA5C;
    constexpr uintptr_t kBaseDialogAttach = 0x07B2617;
    constexpr uintptr_t kBaseDialogButton = 0x07B24F0;
    constexpr uintptr_t kTemplateVtable = 0x0DECF0C;
    constexpr uintptr_t kTemplateSecondVtable = 0x0DECF8C;

    struct VtableSlot
    {
        int slot;
        uintptr_t rva;
    };

    constexpr VtableSlot kStringSlots[] = {
        { 1, 0x018E960 },
        { 2, 0x01AD37A },
        { 4, 0x01ACF84 },
    };

    constexpr VtableSlot kWindowManagerSlots[] = {
        { 3, 0x01674D0 },
    };

    constexpr VtableSlot kWindowSlots[] = {
        { 11, 0x01DFF70 },
        { 19, 0x093061A },
        { 20, 0x09307CC },
        { 34, 0x09307D1 },
        { 39, 0x0931546 },
        { 40, 0x0931405 },
        { 56, 0x0931190 },
        { 63, 0x062AB36 },
        { 78, 0x0149CF0 },
        { 82, 0x0931733 },
        { 83, 0x0932C88 },
    };

    constexpr VtableSlot kTemplateSlots[] = {
        { 5, 0x06C96E1 },
        { 6, 0x07C001B },
        { 13, 0x07B2630 },
        { 25, 0x06CA3A6 },
        { 26, 0x07BFF11 },
    };

    uintptr_t s_base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    uintptr_t s_pointerBase = s_base;

    bool ParsePattern(const char* text, std::vector<int>& pattern)
    {
        pattern.clear();
        const char* p = text;
        while (*p)
        {
            if (*p == ' ')
            {
                ++p;
                continue;
            }
            if (p[0] == '?' && p[1] == '?')
            {
                pattern.push_back(-1);
                p += 2;
                continue;
            }
            char hex[3] = { p[0], p[1], 0 };
            char* end = nullptr;
            long value = strtol(hex, &end, 16);
            if (end != hex + 2)
                return false;
            pattern.push_back(static_cast<int>(value));
            p += 2;
        }
        return true;
    }

    bool MatchSignature(const Signature& signature, bool quiet)
    {
        std::vector<int> pattern;
        if (!ParsePattern(signature.bytes, pattern))
            return false;

        const BYTE* code = reinterpret_cast<const BYTE*>(s_base + signature.rva);
        for (size_t i = 0; i < pattern.size(); ++i)
        {
            if (pattern[i] >= 0 && code[i] != pattern[i])
            {
                if (!quiet)
                    Log("Signature %s differs at byte %zu (expected %02X, found %02X)", signature.name, i, pattern[i], code[i]);
                return false;
            }
        }
        return true;
    }

    bool CheckSlots(const char* name, uintptr_t vtableRva, const VtableSlot* slots, size_t count)
    {
        void* const* vtable = reinterpret_cast<void* const*>(s_base + vtableRva);
        for (size_t i = 0; i < count; ++i)
        {
            uintptr_t expected = s_pointerBase + slots[i].rva;
            uintptr_t found = reinterpret_cast<uintptr_t>(vtable[slots[i].slot]);
            if (found != expected)
            {
                Log("%s slot %d is %08X, expected %08X", name, slots[i].slot, found, expected);
                return false;
            }
        }
        return true;
    }
}

namespace Game
{
    bool IsSupportedVersion()
    {
        wchar_t path[MAX_PATH] = {};
        DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return false;

        DWORD handle = 0;
        DWORD size = GetFileVersionInfoSizeW(path, &handle);
        if (size == 0)
        {
            Log("Could not read the game's version info (error %lu)", GetLastError());
            return false;
        }

        std::vector<BYTE> data(size);
        if (!GetFileVersionInfoW(path, 0, size, data.data()))
            return false;

        struct Translation
        {
            WORD language;
            WORD codePage;
        };

        Translation* translations = nullptr;
        UINT translationsSize = 0;
        if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&translations),
                            &translationsSize) || !translations || translationsSize < sizeof(Translation))
        {
            Log("The game's version info has no translation table");
            return false;
        }

        for (UINT i = 0; i < translationsSize / sizeof(Translation); ++i)
        {
            wchar_t key[64];
            swprintf_s(key, L"\\StringFileInfo\\%04x%04x\\FileVersion", translations[i].language,
                       translations[i].codePage);

            wchar_t* version = nullptr;
            UINT versionLength = 0;
            if (!VerQueryValueW(data.data(), key, reinterpret_cast<void**>(&version), &versionLength) || !version)
                continue;

            Log("Game version %ls", version);
            return wcscmp(version, L"1.18.0.187") == 0;
        }

        Log("The game's version info has no FileVersion string");
        return false;
    }

    bool CodeReady()
    {
        return MatchSignature(kHookSignature, true);
    }

    bool Init()
    {
        if (!MatchSignature(kHookSignature, false))
            return false;

        for (const Signature& signature : kSignatures)
        {
            if (!MatchSignature(signature, false))
                return false;
        }

        if (!CheckSlots("Template dialog", kTemplateVtable, kTemplateSlots, std::size(kTemplateSlots)))
            return false;
        if (!CheckSlots("Game string", kStringVtable, kStringSlots, std::size(kStringSlots)))
            return false;
        if (!CheckSlots("Window manager", kWindowManagerVtable, kWindowManagerSlots, std::size(kWindowManagerSlots)))
            return false;
        if (!CheckSlots("Window", kWindowVtable, kWindowSlots, std::size(kWindowSlots)))
            return false;

        for (const GameData::MethodTable& table : GameData::Tables)
        {
            for (int i = 0; i < table.count; ++i)
            {
                VtableSlot slot = { table.methods[i].slot, table.methods[i].rva };
                if (!CheckSlots(table.name, table.vtable, &slot, 1))
                    return false;
            }
        }

        return true;
    }

    void UseImage(uintptr_t base, uintptr_t pointerBase)
    {
        s_base = base;
        s_pointerBase = pointerBase;
    }

    uintptr_t Address(uintptr_t rva)
    {
        return s_base + rva;
    }

    bool SlotIs(void* object, int slot, uintptr_t rva)
    {
        void* const* vtable = *reinterpret_cast<void* const**>(object);
        return reinterpret_cast<uintptr_t>(vtable[slot]) == s_pointerBase + rva;
    }

    void* New(size_t size)
    {
        using Fn = void*(__cdecl*)(size_t);
        return reinterpret_cast<Fn>(s_base + kGameNew)(size);
    }

    void* BaseDialogConstruct(void* dialog)
    {
        using Fn = void*(__thiscall*)(void*);
        return reinterpret_cast<Fn>(s_base + kBaseDialogCtor)(dialog);
    }

    bool DialogLoad(void* dialog)
    {
        using Fn = bool(__thiscall*)(void*);
        return reinterpret_cast<Fn>(s_base + kDialogLoad)(dialog);
    }

    int DialogDoModal(void* dialog, uint32_t flags)
    {
        using Fn = int(__thiscall*)(void*, uint32_t);
        return reinterpret_cast<Fn>(s_base + kDialogDoModal)(dialog, flags);
    }

    bool BaseDialogButton(void* dialog, uint32_t buttonId)
    {
        using Fn = bool(__thiscall*)(void*, uint32_t);
        return reinterpret_cast<Fn>(s_base + kBaseDialogButton)(dialog, buttonId);
    }

    void* DialogWindow(void* dialog)
    {
        return *reinterpret_cast<void**>(static_cast<uint8_t*>(dialog) + kDialogWindowOffset);
    }

    void* const* TemplateDialogVtable()
    {
        return reinterpret_cast<void* const*>(s_base + kTemplateVtable);
    }

    void* TemplateDialogSecondVtable()
    {
        return reinterpret_cast<void*>(s_base + kTemplateSecondVtable);
    }

    void* BaseDialogAttach()
    {
        return reinterpret_cast<void*>(s_base + kBaseDialogAttach);
    }

    void* MakeString(const char* text)
    {
        auto* string = static_cast<uint8_t*>(New(kStringSize));
        if (!string)
            return nullptr;
        std::memset(string, 0, kStringSize);
        *reinterpret_cast<uintptr_t*>(string) = s_base + kStringVtable;
        *reinterpret_cast<uint32_t*>(string + kStringCapacityOffset) = kStringInlineCapacity;
        CallVirtual<uint32_t>(string, kStringSlotAddRef);
        CallVirtual<void>(string, kStringSlotFromChar, text ? text : "");
        return string;
    }

    void ReleaseString(void* text)
    {
        if (text)
            CallVirtual<uint32_t>(text, kStringSlotRelease);
    }

    void* GetChild(void* window, uint32_t childId, uint32_t interfaceId)
    {
        if (!window)
            return nullptr;
        void* child = nullptr;
        if (!CallVirtual<bool>(window, kWindowSlotGetChildAs, childId, interfaceId, &child))
            return nullptr;
        return child;
    }

    void AddRef(void* object)
    {
        if (object)
            CallVirtual<uint32_t>(object, kInterfaceSlotAddRef);
    }

    bool IsWindowAttached(void* window)
    {
        void* root = RootWindow();
        for (void* current = window; current; current = CallVirtual<void*>(current, kWindowSlotParent))
        {
            if (current == root)
                return true;
        }
        return false;
    }

    void Release(void* object)
    {
        if (object)
            CallVirtual<uint32_t>(object, kInterfaceSlotRelease);
    }

    bool SetChildText(void* window, uint32_t childId, const char* text)
    {
        void* textControl = GetChild(window, childId, kTextInterface);
        if (!textControl)
        {
            Log("Text control %08X not found", childId);
            return false;
        }
        if (!SlotIs(textControl, kTextSlotSetCaption, kTextSetCaption))
        {
            Log("Control %08X is not a plain text control", childId);
            Release(textControl);
            return false;
        }

        void* caption = MakeString(text);
        if (caption)
        {
            CallVirtual<void>(textControl, kTextSlotSetCaption, caption);
            ReleaseString(caption);
        }
        Release(textControl);
        return caption != nullptr;
    }

    bool SetChildVisible(void* window, uint32_t childId, bool visible)
    {
        void* child = GetChild(window, childId, kWindowInterface);
        if (!child)
        {
            Log("Window %08X not found", childId);
            return false;
        }

        bool ok = SlotIs(child, kWindowSlotSetFlag, kWindowSetFlag) || SlotIs(child, kWindowSlotSetFlag, kButtonSetFlag) ||
            SlotIs(child, kWindowSlotSetFlag, kTextEditSetFlag);
        if (ok)
            CallVirtual<uint32_t>(child, kWindowSlotSetFlag, kWindowFlagVisible, visible);
        else
            Log("Window %08X does not have the expected flag method", childId);

        Release(child);
        return ok;
    }

    bool SetChildArea(void* window, uint32_t childId, const int32_t area[4])
    {
        void* child = GetChild(window, childId, kWindowInterface);
        if (!child)
        {
            Log("Window %08X not found", childId);
            return false;
        }
        SetWindowArea(child, area);
        Release(child);
        return true;
    }

    void* RootWindow()
    {
        using Fn = void*(__cdecl*)();
        void* manager = reinterpret_cast<Fn>(s_base + kWindowManager)();
        if (!manager)
            return nullptr;
        return CallVirtual<void*>(manager, kManagerSlotRoot);
    }

    bool AddChildWindow(void* parent, void* child)
    {
        if (!parent || !child)
            return false;
        return CallVirtual<bool>(parent, kWindowSlotAddChild, child);
    }

    void RemoveFromParent(void* window)
    {
        if (!window)
            return;
        void* parent = CallVirtual<void*>(window, kWindowSlotParent);
        if (parent)
            CallVirtual<bool>(parent, kWindowSlotRemoveChild, window);
    }

    bool GetWindowArea(void* window, int32_t area[4])
    {
        if (!window)
            return false;
        const int32_t* current = CallVirtual<const int32_t*>(window, kWindowSlotArea);
        if (!current)
            return false;
        std::memcpy(area, current, sizeof(int32_t) * 4);
        return true;
    }

    void* FindWindowById(uint32_t id)
    {
        void* root = RootWindow();
        if (!root)
            return nullptr;
        return CallVirtual<void*>(root, kWindowSlotFindRecursive, id);
    }

    uint32_t WindowId(void* window)
    {
        return window ? CallVirtual<uint32_t>(window, kWindowSlotId) : 0;
    }

    bool IsWindowShown(void* window)
    {
        void* root = RootWindow();
        for (void* current = window; current; current = CallVirtual<void*>(current, kWindowSlotParent))
        {
            if (!CallVirtual<bool>(current, kWindowSlotHasFlag, kWindowFlagVisible))
                return false;
            if (current == root)
                return true;
        }
        return false;
    }

    bool GetScreenArea(void* window, int32_t area[4])
    {
        if (!GetWindowArea(window, area))
            return false;
        void* root = RootWindow();
        for (void* parent = CallVirtual<void*>(window, kWindowSlotParent); parent && parent != root;
             parent = CallVirtual<void*>(parent, kWindowSlotParent))
        {
            int32_t parentArea[4] = {};
            if (!GetWindowArea(parent, parentArea))
                return false;
            area[0] += parentArea[0];
            area[1] += parentArea[1];
            area[2] += parentArea[0];
            area[3] += parentArea[1];
        }
        return true;
    }

    struct ChildVisitor
    {
        void** vtable;
        void (*visit)(void* child, void* context);
        void* context;
    };

    bool __fastcall VisitChild(ChildVisitor* visitor, void*, void* child)
    {
        visitor->visit(child, visitor->context);
        return false;
    }

    void ForEachChild(void* window, void (*visit)(void* child, void* context), void* context)
    {
        if (!window)
            return;
        static void* vtable[] = { reinterpret_cast<void*>(&VisitChild) };
        ChildVisitor visitor{ vtable, visit, context };
        CallVirtual<void*>(window, kWindowSlotForEachChild, &visitor);
    }

    struct ChildOrder
    {
        void* window;
        void* other;
        int index;
        int windowIndex;
        int otherIndex;
    };

    void CountChild(void* child, void* context)
    {
        ChildOrder* order = static_cast<ChildOrder*>(context);
        if (child == order->window)
            order->windowIndex = order->index;
        if (child == order->other)
            order->otherIndex = order->index;
        order->index++;
    }

    bool SetScreenArea(void* window, const int32_t area[4])
    {
        if (!window)
            return false;
        int32_t local[4] = { area[0], area[1], area[2], area[3] };
        void* root = RootWindow();
        for (void* parent = CallVirtual<void*>(window, kWindowSlotParent); parent && parent != root;
             parent = CallVirtual<void*>(parent, kWindowSlotParent))
        {
            int32_t parentArea[4] = {};
            if (!GetWindowArea(parent, parentArea))
                return false;
            local[0] -= parentArea[0];
            local[1] -= parentArea[1];
            local[2] -= parentArea[0];
            local[3] -= parentArea[1];
        }
        SetWindowArea(window, local);
        return true;
    }

    struct OverlapOrder
    {
        void* window;
        int32_t area[4];
        int index;
        int windowIndex;
        int lastIndex;
    };

    void FindOverlap(void* child, void* context)
    {
        OverlapOrder* order = static_cast<OverlapOrder*>(context);
        int index = order->index++;
        if (child == order->window)
        {
            order->windowIndex = index;
            return;
        }
        int32_t area[4] = {};
        if (!IsWindowShown(child) || !GetScreenArea(child, area))
            return;
        if (area[0] < order->area[2] && order->area[0] < area[2] && area[1] < order->area[3] && order->area[1] < area[3])
            order->lastIndex = index;
    }

    bool PlaceUnderArea(void* window, const int32_t area[4])
    {
        if (!window)
            return false;
        void* parent = CallVirtual<void*>(window, kWindowSlotParent);
        if (!parent)
            return false;
        OverlapOrder order{ window, { area[0], area[1], area[2], area[3] }, 0, -1, -1 };
        ForEachChild(parent, &FindOverlap, &order);
        if (order.windowIndex < 0)
            return false;
        for (int step = order.windowIndex; step < order.lastIndex; step++)
        {
            if (!CallVirtual<bool>(parent, kWindowSlotMoveChildDown, window))
                return false;
        }
        return true;
    }

    bool RaiseToTop(void* window)
    {
        if (!window)
            return false;
        void* parent = CallVirtual<void*>(window, kWindowSlotParent);
        if (!parent)
            return false;
        int32_t area[4] = {};
        if (!GetScreenArea(window, area))
            return false;
        RemoveFromParent(window);
        if (!AddChildWindow(parent, window))
            return false;
        SetScreenArea(window, area);
        return true;
    }

    bool AttachToRoot(void* window)
    {
        if (!window)
            return false;
        if (IsWindowAttached(window))
            return true;
        void* root = RootWindow();
        if (!root)
            return false;
        int32_t area[4] = {};
        const bool hadArea = GetScreenArea(window, area);
        if (CallVirtual<void*>(window, kWindowSlotParent))
            RemoveFromParent(window);
        if (!AddChildWindow(root, window))
            return false;
        if (hadArea)
            SetScreenArea(window, area);
        return true;
    }

    bool PlaceBelow(void* window, void* other)
    {
        if (!window || !other || window == other)
            return false;
        void* parent = CallVirtual<void*>(other, kWindowSlotParent);
        if (!parent)
            return false;
        if (CallVirtual<void*>(window, kWindowSlotParent) != parent)
        {
            int32_t area[4] = {};
            if (!GetScreenArea(window, area))
                return false;
            RemoveFromParent(window);
            if (!AddChildWindow(parent, window))
                return false;
            SetScreenArea(window, area);
        }
        ChildOrder order{ window, other, 0, -1, -1 };
        ForEachChild(parent, &CountChild, &order);
        if (order.windowIndex < 0 || order.otherIndex < 0)
            return false;
        for (int step = order.windowIndex; step < order.otherIndex; step++)
        {
            if (!CallVirtual<bool>(parent, kWindowSlotMoveChildDown, window))
                return false;
        }
        return true;
    }

    void SetWindowArea(void* window, const int32_t area[4])
    {
        if (window)
            CallVirtual<void>(window, kWindowSlotSetArea, area);
    }

    void SetWindowVisible(void* window, bool visible)
    {
        if (window)
            CallVirtual<uint32_t>(window, kWindowSlotSetFlag, kWindowFlagVisible, visible);
    }
}
