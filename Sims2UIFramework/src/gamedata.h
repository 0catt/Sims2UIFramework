#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace GameData
{
    template <typename T>
    struct PerVersion
    {
        T legacy;
        T ultimate;
        T legacy189;
    };

    using Rva = PerVersion<uintptr_t>;

    struct Method
    {
        int slot;
        Rva rva;
    };

    struct MethodTable
    {
        const char* name;
        Rva vtable;
        const Method* methods;
        int count;
    };

    struct Signature
    {
        const char* name;
        uintptr_t rva;
        const char* bytes;
    };

    constexpr Rva GameNew = { 0x0824632, 0x0A5BC0B, 0x09BEEB7 };
    constexpr Rva RegisterSimulatorLua = { 0x056E280, 0x0511470, 0x056E4B0 };
    constexpr Rva LuaPCall = { 0x0C7E3A0, 0x0CCF3E0, 0x0E189C0 };

    namespace Signatures
    {
        namespace Legacy
        {
            constexpr Signature Hook = {
                "RegisterSimulatorLua", 0x056E280, "56 8B 74 24 08 32 C0 85 F6 0F 84 D8 06 00 00 8B 06 8B CE 53 57 FF 50 10"
            };

            constexpr Signature Code[] = {
                { "LuaPCall", 0x0C7E3A0, "8B 4C 24 10 83 EC 08 56 8B 74 24 10 85 C9 75 04 33 D2 EB 1C 7E 0B C1 E1" },
                { "GameNew", 0x0824632, "55 8B EC EB 0D FF 75 08 E8 52 E4 01 00 59 85 C0 74 0F FF 75 08 E8 23 D4" },
                { "BaseDialogCtor", 0x07BAA07, "B8 ?? ?? ?? ?? E8 9F 9E 06 00 51 56 8B F1 89 75 F0 E8 03 2F 3B 00 33 C0 89 46 08 8B 4D F4 C7 06" },
                { "DialogLoad", 0x07BAAC4, "B8 ?? ?? ?? ?? E8 E2 9D 06 00 51 53 56 57 8B F9 33 DB 8D 77 0C 8B 0E 85 C9 74 07 89 1E 8B 01 FF" },
                { "DialogDoModal", 0x07BAA5C, "53 56 8B F1 33 DB 39 5E 08 74 52 38 5E 10 75 4D 57 E8 64 B1 20 00 8B F8 85 FF 74 40 C6 46 10 01" },
                { "BaseDialogAttach", 0x07B2617, "56 FF 74 24 08 8D 71 08 8B CE E8 5A FA 98 FF 83 3E 00 5E 0F 95 C0 C2 08" },
                { "BaseDialogButton", 0x07B24F0, "81 7C 24 04 11 11 11 11 74 15 81 7C 24 04 22 22 22 22 74 04 32 C0 EB 0C 8B 01 FF 50 70 EB 05 8B" },
                { "BaseNotification", 0x07B2630, "8B 54 24 08 81 7A 04 F6 59 72 28 74 04 32 C0 EB 08 8B 01 FF 72 08 FF 50 68" },
                { "TemplateLayoutId", 0x06CA3A6, "B8 00 32 ED FE C3" },
                { "GetMainToolbar", 0x020DE51, "55 8B EC 51 A1 ?? ?? ?? ?? 85 C0 75 1C 8D 4D FC E8 50 FE FF FF 8D 4D FC" },
                { "TemplateDestructor", 0x06C96E1, "56 8B F1 E8 38 FD FF FF F6 44 24 08 01 74 0A 6A 1C 56 E8 2C AF 15 00 59 59 8B C6 5E" },
                { "TemplateButton", 0x07BFF11, "81 7C 24 04 00 20 00 00 0F 85 D1 25 FF FF E8 05 00 00 00 B0" },
                { "UIServiceManager", 0x020E031, "55 8B EC 51 A1 ?? ?? ?? ?? 85 C0 75 1C 8D 4D FC E8" },
                { "WindowManager", 0x09C5BD6, "55 8B EC 51 A1 ?? ?? ?? ?? 85 C0 75 1D 8D 4D FC E8" },
                { "RenderSimThumbnail", 0x0729F2E, "B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 EC 3C 53 56 57 8B D9 E8" },
                { "NeighborhoodService", 0x020DDE0, "A1 ?? ?? ?? ?? 85 C0 75 11 E8 0D 00 00 00 8B C8 8B 10 FF 52 5C A3 ?? ?? ?? ?? C3" },
                { "GetLotName", 0x0473F50, "8B 44 24 0C 85 C0 75 0C E8 ?? ?? ?? ?? 8B C8 8B 10 FF 52 18 8B 10 8B C8 56 57 FF 52 20" },
            };
        }

        namespace Legacy189 // game version 1.18.0.189
        {
            constexpr Signature Hook = {
                "RegisterSimulatorLua", 0x056E4B0, "56 8B 74 24 08 32 C0 85 F6 0F 84 D8 06 00 00 8B 06 8B CE 53 57 FF 50 10"
            };

            constexpr Signature Code[] = {
                { "LuaPCall", 0x0E189C0, "8B 4C 24 10 83 EC 08 56 8B 74 24 10 85 C9 75 04 33 D2 EB 1C 7E 0B C1 E1" },
                { "GameNew", 0x09BEEB7, "55 8B EC EB 0D FF 75 08 E8 9A 05 02 00 59 85 C0 74 0F FF 75 08 E8 FE D7" },
                { "BaseDialogCtor", 0x07BAC37, "B8 ?? ?? ?? ?? E8 F3 44 20 00 51 56 8B F1 89 75 F0 E8 F3 E4 54 00 33 C0 89 46 08 8B 4D F4 C7 06" },
                { "DialogLoad", 0x07BACF4, "B8 ?? ?? ?? ?? E8 36 44 20 00 51 53 56 57 8B F9 33 DB 8D 77 0C 8B 0E 85 C9 74 07 89 1E 8B 01 FF" },
                { "DialogDoModal", 0x07BAC8C, "53 56 8B F1 33 DB 39 5E 08 74 52 38 5E 10 75 4D 57 E8 74 67 3A 00 8B F8 85 FF 74 40 C6 46 10 01" },
                { "BaseDialogAttach", 0x07B2847, "56 FF 74 24 08 8D 71 08 8B CE E8 FA FA 98 FF 83 3E 00 5E 0F 95 C0 C2 08" },
                { "BaseDialogButton", 0x07B2720, "81 7C 24 04 11 11 11 11 74 15 81 7C 24 04 22 22 22 22 74 04 32 C0 EB 0C 8B 01 FF 50 70 EB 05 8B" },
                { "BaseNotification", 0x07B2860, "8B 54 24 08 81 7A 04 F6 59 72 28 74 04 32 C0 EB 08 8B 01 FF 72 08 FF 50 68" },
                { "TemplateLayoutId", 0x06CA5D8, "B8 00 32 ED FE C3" },
                { "GetMainToolbar", 0x020E121, "55 8B EC 51 A1 ?? ?? ?? ?? 85 C0 75 1C 8D 4D FC E8 50 FE FF FF 8D 4D FC" },
                { "TemplateDestructor", 0x06C9913, "56 8B F1 E8 38 FD FF FF F6 44 24 08 01 74 0A 6A 1C 56 E8 7F 55 2F 00 59 59 8B C6 5E" },
                { "TemplateButton", 0x07C0141, "81 7C 24 04 00 20 00 00 0F 85 D1 25 FF FF E8 05 00 00 00 B0" },
                { "UIServiceManager", 0x020E301, "55 8B EC 51 A1 ?? ?? ?? ?? 85 C0 75 1C 8D 4D FC E8" },
                { "WindowManager", 0x0B61416, "55 8B EC 51 A1 ?? ?? ?? ?? 85 C0 75 1D 8D 4D FC E8" },
                { "RenderSimThumbnail", 0x072A16E, "B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 EC 3C 53 56 57 8B D9 E8" },
                { "NeighborhoodService", 0x020E0B0, "A1 ?? ?? ?? ?? 85 C0 75 11 E8 0D 00 00 00 8B C8 8B 10 FF 52 5C A3 ?? ?? ?? ?? C3" },
                { "GetLotName", 0x0474220, "8B 44 24 0C 85 C0 75 0C E8 ?? ?? ?? ?? 8B C8 8B 10 FF 52 18 8B 10 8B C8 56 57 FF 52 20" },
            };
        }

        namespace Ultimate
        {
            constexpr Signature Hook = {
                "RegisterSimulatorLua", 0x0511470, "56 8B 74 24 08 32 C0 85 F6 0F 84 10 05 00 00 8B 06 57 8B CE FF 50 10 8B"
            };

            namespace Standalone
            {
                constexpr Signature LuaLoad = {
                    "LuaLoad", 0x0CCF450, "8B 44 24 10 83 EC 14 85 C0 75 05 B8 ?? ?? ?? ?? 8B 4C 24 1C 50 8B 44 24 24 50 51 8D 54 24 0C 52"
                };
                constexpr Signature LuaPushLString = {
                    "LuaPushLString", 0x0CCEDD0, "56 8B 74 24 08 8B 46 10 8B 48 24 3B 48 20 57 72 09 56 E8 19 AD 00 00 83 C4 04"
                };
                constexpr Signature GetGameState = {
                    "GetGameState", 0x0399B65, "A1 ?? ?? ?? ?? 85 C0 75 11 E8 9A FE FF FF 8B 10 8B C8 FF 52 5C"
                };
                constexpr Signature GetComDirectory = {
                    "GetComDirectory", 0x001CDFD, "A1 ?? ?? ?? ?? E9 4F 88 FE FF"
                };
                constexpr Signature All[] = { LuaLoad, LuaPushLString, GetGameState, GetComDirectory };
            }

            constexpr Signature Code[] = {
                { "LuaPCall", 0x0CCF3E0, "8B 44 24 10 83 EC 08 85 C0 56 8B 74 24 10 75 04 33 C9 EB 1A 7E 0C 8B 4E" },
                { "GameNew", 0x0A5BC0B, "56 8B 74 24 08 EB 10 56 E8 A5 75 00 00 85 C0 59 75 05 E8 12 00 00 00 56" },
                { "BaseDialogCtor", 0x01E67E1, "E9 AF E5 E1 FF E8 81 60 87 00 51 56 8B F1 E8 93 28 FE FF 8B 4C 24 08 C7" },
                { "DialogLoad", 0x01E682E, "B8 ?? ?? ?? ?? E8 34 60 87 00 51 51 53 56 57 8B F9 8D 77 0C 6A 01 8B CE" },
                { "DialogDoModal", 0x01E6771, "55 8B EC 51 53 56 33 DB 8B F1 39 5E 08 89 5D FC 74 52 38 5E 10 75 4D 57" },
                { "BaseDialogAttach", 0x01C93CD, "56 FF 74 24 08 8D 71 08 8B CE E8 F5 3A F4 FF 33 C0 39 06 5E 0F 95 C0 C2" },
                { "BaseDialogButton", 0x01C93A6, "81 7C 24 04 11 11 11 11 74 15 81 7C 24 04 22 22 22 22 74 04 32 C0 EB 0C" },
                { "BaseNotification", 0x01C9389, "8B 44 24 08 81 78 04 F6 59 72 28 74 04 32 C0 EB 09 8B 40 08 8B 11 50 FF" },
                { "TemplateLayoutId", 0x00A4FDF, "B8 00 32 ED FE C3" },
                { "TemplateDestructor", 0x00A4FFD, "56 8B F1 E8 14 00 00 00 F6 44 24 08 01 74 07 56 E8 5A 01 A6 00 59 8B C6" },
                { "TemplateButton", 0x01F8D34, "81 7C 24 04 00 20 00 00 74 05 E9 63 06 FD FF E8 67 FF FF FF B0 01 C2 04" },
                { "UIServiceManager", 0x0399B0F, "55 8B EC 51 83 3D ?? ?? ?? ?? 00 75 17 8D 4D FC E8 75 1E CA FF 8B 00 8D" },
                { "WindowManager", 0x0AC1DEE, "55 8B EC 51 83 3D ?? ?? ?? ?? 00 75 18 8D 4D FC E8 47 5C 56 FF 8B 45 FC" },
                { "RenderSimThumbnail", 0x0040E50, "B8 ?? ?? ?? ?? E8 12 BA A1 00 83 EC 3C 53 56 8B F1 57 89 75 E8 E8 FB 8C" },
                { "GetMainToolbar", 0x0399A38, "55 8B EC 51 83 3D ?? ?? ?? ?? 00 75 17 8D 4D FC E8 AD FE FF FF 8B 00 8D" },
                { "StringConstructor", 0x0004E47, "56 8B F1 8D 4E 04 E8 0B FF FF FF 83 66 10 00 C7 06 ?? ?? ?? ?? 8B C6 5E" },
                { "NeighborhoodService", 0x0399B65, "A1 ?? ?? ?? ?? 85 C0 75 11 E8 9A FE FF FF 8B 10 8B C8 FF 52 5C A3 ?? ?? ?? ?? C3" },
                { "GetLotName", 0x0447970, "8B 44 24 0C 85 C0 75 0C E8 ?? ?? ?? ?? 8B 10 8B C8 FF 52 18 8B 10 53 56 57 8B C8 FF 52 20" },
            };
        }
    }

    namespace Globals 
    {
        constexpr Rva Get = { 0x020DDFB, 0x0399A0D, 0x020E0CB };
        constexpr int SimulatorSlot = 3; // the value that returns the simulator for SimulationReady()
    }

    namespace Interface
    {
        constexpr int AddRefSlot = 1;
        constexpr int ReleaseSlot = 2;
    }

    namespace String
    {
        constexpr Rva Vtable = { 0x0D9B470, 0x0EF46F0, 0x0F4A510 };
        constexpr Rva Constructor = { 0, 0x0004E47, 0 };
        constexpr PerVersion<size_t> Size = { 0x20, 0x14, 0x20 };
        constexpr size_t LegacyCapacityOffset = 0x18;
        constexpr uint32_t LegacyInlineCapacity = 0xF;
        constexpr Method AddRef = { 1, { 0x018E960, 0x01B9B92, 0x018EC10 } };
        constexpr Method Release = { 2, { 0x01AD37A, 0x000CCC9, 0x01AD64A } };
        constexpr Method FromChar = { 4, { 0x01ACF84, 0x000E018, 0x01AD254 } };
        constexpr Method ToChar = { 5, { 0x01ACD4F, 0x000FE7B, 0x01AD01F } };
        constexpr Method Methods[] = { AddRef, Release, FromChar, ToChar };
    }

    namespace Dialog
    {
        constexpr Rva BaseConstructor = { 0x07BAA07, 0x01E67E1, 0x07BAC37 };
        constexpr Rva Load = { 0x07BAAC4, 0x01E682E, 0x07BACF4 };
        constexpr Rva DoModal = { 0x07BAA5C, 0x01E6771, 0x07BAC8C };
        constexpr Rva BaseAttach = { 0x07B2617, 0x01C93CD, 0x07B2847 };
        constexpr Rva BaseButton = { 0x07B24F0, 0x01C93A6, 0x07B2720 };
        constexpr size_t Size = 0x1C;
        constexpr size_t WindowOffset = 0x8;
        constexpr size_t SecondVtableOffset = 0x14;
        constexpr size_t ParentOffset = 0x18;
        constexpr uint32_t ModalFlags = 0x100;
        constexpr uint32_t CloseButton = 0x22222222;
    }

    namespace Template
    {
        constexpr Rva Vtable = { 0x0DECF0C, 0x0DDFDE0, 0x0F9BF9C };
        constexpr Rva SecondVtable = { 0x0DECF8C, 0x0DDFDCC, 0x0F9C01C };
        constexpr int VtableSlots = 31;
        constexpr int DoMessageSlot = 3;
        constexpr Method Destructor = { 5, { 0x06C96E1, 0x00A4FFD, 0x06C9913 } };
        constexpr Method Attach = { 6, { 0x07C001B, 0x01F8B9A, 0x07C024B } };
        constexpr Method OnNotification = { 13, { 0x07B2630, 0x01C9389, 0x07B2860 } };
        constexpr Method LayoutId = { 25, { 0x06CA3A6, 0x00A4FDF, 0x06CA5D8 } };
        constexpr Method OnButton = { 26, { 0x07BFF11, 0x01F8D34, 0x07C0141 } };
        constexpr Method Methods[] = { Destructor, Attach, OnNotification, LayoutId, OnButton };
    }

    namespace Notification
    {
        constexpr uint32_t ButtonClick = 0x287259F6;
        constexpr uint32_t ButtonCheck = 0x287259F7;
        constexpr uint32_t ButtonPress = 0x287259F8;
        constexpr uint32_t ButtonHover = 0x287259F9;
        constexpr uint32_t SliderRelease = 0x887113A4;
        constexpr uint32_t ListSelect = 0x08710E0F;
        constexpr uint32_t ListOther = 0x08710E10;
        constexpr uint32_t ComboSelect = 0xE8711255;
        constexpr uint32_t OptionSelect = 0x88710F1C;
        constexpr uint32_t SliderChange = 0x887113A3;
        constexpr uint32_t ScrollChange = 0x4B42DCC7;
        constexpr uint32_t ScrollRelease = 0x4B42DCC8;
        constexpr uint32_t MouseMove = 0xC89155E3;
    }

    namespace Text
    {
        constexpr uint32_t Interface = 0x212CDC1F;
        constexpr Method SetCaption = { 4, { 0x094A4C1, 0x02FEEE4, 0x0AE5CF1 } };
    }

    namespace WindowManager
    {
        constexpr Rva Get = { 0x09C5BD6, 0x0AC1DEE, 0x0B61416 };
        constexpr Rva Vtable = { 0x0E5B240, 0x0E127B0, 0x1032A50 };
        constexpr Method Root = { 3, { 0x01674D0, 0x032FFE3, 0x0167780 } };
        constexpr Method Methods[] = { Root };
    }

    namespace Button
    {
        constexpr uint32_t Interface = 0x00008810;
        constexpr Rva Vtable = { 0x0E53E14, 0x0E0BEA0, 0x102B624 };
        constexpr Method IsChecked = { 0x20 / 4, { 0x0936036, 0x02F93AB, 0x0AD1866 } };
        constexpr Method SetChecked = { 0x24 / 4, { 0x093620F, 0x02FAB8A, 0x0AD1A3F } };
        constexpr Method SetTipText = { 0x8C / 4, { 0x09365F2, 0x02F912A, 0x0AD1E22 } };
        constexpr Method Methods[] = { IsChecked, SetChecked, SetTipText };
    }

    namespace List
    {
        constexpr uint32_t Interface = 0x4132242B;
        constexpr Rva Vtable = { 0x0E56E6C, 0x0E0ED40, 0x102E67C };
        constexpr Method RemoveAll = { 0x18 / 4, { 0x095562D, 0x0315AAD, 0x0AF0E5D } };
        constexpr Method Insert = { 0x1C / 4, { 0x0955307, 0x0315106, 0x0AF0B37 } };
        constexpr Method SetSelection = { 0x2C / 4, { 0x09560CA, 0x0313B7B, 0x0AF18FA } };
        constexpr Method GetSelection = { 0x34 / 4, { 0x01457D0, 0x07F9492, 0x0145AA0 } };
        constexpr Method Count = { 0x7C / 4, { 0x024BDE0, 0x002EAB7, 0x024C090 } };
        constexpr int Append = -2;
        constexpr Method Methods[] = { RemoveAll, Insert, SetSelection, GetSelection, Count };
    }

    namespace Slider
    {
        constexpr uint32_t Interface = 0x21325207;
        constexpr Rva Vtable = { 0x0E5761C, 0x0E120F8, 0x102EE2C };
        constexpr Method GetValue = { 0x10 / 4, { 0x0957FA3, 0x032CC83, 0x0AF37D3 } };
        constexpr Method SetValue = { 0x14 / 4, { 0x0958268, 0x032CCA9, 0x0AF3A98 } };
        constexpr Method SetMin = { 0x18 / 4, { 0x09581B4, 0x032CDDC, 0x0AF39E4 } };
        constexpr Method SetMax = { 0x20 / 4, { 0x095818E, 0x032CE02, 0x0AF39BE } };
        constexpr Method Methods[] = { GetValue, SetValue, SetMin, SetMax };
    }

    namespace Scrollbar
    {
        constexpr uint32_t Interface = 0x4B42DA53;
        constexpr Rva Vtable = { 0x0E57CA4, 0x0E11A58, 0x102F4B4 };
        constexpr uint32_t FlagNotify = 0x4000;
        constexpr Method SetValue = { 0x18 / 4, { 0x095B015, 0x032A1A1, 0x0AF6845 } };
        constexpr Method GetValue = { 0x20 / 4, { 0x0147A30, 0x00FE7B, 0x0147D00 } };
        constexpr Method SetMin = { 0x24 / 4, { 0x095AF83, 0x032A231, 0x0AF67B3 } };
        constexpr Method SetMax = { 0x2C / 4, { 0x095AF50, 0x032A264, 0x0AF6780 } };
        constexpr Method SetVisibleRange = { 0x34 / 4, { 0x095B089, 0x032A8C6, 0x0AF68B9 } };
        constexpr Method Methods[] = { SetValue, GetValue, SetMin, SetMax, SetVisibleRange };
    }

    namespace TextEdit
    {
        constexpr uint32_t Interface = 0x231A1C57;
        constexpr Rva Vtable = { 0x0E56404, 0x0E0DEF8, 0x102DC14 };
        constexpr Method GetText = { 0xC0 / 4, { 0x01C1C80, 0x07FF60D, 0x01C1F50 } };
        constexpr Method SetText = { 0xCC / 4, { 0x09520ED, 0x0311686, 0x0AED91D } };
        constexpr Method Methods[] = { GetText, SetText };
    }

    namespace Toolbar
    {
        constexpr Rva GetMain = { 0x020DE51, 0x0399A38, 0x020E121 };
        constexpr int SetPaused = 17;
    }

    namespace Window
    {
        constexpr uint32_t Interface = 0x22BA0121;
        constexpr Rva Vtable = { 0x0E52F54, 0x0E0A7A8, 0x102A764 };
        constexpr uint32_t FlagVisible = 0x1;
        constexpr int GetChildAsSlot = 45;
        constexpr Method Width = { 49, { 0x09317B7, 0x02EF6EC, 0x0ACCFE7 } };
        constexpr Method Height = { 50, { 0x093174E, 0x02EF6FB, 0x0ACCF80 } };
        constexpr Method Parent = { 11, { 0x01DFF70, 0x0A852B8, 0x01E0250 } };
        constexpr Method AddChild = { 19, { 0x093061A, 0x02F3069, 0x0ACBE5A } };
        constexpr Method RemoveChild = { 20, { 0x09307CC, 0x02F306E, 0x0ACC00C } };
        constexpr Method MoveChildDown = { 34, { 0x09307D1, 0x02F268D, 0x0ACC011 } };
        constexpr Method FindRecursive = { 39, { 0x0931546, 0x02F2A20, 0x0ACCD78 } };
        constexpr Method ForEachChild = { 40, { 0x0931405, 0x02F2B9A, 0x0ACCC37 } };
        constexpr Method Area = { 56, { 0x0931190, 0x02EF7BF, 0x082C030 } };
        constexpr Method SetArea = { 63, { 0x062AB36, 0x0146497, 0x062AD66 } };
        constexpr Method Id = { 78, { 0x0149CF0, 0x07FF611, 0x0149FC0 } };
        constexpr Method HasFlag = { 82, { 0x0931733, 0x02EFBC2, 0x0ACCF65 } };
        constexpr Method SetFlag = { 83, { 0x0932C88, 0x02F1FFC, 0x0ACE4B8 } };
        constexpr Rva ButtonSetFlag = { 0x093621D, 0x02FA059, 0x0AD1A4D };
        constexpr Rva TextEditSetFlag = { 0x09514E0, 0x030CF55, 0x0AECD10 };
        constexpr Method Methods[] = { Parent, AddChild, RemoveChild, MoveChildDown, FindRecursive, ForEachChild, Area,
                                       SetArea, Id, HasFlag, SetFlag };
    }

    namespace Image
    {
        constexpr uint32_t Interface = 0xC12CEA13;
        constexpr Rva Vtable = { 0x0E54460, 0x0E0C908, 0x102BC70 };
        constexpr Method SetImage = { 4, { 0x0937898, 0x02FE2BB, 0x0AD30C8 } };
        constexpr Method Methods[] = { SetImage };
    }

    namespace Thumbnails
    {
        constexpr Rva ServiceManager = { 0x020E031, 0x0399B0F, 0x020E301 };
        constexpr Rva ManagerVtable = { 0x0DF5D78, 0x0DD6024, 0x0FA4E08 };
        constexpr Method GetService = { 4, { 0x0147D00, 0x032ED44, 0x0147FD0 } };
        constexpr Method ManagerMethods[] = { GetService };
        constexpr Rva ServiceVtable = { 0x0DF3858, 0x0DD8F80, 0x0FA28E8 };
        constexpr Method RenderSimThumbnail = { 11, { 0x0729F2E, 0x0040E50, 0x072A16E } };
        constexpr Method ServiceMethods[] = { RenderSimThumbnail };
        constexpr uint32_t ImageInterface = 0x20732180;
    }

    namespace LuaInterface
    {
        constexpr Rva Vtables[] = { { 0x0EA0678, 0x0EE2468, 0x10777E0 }, { 0x0EA0878, 0x0EE2628, 0x10779E0 } };
        constexpr size_t StateOffset = 0x8;
        constexpr size_t InterfaceBeforeState = 0x4;
        constexpr Method GetTop = { 0x38 / 4, { 0x0C77EE0, 0x0CC7A10, 0x0E12500 } };
        constexpr Method SetTop = { 0x3C / 4, { 0x0C797C0, 0x0CC7A50, 0x0E13DE0 } };
        constexpr Method PushValue = { 0x40 / 4, { 0x0C78FF0, 0x0CC7AA0, 0x0E13610 } };
        constexpr Method Type = { 0x60 / 4, { 0x0C79CF0, 0x0CC7D30, 0x0E14310 } };
        constexpr Method ToInteger = { 0xA4 / 4, { 0x0C79B30, 0x0CC82C0, 0x0E14150 } };
        constexpr Method ToBoolean = { 0xAC / 4, { 0x0C799C0, 0x0CC8370, 0x0E13FE0 } };
        constexpr Method ToString = { 0xB0 / 4, { 0x0C79BB0, 0x0CC83C0, 0x0E141D0 } };
        constexpr Method PushNil = { 0xC8 / 4, { 0x0C78EB0, 0x0CC85A0, 0x0E134D0 } };
        constexpr Method PushNumber = { 0xCC / 4, { 0x0C78EF0, 0x0CC85E0, 0x0E13510 } };
        constexpr Method PushString = { 0xD4 / 4, { 0x0C78F50, 0x0CC8680, 0x0E13570 } };
        constexpr Method PushBoolean = { 0xDC / 4, { 0x0C78CE0, 0x0CC8720, 0x0E13300 } };
        constexpr Method Register = { 0x150 / 4, { 0x0C79300, 0x0CC8EB0, 0x0E13920 } };
        constexpr Method Ref = { 0x160 / 4, { 0x0C792B0, 0x0CC9020, 0x0E138D0 } };
        constexpr Method PushRef = { 0x164 / 4, { 0x0C77D10, 0x0CC9070, 0x0E12330 } };
        constexpr Method Unref = { 0x168 / 4, { 0x0C79D90, 0x0CC90C0, 0x0E143B0 } };
        constexpr Method Methods[] = { GetTop, SetTop, PushValue, Type, ToInteger, ToBoolean, ToString, PushNil,
                                       PushNumber, PushString, PushBoolean, Register, Ref, PushRef, Unref };
    }

    namespace ScriptService
    {
        constexpr Rva Vtable = { 0x0E47FF8, 0x0E48B1C, 0x101F848 };
        constexpr Method ParseFile = { 6, { 0x085B704, 0x079C7A9, 0x09F6F54 } };
        constexpr Method ParseKey = { 7, { 0x085B73D, 0x079C7D8, 0x09F6F8D } };
        constexpr Method Methods[] = { ParseFile, ParseKey };
    }

    namespace Neighborhood
    {
        constexpr Rva GetService = { 0x020DDE0, 0x0399B65, 0x020E0B0 };
        constexpr int CurrentSlot = 6;
        constexpr Rva GetLotName = { 0x0473F50, 0x0447970, 0x0474220 };
    }

    namespace Resources
    {
        constexpr Rva GetManager = { 0x020DEB5, 0x0399CCF, 0x020E185 };
        constexpr Rva GetDirector = { 0x01AE18D, 0x000F318, 0x01AE45D };
        constexpr uint32_t ImageType = 0x856DDBAC;

        constexpr Rva ManagerVtable = { 0x0E60274, 0x0E1B6E0, 0x1037A04 };
        constexpr Method RegisterPackage = { 27, { 0x01E36E0, 0x0335380, 0x01E39C0 } };
        constexpr Method ManagerMethods[] = { RegisterPackage };

        constexpr Rva DirectorVtable = { 0x0D9B84C, 0x0DD3D98, 0x0F4A8EC };
        constexpr Method GetClassObject = { 3, { 0x0145702, 0x0008511, 0x01459D2 } };
        constexpr Method DirectorMethods[] = { GetClassObject };

        constexpr uint32_t PackageClass = 0x086D4A89;
        constexpr uint32_t PackageInterface = 0x656B8F0C;
        constexpr Rva PackageVtable = { 0x0E5FD48, 0x0E1A840, 0x10374D8 };
        constexpr Method PackageInit = { 3, { 0x01D3DBC, 0x0331770, 0x01D409C } };
        constexpr Method PackageSetPath = { 12, { 0x01D450D, 0x0331790, 0x01D47ED } };
        constexpr Method PackageMethods[] = { PackageInit, PackageSetPath };
    }

    constexpr MethodTable Tables[] = {
        { "Template dialog", Template::Vtable, Template::Methods, static_cast<int>(std::size(Template::Methods)) },
        { "Game string", String::Vtable, String::Methods, static_cast<int>(std::size(String::Methods)) },
        { "Window manager", WindowManager::Vtable, WindowManager::Methods,
          static_cast<int>(std::size(WindowManager::Methods)) },
        { "Window", Window::Vtable, Window::Methods, static_cast<int>(std::size(Window::Methods)) },
        { "Resource manager", Resources::ManagerVtable, Resources::ManagerMethods,
          static_cast<int>(std::size(Resources::ManagerMethods)) },
        { "COM director", Resources::DirectorVtable, Resources::DirectorMethods,
          static_cast<int>(std::size(Resources::DirectorMethods)) },
        { "Package file", Resources::PackageVtable, Resources::PackageMethods,
          static_cast<int>(std::size(Resources::PackageMethods)) },
        { "UI script service", ScriptService::Vtable, ScriptService::Methods,
          static_cast<int>(std::size(ScriptService::Methods)) },
        { "Button", Button::Vtable, Button::Methods, static_cast<int>(std::size(Button::Methods)) },
        { "List", List::Vtable, List::Methods, static_cast<int>(std::size(List::Methods)) },
        { "Slider", Slider::Vtable, Slider::Methods, static_cast<int>(std::size(Slider::Methods)) },
        { "Scroll bar", Scrollbar::Vtable, Scrollbar::Methods, static_cast<int>(std::size(Scrollbar::Methods)) },
        { "Text edit", TextEdit::Vtable, TextEdit::Methods, static_cast<int>(std::size(TextEdit::Methods)) },
        { "Image", Image::Vtable, Image::Methods, static_cast<int>(std::size(Image::Methods)) },
        { "UI service manager", Thumbnails::ManagerVtable, Thumbnails::ManagerMethods,
          static_cast<int>(std::size(Thumbnails::ManagerMethods)) },
        { "Thumbnail service", Thumbnails::ServiceVtable, Thumbnails::ServiceMethods,
          static_cast<int>(std::size(Thumbnails::ServiceMethods)) },
        { "Lua interface", LuaInterface::Vtables[0], LuaInterface::Methods,
          static_cast<int>(std::size(LuaInterface::Methods)) },
        { "Lua interface (second)", LuaInterface::Vtables[1], LuaInterface::Methods,
          static_cast<int>(std::size(LuaInterface::Methods)) },
    };
}
