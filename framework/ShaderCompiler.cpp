// ShaderCompiler.cpp
//
// What it does: implements the ShaderCompiler class declared in
// ShaderCompiler.h.
//
// Why you are given it: see ShaderCompiler.h.
//
// When you might open it: if you are curious how HLSL becomes a GPU shader,
// or if a shader error message is confusing.
//
// The steps Load follows, in order:
//   1. Read the .hlsl file into memory.
//   2. Compile it to SPIR-V. We do not run SPIR-V, but shadercross can only
//      "reflect" (look inside) SPIR-V, and reflection tells us how many
//      resources the shader uses.
//   3. Reflect the SPIR-V to get those resource counts.
//   4. Compile the SPIR-V to DXIL, the format Direct3D 12 actually runs.
//   5. Create the SDL_GPUShader from the DXIL plus the counts.
//
// Why not use shadercross's single SDL_ShaderCross_CompileGraphicsShaderFromSPIRV
// call? On Direct3D 12 it prefers the older DXBC format and the old FXC
// compiler whenever they are available, which is always on Windows. The
// course uses modern DXIL, so we do step 5 ourselves.

#include "ShaderCompiler.h"

#include "Assets.h"
#include "Check.h"

bool ShaderCompiler::Init()
{
    m_initialised = SDL_CHECK(SDL_ShaderCross_Init());
    return m_initialised;
}

void ShaderCompiler::Shutdown()
{
    if (m_initialised)
    {
        SDL_ShaderCross_Quit();
        m_initialised = false;
    }
}

SDL_GPUShader* ShaderCompiler::Load(SDL_GPUDevice* device, const std::string& assetPath, SDL_GPUShaderStage stage) const
{
    const std::string fullPath = Assets::Path(assetPath);
    const std::string includeFolder = FolderOf(fullPath);

    // Step 1: read the file. SDL_LoadFile adds a terminating zero, so the
    // result can be used as a C string.
    size_t sourceSize = 0;
    char* source = static_cast<char*>(SDL_LoadFile(fullPath.c_str(), &sourceSize));
    if (source == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not read shader %s: %s", fullPath.c_str(), SDL_GetError());
        return nullptr;
    }

    // Giving the compiler the full path as the shader's name means its error
    // messages start with that path and a line number.
    SDL_PropertiesID properties = SDL_CreateProperties();
    SDL_SetStringProperty(properties, SDL_SHADERCROSS_PROP_SHADER_DEBUG_NAME_STRING, fullPath.c_str());

    SDL_ShaderCross_HLSL_Info hlslInfo = {};
    hlslInfo.source = source;
    hlslInfo.entrypoint = "main";
    hlslInfo.include_dir = includeFolder.c_str();
    hlslInfo.defines = nullptr;
    hlslInfo.shader_stage = ToShaderCrossStage(stage);
    hlslInfo.props = properties;

    // Each step only runs if the one before it worked. Everything is freed
    // at the end whatever happened, which is why there are no early returns.
    size_t spirvSize = 0;
    void* spirv = CompileToSpirv(hlslInfo, assetPath, spirvSize);

    // Step 3: count the shader's resources.
    SDL_ShaderCross_GraphicsShaderMetadata* metadata = nullptr;
    if (spirv != nullptr)
    {
        metadata = SDL_ShaderCross_ReflectGraphicsSPIRV(static_cast<const Uint8*>(spirv), spirvSize, 0);
        if (metadata == nullptr)
        {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not reflect shader %s: %s", assetPath.c_str(), SDL_GetError());
        }
    }

    size_t dxilSize = 0;
    void* dxil = nullptr;
    if (metadata != nullptr)
    {
        dxil = CompileSpirvToDxil(spirv, spirvSize, stage, properties, assetPath, dxilSize);
    }

    SDL_GPUShader* shader = nullptr;
    if (dxil != nullptr)
    {
        shader = CreateGpuShader(device, dxil, dxilSize, stage, *metadata, assetPath);
    }

    SDL_free(dxil);
    SDL_free(metadata);
    SDL_free(spirv);
    SDL_DestroyProperties(properties);
    SDL_free(source);
    return shader;
}

// Step 2: HLSL to SPIR-V. Syntax errors in your shader are reported here.
void* ShaderCompiler::CompileToSpirv(const SDL_ShaderCross_HLSL_Info& hlslInfo, const std::string& assetPath, size_t& spirvSize) const
{
    void* spirv = SDL_ShaderCross_CompileSPIRVFromHLSL(&hlslInfo, &spirvSize);
    if (spirv == nullptr)
    {
        const std::string errors = ToVisualStudioFormat(SDL_GetError());
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Shader failed to compile: %s\n%s", assetPath.c_str(), errors.c_str());
    }
    return spirv;
}

// The compiler writes errors as "path:line:col: message", but Visual Studio's
// Output window only recognises "path(line,col): message". Rewriting each line
// means double clicking an error opens the shader at that line.
std::string ShaderCompiler::ToVisualStudioFormat(const std::string& errors) const
{
    std::string result;
    size_t lineStart = 0;
    while (lineStart <= errors.size())
    {
        size_t lineEnd = errors.find('\n', lineStart);
        if (lineEnd == std::string::npos)
        {
            lineEnd = errors.size();
        }
        result += ToVisualStudioLine(errors.substr(lineStart, lineEnd - lineStart));
        if (lineEnd < errors.size())
        {
            result += '\n';
        }
        lineStart = lineEnd + 1;
    }
    return result;
}

