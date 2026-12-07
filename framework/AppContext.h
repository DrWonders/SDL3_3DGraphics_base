// AppContext.h
//
// What it does: the AppContext class gives your Game everything it needs
// from the framework: the window, the GPU device, the window's size and
// pixel format, shader loading, and hot reload.
//
// Why you are given it: your Game should not reach for global variables
// to find the device or the window. Instead the framework hands an
// AppContext to every Game method, so it is always clear where things
// come from.
//
// When you might open it: module 1, to see what you can ask it for.

#pragma once

#include "ShaderCompiler.h"

#include <SDL3/SDL.h>

#include <string>

class AppContext
{
public:
    // The window and the GPU device. Both are owned by the framework: use
    // them, but never destroy them yourself.
    SDL_Window* Window() const { return m_window; }
    SDL_GPUDevice* Device() const { return m_device; }

    // The pixel format of the window's swapchain textures. You need it when
    // you create a graphics pipeline that draws to the window.
    SDL_GPUTextureFormat SwapchainFormat() const { return m_swapchainFormat; }

    // Size of the window's drawable area in pixels. Updated every frame, so
    // it is correct after the window is resized.
    Uint32 Width() const { return m_width; }
    Uint32 Height() const { return m_height; }

    // True for exactly one frame after you save a file in the shaders folder
    // or press F5. Use it to rebuild your pipelines, see ReplacePipeline.
    bool ShadersChanged() const { return m_shadersChanged; }

    // Loads, compiles and creates a shader from a file in the project, for
    // example LoadShader("shaders/Triangle.vert.hlsl", SDL_GPU_SHADERSTAGE_VERTEX).
    // Returns null and prints the compiler's error if the shader is broken.
    // You own the returned shader and must release it with
    // SDL_ReleaseGPUShader, usually straight after creating your pipeline.
    SDL_GPUShader* LoadShader(const std::string& assetPath, SDL_GPUShaderStage stage) const;

    // Swaps in a newly created pipeline, but only if creating it worked.
    //
    // If replacement is null (because a shader failed to compile) the
    // current pipeline is kept, so the program keeps running with the last
    // good shaders, and the compiler's error is already in the log.
    // Otherwise the old pipeline is released and current is set to
    // replacement. Returns true if the pipeline was replaced.
    //
    //     if (app.ShadersChanged())
    //     {
    //         app.ReplacePipeline(m_pipeline, CreatePipeline(app));
    //     }
    bool ReplacePipeline(SDL_GPUGraphicsPipeline*& current, SDL_GPUGraphicsPipeline* replacement) const;

private:
    // Only the framework's App class fills these in. "friend" lets App reach
    // the private members while your Game can only read them through the
    // methods above, so it cannot change them by accident.
    friend class App;

    SDL_Window* m_window = nullptr;
    SDL_GPUDevice* m_device = nullptr;
    SDL_GPUTextureFormat m_swapchainFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
    Uint32 m_width = 0;
    Uint32 m_height = 0;
    bool m_shadersChanged = false;
    const ShaderCompiler* m_shaderCompiler = nullptr;
};
