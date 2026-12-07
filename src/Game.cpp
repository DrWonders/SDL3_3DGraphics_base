// Game.cpp
//
// The methods of your Game class, declared in Game.h.
//
// The compiler warns that some parameters aren't used yet. That's expected:
// module 1 explains the warnings, and each one goes when your code uses it.

#include "Game.h"

bool Game::OnInit(AppContext& app)
{
    // Nothing to create yet.
    return true;
}

void Game::OnUpdate(AppContext& app, float dt)
{
    // Nothing to update yet.
}

void Game::OnRender(AppContext& app, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* swapchainTexture)
{
    // Describe what this render pass draws to: the window, cleared to our
    // colour first, with the result kept afterwards.
    SDL_GPUColorTargetInfo colourTarget = {};
    colourTarget.texture = swapchainTexture;
    colourTarget.clear_color = { m_clearColour[0], m_clearColour[1], m_clearColour[2], m_clearColour[3] };
    colourTarget.load_op = SDL_GPU_LOADOP_CLEAR;
    colourTarget.store_op = SDL_GPU_STOREOP_STORE;

    // Beginning the pass does the clear. Soon you will draw between these
    // two lines.
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &colourTarget, 1, nullptr);
    SDL_EndGPURenderPass(pass);
}

void Game::OnImGui(AppContext& app)
{
    const float framesPerSecond = ImGui::GetIO().Framerate;
    ImGui::Begin("Game", nullptr, ImGuiWindowFlags_AlwaysAutoResize);  // grows to fit what you add
    ImGui::Text("Frame time: %.2f ms (%.0f FPS)", 1000.0f / framesPerSecond, framesPerSecond);
    ImGui::Text("Window: %u x %u pixels", app.Width(), app.Height());
    ImGui::ColorEdit3("Clear colour", m_clearColour);
    ImGui::End();
}

void Game::OnShutdown(AppContext& app)
{
    // Nothing to release yet.
}
