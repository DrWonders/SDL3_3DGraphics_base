// WindowsVersion.cpp
//
// What it does: finds out which version of Windows is running, for the
// doctor's report.
//
// Why it is a separate file: SDL has no function for this, so we must ask
// Windows directly, which needs windows.h. The course keeps Windows headers
// out of every other file so the code stays portable, and this is the one
// clearly labelled exception. It is part of the doctor only, not the
// framework.
//
// When you might open it: never, unless the reported version looks wrong.

#include "WindowsVersion.h"

#include <SDL3/SDL.h>

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

// The usual GetVersionEx function deliberately reports an old Windows
// version to programs that do not declare which versions they support.
// RtlGetVersion, in ntdll.dll, always tells the truth.
typedef LONG(WINAPI* RtlGetVersionFunction)(OSVERSIONINFOW*);

std::string WindowsVersion::Describe()
{
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (ntdll == nullptr)
    {
        return "unknown (ntdll.dll not found)";
    }
    RtlGetVersionFunction rtlGetVersion = reinterpret_cast<RtlGetVersionFunction>(GetProcAddress(ntdll, "RtlGetVersion"));
    if (rtlGetVersion == nullptr)
    {
        return "unknown (RtlGetVersion not found)";
    }

    OSVERSIONINFOW info = {};
    info.dwOSVersionInfoSize = sizeof(info);
    if (rtlGetVersion(&info) != 0)
    {
        return "unknown (RtlGetVersion failed)";
    }

    // Windows 11 still reports itself as version 10.0. Build 22000 and later
    // is Windows 11.
    const char* name = "Windows 10";
    if (info.dwMajorVersion == 10 && info.dwBuildNumber >= 22000)
    {
        name = "Windows 11";
    }
    else if (info.dwMajorVersion != 10)
    {
        name = "Windows (older than 10)";
    }

    char text[128];
    SDL_snprintf(text, sizeof(text), "%s (%lu.%lu.%lu)", name,
                 static_cast<unsigned long>(info.dwMajorVersion),
                 static_cast<unsigned long>(info.dwMinorVersion),
                 static_cast<unsigned long>(info.dwBuildNumber));
    return text;
}

#else

std::string WindowsVersion::Describe()
{
    return std::string("not Windows (") + SDL_GetPlatform() + ")";
}

#endif
