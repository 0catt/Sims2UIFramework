/*
* Sims2UIFramework - gameui.cpp
*
* Calls the game's own UI functions to create & open dialogs, find controls inside windows and change their properties.
* Windows can be placed behind or on top of each other.
*
* Copyright (c) 2026 0Catt
* Licensed under the MIT License. See LICENSE for details.
*/

#include "game.h"
#include "gamedata.h"
#include "log.h"
#include <cstring>

namespace Game
{
    void* New(size_t size)
    {
        using Fn = void*(__cdecl*)(size_t);
        return reinterpret_cast<Fn>(Address(GameData::GameNew))(size);
    }

    void* BaseDialogConstruct(void* dialog)
    {
        using Fn = void*(__thiscall*)(void*);
        return reinterpret_cast<Fn>(Address(GameData::Dialog::BaseConstructor))(dialog);
    }

    bool DialogLoad(void* dialog)
    {
        using Fn = bool(__thiscall*)(void*);
        return reinterpret_cast<Fn>(Address(GameData::Dialog::Load))(dialog);
    }

    int DialogDoModal(void* dialog, uint32_t flags)
    {
        using Fn = int(__thiscall*)(void*, uint32_t);
        return reinterpret_cast<Fn>(Address(GameData::Dialog::DoModal))(dialog, flags);
    }

    bool BaseDialogButton(void* dialog, uint32_t buttonId)
    {
        using Fn = bool(__thiscall*)(void*, uint32_t);
        return reinterpret_cast<Fn>(Address(GameData::Dialog::BaseButton))(dialog, buttonId);
    }

    void* DialogWindow(void* dialog)
    {
        return *reinterpret_cast<void**>(static_cast<uint8_t*>(dialog) + GameData::Dialog::WindowOffset);
    }

    void* const* TemplateDialogVtable()
    {
        return reinterpret_cast<void* const*>(Address(GameData::Template::Vtable));
    }

    void* TemplateDialogSecondVtable()
    {
        return reinterpret_cast<void*>(Address(GameData::Template::SecondVtable));
    }

    void* BaseDialogAttach()
    {
        return reinterpret_cast<void*>(Address(GameData::Dialog::BaseAttach));
    }

    void* MakeString(const char* text)
    {
        size_t size = Pick(GameData::String::Size);
        auto* string = static_cast<uint8_t*>(New(size));
        if (!string)
            return nullptr;
        std::memset(string, 0, size);
        if (CurrentVersion() == Version::Ultimate)
        {
            using Constructor = void*(__thiscall*)(void*);
            reinterpret_cast<Constructor>(Address(GameData::String::Constructor))(string);
        }
        else
        {
            *reinterpret_cast<uintptr_t*>(string) = Address(GameData::String::Vtable);
            *reinterpret_cast<uint32_t*>(string + GameData::String::LegacyCapacityOffset) =
                GameData::String::LegacyInlineCapacity;
        }
        CallVirtual<uint32_t>(string, GameData::String::AddRef.slot);
        CallVirtual<void>(string, GameData::String::FromChar.slot, text ? text : "");
        return string;
    }

    void ReleaseString(void* text)
    {
        if (text)
            CallVirtual<uint32_t>(text, GameData::String::Release.slot);
    }

    const char* StringText(void* text)
    {
        if (!text)
            return nullptr;
        return CallVirtual<const char*>(text, GameData::String::ToChar.slot);
    }

    void* GetChild(void* window, uint32_t childId, uint32_t interfaceId)
    {
        if (!window)
            return nullptr;
        void* child = nullptr;
        if (!CallVirtual<bool>(window, GameData::Window::GetChildAsSlot, childId, interfaceId, &child))
            return nullptr;
        return child;
    }

    void AddRef(void* object)
    {
        if (object)
            CallVirtual<uint32_t>(object, GameData::Interface::AddRefSlot);
    }

    bool IsWindowAttached(void* window)
    {
        void* root = RootWindow();
        for (void* current = window; current; current = CallVirtual<void*>(current, GameData::Window::Parent.slot))
        {
            if (current == root)
                return true;
        }
        return false;
    }

    void Release(void* object)
    {
        if (object)
            CallVirtual<uint32_t>(object, GameData::Interface::ReleaseSlot);
    }

    bool SetChildText(void* window, uint32_t childId, const char* text)
    {
        void* textControl = GetChild(window, childId, GameData::Text::Interface);
        if (!textControl)
        {
            Log("Text control %08X not found", childId);
            return false;
        }
        if (!SlotIs(textControl, GameData::Text::SetCaption.slot, GameData::Text::SetCaption.rva))
        {
            Log("Control %08X is not a plain text control", childId);
            Release(textControl);
            return false;
        }

        void* caption = MakeString(text);
        if (caption)
        {
            CallVirtual<void>(textControl, GameData::Text::SetCaption.slot, caption);
            ReleaseString(caption);
        }
        Release(textControl);
        return caption != nullptr;
    }


