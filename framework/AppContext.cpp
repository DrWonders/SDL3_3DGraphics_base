// AppContext.cpp
//
// What it does: implements the two AppContext methods that do real work.
//
// Why you are given it: see AppContext.h.
//
// When you might open it: if you want to see exactly what ReplacePipeline
// does when a shader breaks.

#include "AppContext.h"

SDL_GPUShader* AppContext::LoadShader(const std::string& assetPath, SDL_GPUShaderStage stage) const
{
    return m_shaderCompiler->Load(m_device, assetPath, stage);
}

bool AppContext::ReplacePipeline(SDL_GPUGraphicsPipeline*& current, SDL_GPUGraphicsPipeline* replacement) const
{
    if (replacement == nullptr)
    {
        SDL_Log("Pipeline was not rebuilt, keeping the previous one.");
        return false;
    }
    if (current != nullptr)
    {
        SDL_ReleaseGPUGraphicsPipeline(m_device, current);
    }
    current = replacement;
    return true;
}
