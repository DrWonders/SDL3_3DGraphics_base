// WindowsVersion.h
//
// What it does: declares WindowsVersion::Describe, which reports the
// version of Windows for the doctor's report.
//
// Why it is separate: see WindowsVersion.cpp, the only file in the project
// that includes windows.h.
//
// When you might open it: never, unless the reported version looks wrong.

#pragma once

#include <string>

namespace WindowsVersion
{
    // Returns a description such as "Windows 11 (10.0.26100)".
    std::string Describe();
}