    //adds the ability for lua to add tooltips for Button & Tip controls on run time, without needing to rebuild its existing window.
    bool SetChildTip(void* window, uint32_t childId, const char* text)
    {
        void* button = GetChild(window, childId, GameData::Button::Interface);
        if (!button)
        {
            Log("Button %08X not found", childId);
            return false;
        }
        if (!SlotIs(button, GameData::Button::SetTipText.slot, GameData::Button::SetTipText.rva))
        {
            Log("Control %08X is not a plain button", childId);
            Release(button);
            return false;
        }

        void* tip = MakeString(text);
        if (tip)
        {
            CallVirtual<bool>(button, GameData::Button::SetTipText.slot, tip);
            ReleaseString(tip);
        }
        Release(button);
        return tip != nullptr;
    }

    bool SetChildVisible(void* window, uint32_t childId, bool visible)
    {
        void* child = GetChild(window, childId, GameData::Window::Interface);
        if (!child)
        {
            Log("Window %08X not found", childId);
            return false;
        }

        bool ok = SlotIs(child, GameData::Window::SetFlag.slot, GameData::Window::SetFlag.rva) || SlotIs(child, GameData::Window::SetFlag.slot, GameData::Window::ButtonSetFlag) ||
            SlotIs(child, GameData::Window::SetFlag.slot, GameData::Window::TextEditSetFlag);
        if (ok)
            CallVirtual<uint32_t>(child, GameData::Window::SetFlag.slot, GameData::Window::FlagVisible, visible);
        else
            Log("Window %08X does not have the expected flag method", childId);

        Release(child);
        return ok;
    }

    bool SetChildArea(void* window, uint32_t childId, const int32_t area[4])
    {
        void* child = GetChild(window, childId, GameData::Window::Interface);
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
        void* manager = reinterpret_cast<Fn>(Address(GameData::WindowManager::Get))();
        if (!manager)
            return nullptr;
        return CallVirtual<void*>(manager, GameData::WindowManager::Root.slot);
    }

    bool AddChildWindow(void* parent, void* child)
    {
        if (!parent || !child)
            return false;
        return CallVirtual<bool>(parent, GameData::Window::AddChild.slot, child);
    }

    void RemoveFromParent(void* window)
    {
        if (!window)
            return;
        void* parent = CallVirtual<void*>(window, GameData::Window::Parent.slot);
        if (parent)
            CallVirtual<bool>(parent, GameData::Window::RemoveChild.slot, window);
    }

    bool GetWindowArea(void* window, int32_t area[4])
    {
        if (!window)
            return false;
        const int32_t* current = CallVirtual<const int32_t*>(window, GameData::Window::Area.slot);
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
        return CallVirtual<void*>(root, GameData::Window::FindRecursive.slot, id);
    }

    uint32_t WindowId(void* window)
    {
        return window ? CallVirtual<uint32_t>(window, GameData::Window::Id.slot) : 0;
    }

    bool IsWindowShown(void* window)
    {
        void* root = RootWindow();
        for (void* current = window; current; current = CallVirtual<void*>(current, GameData::Window::Parent.slot))
        {
            if (!CallVirtual<bool>(current, GameData::Window::HasFlag.slot, GameData::Window::FlagVisible))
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
        for (void* parent = CallVirtual<void*>(window, GameData::Window::Parent.slot); parent && parent != root;
             parent = CallVirtual<void*>(parent, GameData::Window::Parent.slot))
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
        CallVirtual<void*>(window, GameData::Window::ForEachChild.slot, &visitor);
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
        for (void* parent = CallVirtual<void*>(window, GameData::Window::Parent.slot); parent && parent != root;
             parent = CallVirtual<void*>(parent, GameData::Window::Parent.slot))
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

    bool LayerUnderArea(void* window, const int32_t area[4])
    {
        if (!window)
            return false;
        void* parent = CallVirtual<void*>(window, GameData::Window::Parent.slot);
        if (!parent)
            return false;
        OverlapOrder order{ window, { area[0], area[1], area[2], area[3] }, 0, -1, -1 };
        ForEachChild(parent, &FindOverlap, &order);
        if (order.windowIndex < 0)
            return false;
        for (int step = order.windowIndex; step < order.lastIndex; step++)
        {
            if (!CallVirtual<bool>(parent, GameData::Window::MoveChildDown.slot, window))
                return false;
        }
        return true;
    }

    bool RaiseToTop(void* window)
    {
        if (!window)
            return false;
        void* parent = CallVirtual<void*>(window, GameData::Window::Parent.slot);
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
        if (CallVirtual<void*>(window, GameData::Window::Parent.slot))
            RemoveFromParent(window);
        if (!AddChildWindow(root, window))
            return false;
        if (hadArea)
            SetScreenArea(window, area);
        return true;
    }

    bool LayerBelow(void* window, void* other)
    {
        if (!window || !other || window == other)
            return false;
        void* parent = CallVirtual<void*>(other, GameData::Window::Parent.slot);
        if (!parent)
            return false;
        if (CallVirtual<void*>(window, GameData::Window::Parent.slot) != parent)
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
            if (!CallVirtual<bool>(parent, GameData::Window::MoveChildDown.slot, window))
                return false;
        }
        return true;
    }

    void SetWindowArea(void* window, const int32_t area[4])
    {
        if (window)
            CallVirtual<void>(window, GameData::Window::SetArea.slot, area);
    }

    void SetWindowVisible(void* window, bool visible)
    {
        if (window)
            CallVirtual<uint32_t>(window, GameData::Window::SetFlag.slot, GameData::Window::FlagVisible, visible);
    }
}
