#include <windows.h>

#include <cstdio>

#include "../../Sims2UIFramework/src/game.h"
#include "../../Sims2UIFramework/src/log.h"

namespace
{
    uintptr_t PreferredBase(uintptr_t image)
    {
        auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE)
            return 0;
        auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(image + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE)
            return 0;
        return nt->OptionalHeader.ImageBase;
    }
}

int wmain(int argc, wchar_t** argv)
{
    if (argc < 2)
    {
        std::printf("Usage: AddressCheck <path to Sims2EP9.exe: unpacked Legacy 1.18.0.187 or Ultimate 1.17.0.66>\n");
        return 2;
    }

    HMODULE module = LoadLibraryExW(argv[1], nullptr, LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if (!module)
    {
        std::printf("Could not load %ls (error %lu)\n", argv[1], GetLastError());
        return 2;
    }

    uintptr_t image = reinterpret_cast<uintptr_t>(module) & ~static_cast<uintptr_t>(3);
    uintptr_t preferred = PreferredBase(image);
    if (!preferred)
    {
        std::printf("%ls is not a 32-bit executable\n", argv[1]);
        return 2;
    }

    LogToConsole();
    Game::Version version = Game::VersionOf(argv[1]);
    if (version == Game::Version::Unknown)
    {
        std::printf("%ls is not a supported game version\n", argv[1]);
        FreeLibrary(module);
        return 2;
    }
    std::printf("Checking %s\n", Game::VersionName(version));
    Game::UseImage(image, preferred, version);
    bool passed = Game::Init();
    std::printf(passed ? "PASS: every address Sims2UIFramework uses matches\n"
                       : "FAIL: the executable does not match (see above)\n");
    FreeLibrary(module);
    return passed ? 0 : 1;
}
