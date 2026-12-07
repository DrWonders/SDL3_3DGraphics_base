// Assets.h
//
// What it does: turns a path like "shaders/Triangle.vert.hlsl" into a full
// path on disk that works however the program was started.
//
// Why you are given it: a relative path is resolved against the "current
// working directory", which changes depending on whether you start the
// program from Visual Studio, by double clicking it, or from a terminal. That
// causes "file not found" bugs that teach nothing about graphics, so the
// framework resolves paths for you.
//
// When you might open it: the OBJ loading and texture modules, when you load
// your first files from the assets folder.
//
// Where files come from:
//   Debug builds:   the project's source folder, so edits are seen at once.
//   Release builds: the folder containing the executable, where the build
//                   copies the shaders and assets folders.

#pragma once

#include <string>

// A namespace groups related functions under one name, so a call reads as
// Assets::Path(...) and cannot clash with anything else called Path. There is
// no state to keep, so a namespace suits this better than a class.
namespace Assets
{
    // Returns the full path for a path relative to the project root, for
    // example Assets::Path("assets/cube.obj"). Always use forward slashes.
    std::string Path(const std::string& relativePath);
}
