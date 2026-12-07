// GpuDevice.cpp
//
// What it does: implements GpuDevice::Create, declared in GpuDevice.h.
//
// Why you are given it: see GpuDevice.h.
//
// When you might open it: if the doctor reports that no GPU device could be
// created.

#include "GpuDevice.h"

namespace GpuDevice
{
    SDL_GPUDevice* Create(bool debugMode)
    {
        SDL_PropertiesID properties = SDL_CreateProperties();

        // We only ever give SDL shaders in DXIL format, which only the
        // Direct3D 12 backend accepts, so asking for DXIL alone means SDL
        // always picks Direct3D 12. The course is written and tested against
        // that backend.
        SDL_SetBooleanProperty(properties, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_DXIL_BOOLEAN, true);

        // By default SDL's Direct3D 12 backend needs "resource binding tier
        // 2". Older Intel GPUs (Haswell and Broadwell) only have tier 1. That
        // is fine as long as we use 8 or fewer storage resources at once,
        // which this course always does, so we allow it.
        SDL_SetBooleanProperty(properties, SDL_PROP_GPU_DEVICE_CREATE_D3D12_ALLOW_FEWER_RESOURCE_SLOTS_BOOLEAN, true);

        // The debug layer reports API misuse in the Output window. If
        // Windows' Graphics Tools feature is not installed, SDL prints a
        // warning and carries on without it, so this never stops the program
        // starting.
        SDL_SetBooleanProperty(properties, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, debugMode);

        SDL_GPUDevice* device = SDL_CreateGPUDeviceWithProperties(properties);
        SDL_DestroyProperties(properties);

        if (device == nullptr)
        {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                         "Could not create a Direct3D 12 GPU device: %s\n"
                         "The doctor program gives a full diagnosis.",
                         SDL_GetError());
        }
        return device;
    }
}