// Rewrites one "path:line:col: message" line. Lines in any other form, such
// as the source line and the ^ under it, come back unchanged.
std::string ShaderCompiler::ToVisualStudioLine(const std::string& line) const
{
    const char* digits = "0123456789";
    for (size_t colon = line.find(':'); colon != std::string::npos; colon = line.find(':', colon + 1))
    {
        // Look for ":line:col:" here. The colon in "C:/" fails straight away.
        const size_t lineNumberEnd = line.find_first_not_of(digits, colon + 1);
        if (lineNumberEnd == colon + 1 || lineNumberEnd == std::string::npos || line[lineNumberEnd] != ':')
        {
            continue;
        }
        const size_t columnEnd = line.find_first_not_of(digits, lineNumberEnd + 1);
        if (columnEnd == lineNumberEnd + 1 || columnEnd == std::string::npos || line[columnEnd] != ':')
        {
            continue;
        }

        // Anything in front of the path, such as "HLSL compilation failed: ",
        // goes on its own line, because Visual Studio needs the path first.
        std::string result;
        size_t pathStart = 0;
        const size_t prefixEnd = line.rfind(": ", colon);
        if (prefixEnd != std::string::npos)
        {
            result = line.substr(0, prefixEnd + 1) + "\n";
            pathStart = prefixEnd + 2;
        }

        std::string path = line.substr(pathStart, colon - pathStart);
        for (char& c : path)
        {
            if (c == '/')
            {
                c = '\\';
            }
        }

        const std::string lineNumber = line.substr(colon + 1, lineNumberEnd - colon - 1);
        const std::string column = line.substr(lineNumberEnd + 1, columnEnd - lineNumberEnd - 1);
        result += path + "(" + lineNumber + "," + column + ")" + line.substr(columnEnd);
        return result;
    }
    return line;
}

// Step 4: SPIR-V to DXIL.
void* ShaderCompiler::CompileSpirvToDxil(const void* spirv, size_t spirvSize, SDL_GPUShaderStage stage, SDL_PropertiesID properties,
                                         const std::string& assetPath, size_t& dxilSize) const
{
    SDL_ShaderCross_SPIRV_Info spirvInfo = {};
    spirvInfo.bytecode = static_cast<const Uint8*>(spirv);
    spirvInfo.bytecode_size = spirvSize;
    spirvInfo.entrypoint = "main";
    spirvInfo.shader_stage = ToShaderCrossStage(stage);
    spirvInfo.props = properties;

    void* dxil = SDL_ShaderCross_CompileDXILFromSPIRV(&spirvInfo, &dxilSize);
    if (dxil == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not compile shader %s to DXIL: %s", assetPath.c_str(), SDL_GetError());
    }
    return dxil;
}

// Step 5: create the GPU shader. The resource counts come from reflection,
// so they always match what the shader really declares.
SDL_GPUShader* ShaderCompiler::CreateGpuShader(SDL_GPUDevice* device, const void* dxil, size_t dxilSize, SDL_GPUShaderStage stage,
                                               const SDL_ShaderCross_GraphicsShaderMetadata& metadata, const std::string& assetPath) const
{
    SDL_GPUShaderCreateInfo createInfo = {};
    createInfo.code = static_cast<const Uint8*>(dxil);
    createInfo.code_size = dxilSize;
    createInfo.entrypoint = "main";
    createInfo.format = SDL_GPU_SHADERFORMAT_DXIL;
    createInfo.stage = stage;
    createInfo.num_samplers = metadata.resource_info.num_samplers;
    createInfo.num_storage_textures = metadata.resource_info.num_storage_textures;
    createInfo.num_storage_buffers = metadata.resource_info.num_storage_buffers;
    createInfo.num_uniform_buffers = metadata.resource_info.num_uniform_buffers;

    SDL_GPUShader* shader = SDL_CreateGPUShader(device, &createInfo);
    if (shader == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not create GPU shader %s: %s", assetPath.c_str(), SDL_GetError());
    }
    return shader;
}

SDL_ShaderCross_ShaderStage ShaderCompiler::ToShaderCrossStage(SDL_GPUShaderStage stage) const
{
    if (stage == SDL_GPU_SHADERSTAGE_VERTEX)
    {
        return SDL_SHADERCROSS_SHADERSTAGE_VERTEX;
    }
    return SDL_SHADERCROSS_SHADERSTAGE_FRAGMENT;
}

// Returns the folder part of a path, so #include "Common.hlsli" inside a
// shader is looked up next to that shader.
std::string ShaderCompiler::FolderOf(const std::string& path) const
{
    const size_t lastSlash = path.find_last_of("/\\");
    if (lastSlash == std::string::npos)
    {
        return ".";
    }
    return path.substr(0, lastSlash);
}
