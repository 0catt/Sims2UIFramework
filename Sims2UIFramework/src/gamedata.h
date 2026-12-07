#pragma once

#include <cstdint>
#include <iterator>

namespace GameData
{
    struct Method
    {
        int slot;
        uintptr_t rva;
    };

    struct MethodTable
    {
        const char* name;
        uintptr_t vtable;
        const Method* methods;
        int count;
    };

    namespace Button
    {
        constexpr uint32_t Interface = 0x00008810;
        constexpr uintptr_t Vtable = 0x0E53E14;
        constexpr Method IsChecked = { 0x20 / 4, 0x0936036 };
        constexpr Method SetChecked = { 0x24 / 4, 0x093620F };
        constexpr Method Methods[] = { IsChecked, SetChecked };
    }

    namespace List
    {
        constexpr uint32_t Interface = 0x4132242B;
        constexpr uintptr_t Vtable = 0x0E56E6C;
        constexpr Method RemoveAll = { 0x18 / 4, 0x095562D };
        constexpr Method Insert = { 0x1C / 4, 0x0955307 };
        constexpr Method SetSelection = { 0x2C / 4, 0x09560CA };
        constexpr Method GetSelection = { 0x34 / 4, 0x01457D0 };
        constexpr Method Count = { 0x7C / 4, 0x024BDE0 };
        constexpr Method Methods[] = { RemoveAll, Insert, SetSelection, GetSelection, Count };
    }

    namespace Slider
    {
        constexpr uint32_t Interface = 0x21325207;
        constexpr uintptr_t Vtable = 0x0E5761C;
        constexpr Method GetValue = { 0x10 / 4, 0x0957FA3 };
        constexpr Method SetValue = { 0x14 / 4, 0x0958268 };
        constexpr Method SetMin = { 0x18 / 4, 0x09581B4 };
        constexpr Method SetMax = { 0x20 / 4, 0x095818E };
        constexpr Method Methods[] = { GetValue, SetValue, SetMin, SetMax };
    }

    namespace TextEdit
    {
        constexpr uint32_t Interface = 0x231A1C57;
        constexpr uintptr_t Vtable = 0x0E56404;
        constexpr Method GetText = { 0xC0 / 4, 0x01C1C80 };
        constexpr Method SetText = { 0xCC / 4, 0x09520ED };
        constexpr Method Methods[] = { GetText, SetText };
    }

    namespace Window
    {
        constexpr uint32_t Interface = 0x22BA0121;
        constexpr Method Width = { 49, 0x09317B7 };
        constexpr Method Height = { 50, 0x093174E };
    }

    namespace Image
    {
        constexpr uint32_t Interface = 0xC12CEA13;
        constexpr uintptr_t Vtable = 0x0E54460;
        constexpr Method SetImage = { 4, 0x0937898 };
        constexpr Method Methods[] = { SetImage };
    }

    namespace Thumbnails
    {
        constexpr uintptr_t ServiceManager = 0x020E031;
        constexpr uintptr_t ManagerVtable = 0x0DF5D78;
        constexpr Method GetService = { 4, 0x0147D00 };
        constexpr Method ManagerMethods[] = { GetService };
        constexpr uintptr_t ServiceVtable = 0x0DF3858;
        constexpr Method RenderSimThumbnail = { 11, 0x0729F2E };
        constexpr Method ServiceMethods[] = { RenderSimThumbnail };
        constexpr uint32_t ImageInterface = 0x20732180;
    }

    namespace LuaInterface
    {
        constexpr uintptr_t Vtables[] = { 0x0EA0678, 0x0EA0878 };
        constexpr Method GetTop = { 0x38 / 4, 0x0C77EE0 };
        constexpr Method SetTop = { 0x3C / 4, 0x0C797C0 };
        constexpr Method PushValue = { 0x40 / 4, 0x0C78FF0 };
        constexpr Method Type = { 0x60 / 4, 0x0C79CF0 };
        constexpr Method ToInteger = { 0xA4 / 4, 0x0C79B30 };
        constexpr Method ToBoolean = { 0xAC / 4, 0x0C799C0 };
        constexpr Method ToString = { 0xB0 / 4, 0x0C79BB0 };
        constexpr Method PushNil = { 0xC8 / 4, 0x0C78EB0 };
        constexpr Method PushNumber = { 0xCC / 4, 0x0C78EF0 };
        constexpr Method PushString = { 0xD4 / 4, 0x0C78F50 };
        constexpr Method PushBoolean = { 0xDC / 4, 0x0C78CE0 };
        constexpr Method Register = { 0x150 / 4, 0x0C79300 };
        constexpr Method Ref = { 0x160 / 4, 0x0C792B0 };
        constexpr Method PushRef = { 0x164 / 4, 0x0C77D10 };
        constexpr Method Unref = { 0x168 / 4, 0x0C79D90 };
        constexpr Method Methods[] = { GetTop, SetTop, PushValue, Type, ToInteger, ToBoolean, ToString, PushNil,
                                       PushNumber, PushString, PushBoolean, Register, Ref, PushRef, Unref };
    }

    namespace ScriptService
    {
        constexpr uintptr_t Vtable = 0x0E47FF8;
        constexpr Method ParseFile = { 6, 0x085B704 };
        constexpr Method ParseKey = { 7, 0x085B73D };
        constexpr Method Methods[] = { ParseFile, ParseKey };
    }

    namespace Resources
    {
        constexpr uintptr_t GetManager = 0x020DEB5;
        constexpr uintptr_t GetDirector = 0x01AE18D;
        constexpr uint32_t ImageType = 0x856DDBAC;

        constexpr uintptr_t ManagerVtable = 0x0E60274;
        constexpr Method RegisterPackage = { 27, 0x01E36E0 };
        constexpr Method ManagerMethods[] = { RegisterPackage };

        constexpr uintptr_t DirectorVtable = 0x0D9B84C;
        constexpr Method GetClassObject = { 3, 0x0145702 };
        constexpr Method DirectorMethods[] = { GetClassObject };

        constexpr uint32_t PackageClass = 0x086D4A89;
        constexpr uint32_t PackageInterface = 0x656B8F0C;
        constexpr uintptr_t PackageVtable = 0x0E5FD48;
        constexpr Method PackageInit = { 3, 0x01D3DBC };
        constexpr Method PackageSetPath = { 12, 0x01D450D };
        constexpr Method PackageMethods[] = { PackageInit, PackageSetPath };
    }

    constexpr MethodTable Tables[] = {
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
