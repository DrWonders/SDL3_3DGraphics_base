// ShaderCompiler.h
//
// What it does: loads an HLSL shader file, compiles it, and creates an
// SDL_GPUShader from it, in one call.
//
// Why you are given it: turning HLSL text into a GPU shader takes several
// steps that are pure plumbing: reading the file, running the compiler,
// collecting error messages, and counting how many textures, samplers and
// uniform buffers the shader declares (SDL needs those counts, and a wrong
// count gives baffling errors). None of that teaches you how shaders work,
// so it is done for you. Writing the shaders, and using them in pipelines,
// is yours.
//
// When you might open it: module 1, when you load your first shaders. You
// normally call it through app.LoadShader(...), see AppContext.h. Read
// ShaderCompiler.cpp if you want to see each step.
//
// Conventions:
//   * One file per shader stage, named like Triangle.vert.hlsl and
//     Triangle.frag.hlsl.
//   * The entry point function is always called main.
//   * Register spaces must follow SDL's rules; see CONVENTIONS.md.

#pragma once

#include <SDL3/SDL.h>
#include <SDL3_shadercross/SDL_shadercross.h>

#include <string>

class ShaderCompiler
{
public:
    // Starts the shader compiler library. Call once before Load.
    bool Init();

    // Stops the shader compiler library. Call once when finished.
    void Shutdown();

    // Loads, compiles and creates a shader. assetPath is relative to the
    // project root, for example "shaders/Triangle.vert.hlsl". stage is
    // SDL_GPU_SHADERSTAGE_VERTEX or SDL_GPU_SHADERSTAGE_FRAGMENT.
    //
    // On failure it prints the compiler's error (with file name and line)
    // and returns null. It never crashes, so a typo in a shader cannot take
    // the program down. The caller owns the shader and must release it with
    // SDL_ReleaseGPUShader, usually straight after creating a pipeline.
    SDL_GPUShader* Load(SDL_GPUDevice* device, const std::string& assetPath, SDL_GPUShaderStage stage) const;

private:
    // Each step of Load is its own small function, so each can be read on
    // its own. They return null on failure, after logging why.
    void* CompileToSpirv(const SDL_ShaderCross_HLSL_Info& hlslInfo, const std::string& assetPath, size_t& spirvSize) const;
    void* CompileSpirvToDxil(const void* spirv, size_t spirvSize, SDL_GPUShaderStage stage, SDL_PropertiesID properties,
                             const std::string& assetPath, size_t& dxilSize) const;
    SDL_GPUShader* CreateGpuShader(SDL_GPUDevice* device, const void* dxil, size_t dxilSize, SDL_GPUShaderStage stage,
                                   const SDL_ShaderCross_GraphicsShaderMetadata& metadata, const std::string& assetPath) const;

    // Rewrite compiler errors so Visual Studio can jump to them.
    std::string ToVisualStudioFormat(const std::string& errors) const;
    std::string ToVisualStudioLine(const std::string& line) const;

    // Small helpers.
    SDL_ShaderCross_ShaderStage ToShaderCrossStage(SDL_GPUShaderStage stage) const;
    std::string FolderOf(const std::string& path) const;

    bool m_initialised = false;
};
