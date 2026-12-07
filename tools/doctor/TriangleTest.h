// TriangleTest.h
//
// What it does: the TriangleTest class is the doctor's rendering test. It
// draws one triangle into a small offscreen texture, copies the pixels back
// to the CPU, and checks where the triangle landed.
//
// Why it exists: if this test passes, the whole chain works on this
// computer: shader compilation, pipeline creation, uniforms, drawing and
// reading back. It also proves the course's conventions, because the
// triangle only lands in the right place if all of these are true:
//   * a glm::mat4 uploaded as raw bytes, used as mul(model, position) in
//     HLSL, applies the translation (GLM and HLSL agree on matrix layout);
//   * Y points up in normalised device coordinates, while row 0 of a
//     texture is its top row;
//   * counter clockwise triangles are front facing (we draw with back face
//     culling on, so a wrong winding would make the triangle vanish).
//
// When you might open it: it is a preview of what you will write in the
// early modules. Keep your own code in your Game class, though; nothing
// here is shared with the Starter program.

#pragma once

#include <SDL3/SDL.h>

#include <string>

class TriangleTest
{
public:
    // Runs the test with the given shaders. Returns true if the triangle
    // landed in the right place. Afterwards Detail() says what was found.
    bool Run(SDL_GPUDevice* device, SDL_GPUShader* vertexShader, SDL_GPUShader* fragmentShader);

    const std::string& Detail() const { return m_detail; }

private:
    // One pixel of an R8G8B8A8 texture, as it comes back from the GPU.
    struct Pixel
    {
        Uint8 r, g, b, a;
    };

    // The three stages of the test.
    bool CreateResources(SDL_GPUDevice* device, SDL_GPUShader* vertexShader, SDL_GPUShader* fragmentShader);
    bool DrawAndDownload(SDL_GPUDevice* device);
    bool CheckPixels(SDL_GPUDevice* device);
    void ReleaseResources(SDL_GPUDevice* device);

    // Converts a point in normalised device coordinates to the texture
    // pixel that covers it. NDC Y runs upwards, texture rows run downwards.
    Pixel PixelAt(const Pixel* pixels, float ndcX, float ndcY) const;

    bool IsGreen(const Pixel& pixel) const;
    bool IsBlack(const Pixel& pixel) const;

    // The triangle's corners, in the vertex shader, are (-0.25, -0.25),
    // (0.25, -0.25) and (0, 0.25), so its centre is (0, -1/12). The test
    // moves it right and up by this much in normalised device coordinates.
    static constexpr float kCentreY = -0.25f / 3.0f;
    static constexpr float kMoveX = 0.5f;
    static constexpr float kMoveY = 0.5f;

    static constexpr Uint32 kSize = 64;
    static constexpr SDL_GPUTextureFormat kFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

    SDL_GPUTexture* m_texture = nullptr;
    SDL_GPUTransferBuffer* m_download = nullptr;
    SDL_GPUGraphicsPipeline* m_pipeline = nullptr;
    std::string m_detail;
};
