// TriangleTest.cpp
//
// What it does: implements the TriangleTest class declared in
// TriangleTest.h. Everything is done with raw SDL_GPU calls, the way you
// will write them in the early modules.

#include "TriangleTest.h"

#include "Check.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

bool TriangleTest::Run(SDL_GPUDevice* device, SDL_GPUShader* vertexShader, SDL_GPUShader* fragmentShader)
{
    bool passed = CreateResources(device, vertexShader, fragmentShader)
               && DrawAndDownload(device)
               && CheckPixels(device);
    ReleaseResources(device);
    return passed;
}

bool TriangleTest::CreateResources(SDL_GPUDevice* device, SDL_GPUShader* vertexShader, SDL_GPUShader* fragmentShader)
{
    // The texture we draw into, instead of a window.
    SDL_GPUTextureCreateInfo textureInfo = {};
    textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
    textureInfo.format = kFormat;
    textureInfo.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    textureInfo.width = kSize;
    textureInfo.height = kSize;
    textureInfo.layer_count_or_depth = 1;
    textureInfo.num_levels = 1;
    textureInfo.sample_count = SDL_GPU_SAMPLECOUNT_1;
    m_texture = SDL_CreateGPUTexture(device, &textureInfo);

    // CPU visible memory the GPU copies the finished pixels into.
    SDL_GPUTransferBufferCreateInfo transferInfo = {};
    transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    transferInfo.size = kSize * kSize * sizeof(Pixel);
    m_download = SDL_CreateGPUTransferBuffer(device, &transferInfo);

    // A pipeline with no vertex buffers: the vertex shader makes the
    // corners itself from SV_VertexID.
    SDL_GPUColorTargetDescription colourDescription = {};
    colourDescription.format = kFormat;

    SDL_GPUGraphicsPipelineCreateInfo pipelineInfo = {};
    pipelineInfo.vertex_shader = vertexShader;
    pipelineInfo.fragment_shader = fragmentShader;
    pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipelineInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pipelineInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_BACK;
    pipelineInfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    pipelineInfo.target_info.color_target_descriptions = &colourDescription;
    pipelineInfo.target_info.num_color_targets = 1;
    m_pipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);

    if (m_texture == nullptr || m_download == nullptr || m_pipeline == nullptr)
    {
        m_detail = std::string("could not create GPU objects: ") + SDL_GetError();
        return false;
    }
    return true;
}

bool TriangleTest::DrawAndDownload(SDL_GPUDevice* device)
{
    // The model matrix, built exactly as you will build yours.
    const glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(kMoveX, kMoveY, 0.0f));

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    if (cmd == nullptr)
    {
        m_detail = std::string("could not acquire a command buffer: ") + SDL_GetError();
        return false;
    }

    SDL_GPUColorTargetInfo target = {};
    target.texture = m_texture;
    target.clear_color = { 0.0f, 0.0f, 0.0f, 1.0f };
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;

    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(pass, m_pipeline);
    SDL_PushGPUVertexUniformData(cmd, 0, &model, sizeof(model));
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);

    // Copy the texture into the download buffer.
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureRegion source = {};
    source.texture = m_texture;
    source.w = kSize;
    source.h = kSize;
    source.d = 1;
    SDL_GPUTextureTransferInfo destination = {};
    destination.transfer_buffer = m_download;
    SDL_DownloadFromGPUTexture(copy, &source, &destination);
    SDL_EndGPUCopyPass(copy);

    // Submit, and wait until the GPU has really finished, before reading.
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
    const bool finished = fence != nullptr && SDL_CHECK(SDL_WaitForGPUFences(device, true, &fence, 1));
    SDL_ReleaseGPUFence(device, fence);
    if (!finished)
    {
        m_detail = std::string("the GPU did not finish drawing: ") + SDL_GetError();
    }
    return finished;
}

bool TriangleTest::CheckPixels(SDL_GPUDevice* device)
{
    const Pixel* pixels = static_cast<const Pixel*>(SDL_MapGPUTransferBuffer(device, m_download, false));
    if (pixels == nullptr)
    {
        m_detail = std::string("could not read back the image: ") + SDL_GetError();
        return false;
    }

    // Look where the triangle should have moved to, where it started, and
    // where it would be if Y were flipped.
    const Pixel moved = PixelAt(pixels, kMoveX, kCentreY + kMoveY);
    const Pixel start = PixelAt(pixels, 0.0f, kCentreY);
    const Pixel flipped = PixelAt(pixels, kMoveX, kCentreY - kMoveY);
    SDL_UnmapGPUTransferBuffer(device, m_download);

    if (IsGreen(moved) && IsBlack(start) && IsBlack(flipped))
    {
        m_detail = "triangle drawn and moved up and right by the GLM matrix";
        return true;
    }

    if (IsBlack(moved) && IsBlack(start) && IsBlack(flipped))
    {
        m_detail = "nothing was drawn (wrong winding or culling, or a broken pipeline)";
    }
    else if (IsGreen(start))
    {
        m_detail = "triangle did not move (matrix not applied, or GLM and HLSL disagree on layout)";
    }
    else if (IsGreen(flipped))
    {
        m_detail = "triangle moved down instead of up (Y axis flipped)";
    }
    else
    {
        char text[160];
        SDL_snprintf(text, sizeof(text), "unexpected image: expected green, found %u %u %u", moved.r, moved.g, moved.b);
        m_detail = text;
    }
    return false;
}

void TriangleTest::ReleaseResources(SDL_GPUDevice* device)
{
    // SDL's release functions accept null, so this is safe even if
    // CreateResources only got part way.
    SDL_ReleaseGPUGraphicsPipeline(device, m_pipeline);
    SDL_ReleaseGPUTransferBuffer(device, m_download);
    SDL_ReleaseGPUTexture(device, m_texture);
    m_pipeline = nullptr;
    m_download = nullptr;
    m_texture = nullptr;
}

TriangleTest::Pixel TriangleTest::PixelAt(const Pixel* pixels, float ndcX, float ndcY) const
{
    const Uint32 column = static_cast<Uint32>((ndcX + 1.0f) * 0.5f * kSize);
    const Uint32 row = static_cast<Uint32>((1.0f - ndcY) * 0.5f * kSize);
    return pixels[row * kSize + column];
}

bool TriangleTest::IsGreen(const Pixel& pixel) const
{
    return pixel.r < 32 && pixel.g > 223 && pixel.b < 32;
}

bool TriangleTest::IsBlack(const Pixel& pixel) const
{
    return pixel.r < 32 && pixel.g < 32 && pixel.b < 32;
}
