// GpuDevice.h
//
// What it does: creates the SDL_GPUDevice with the settings this course
// needs.
//
// Why you are given it: choosing a GPU backend and setting creation flags is
// a one off setup task. Getting it wrong gives confusing errors on some
// machines but teaches nothing about rendering.
//
// When you might open it: probably never, unless you are curious which
// settings the course uses, or a computer refuses to create a device.

#pragma once

#include <SDL3/SDL.h>

namespace GpuDevice
{
    // Creates the GPU device. Returns null, and logs why, if it fails. The
    // caller owns the device and must destroy it with SDL_DestroyGPUDevice.
    //
    // debugMode turns on Direct3D 12's validation layer, which checks every
    // GPU call and prints a message when you misuse the API. It is slower, so
    // the framework turns it on in Debug builds only.
    SDL_GPUDevice* Create(bool debugMode);
}
