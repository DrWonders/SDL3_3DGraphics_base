// Game.h
//
// This is where your program starts. The framework creates one Game and
// calls its five public methods for you.
//
// You begin by writing your code in this class. As the course goes on you
// will add classes of your own, such as a model and a light, each in its
// own .h and .cpp file in the src folder. Game owns them and tells them
// when to update and draw.

#pragma once

#include "Framework.h"

class Game
{
public:
    // Called once after the window and GPU device exist. Create your GPU
    // resources here. Return false to quit with an error.
    //
    // Do this work here rather than in a constructor: the Game object is
    // created before SDL has started, so the GPU device does not exist yet.
    bool OnInit(AppContext& app);

    // Called once per frame before rendering. dt is the time since the last
    // frame in seconds. Move things, read input, and react to
    // app.ShadersChanged() here.
    void OnUpdate(AppContext& app, float dt);

    // Called once per frame to draw. The framework has already acquired the
    // command buffer and the window's swapchain texture. You begin and end
    // your own render pass. Afterwards the framework draws ImGui on top and
    // submits. Not called while the window is minimised, because there is
    // nothing to draw to.
    void OnRender(AppContext& app, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* swapchainTexture);

    // Called once per frame. Make your ImGui windows here.
    void OnImGui(AppContext& app);

    // Called once before the program exits, after the GPU has finished all
    // its work. Release everything you created in OnInit here.
    void OnShutdown(AppContext& app);

private:
    // The colour the screen is cleared to, as red, green, blue and alpha,
    // each from 0 to 1. An array of four floats, because that is what
    // ImGui's colour picker edits.
    float m_clearColour[4] = { 0.10f, 0.12f, 0.18f, 1.0f };
};
