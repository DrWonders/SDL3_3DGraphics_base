// Check.h
//
// What it does: provides SDL_CHECK, a one line way to call an SDL function
// that returns bool and log a useful message if it fails.
//
// Why you are given it: most SDL functions report failure by returning false
// and leaving the reason in SDL_GetError(). Checking every call by hand is
// tedious, and forgetting to check means errors vanish silently. This is the
// only macro in the framework, because a macro is the only way to capture the
// file name and line number of the call automatically.
//
// When you might open it: module 1, the first time you call an SDL_GPU
// function yourself.
//
// Usage:
//     if (!SDL_CHECK(SDL_SubmitGPUCommandBuffer(cmd))) { ... }
//     SDL_CHECK(SDL_SetGPUSwapchainParameters(device, window, ...));
//
// SDL_CHECK gives back the same true or false the call returned, so you can
// either test it or ignore it. The message is formatted as file(line), which
// Visual Studio lets you double click in the Output window.

#pragma once

#include <SDL3/SDL.h>

inline bool CheckSDLResult(bool succeeded, const char* call, const char* file, int line)
{
    if (!succeeded)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s(%d): %s failed: %s", file, line, call, SDL_GetError());
    }
    return succeeded;
}

#define SDL_CHECK(call) CheckSDLResult((call), #call, __FILE__, __LINE__)
