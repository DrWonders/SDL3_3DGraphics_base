// App.h
//
// What it does: the App class is the program itself. It starts SDL, opens a
// window, creates the GPU device, sets up ImGui, then runs the main loop
// that calls your Game's methods every frame, and finally shuts
// everything down.
//
// Why you are given it: every graphics program needs this skeleton, and the
// mistakes you could make writing it (event handling, minimised windows,
// shutdown order) teach you nothing about graphics.
//
// When you might open it: module 1, to see the order your Game's methods
// are called in each frame. RunFrame in App.cpp is the place to look.

#pragma once

#include "AppContext.h"
#include "ShaderCompiler.h"
#include "ShaderWatcher.h"

#include "Game.h"

#include <SDL3/SDL.h>

class App
{
public:
    // Runs the whole program and returns the exit code for main.
    //
    // Command line options:
    //   --smoke-test   run about 120 frames, then exit with code 0. Used by
    //                  the automated build to check the program starts and
    //                  draws.
    int Run(int argc, char* argv[]);

private:
    // Setting up and tearing down, in the order Run calls them.
    void ReadCommandLine(int argc, char* argv[]);
    bool Startup();
    const char* WindowTitle() const;

    // Visual Studio opens a console window too, and it can land on top of
    // the graphics window. The window starts "always on top" so it is
    // seen first, then FinishOpeningWindow turns that off a moment later
    // so it behaves like a normal window.
    void FinishOpeningWindow();

    bool InitImGui();
    void MainLoop();
    void Shutdown();

    // One frame of the main loop. Returns false when it is time to quit.
    bool RunFrame();

    // Handles window and keyboard events. Returns false when it is time to
    // quit. Sets forceShaderReload if F5 was pressed.
    bool PumpEvents(bool& forceShaderReload);

    // Draws ImGui on top of whatever the Game drew.
    void RenderImGui(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* swapchainTexture);

    // The smoke test runs this many frames, and forces one shader reload
    // half way through so the reload path is tested too.
    static constexpr int kSmokeTestFrames = 120;

    // How many frames the window stays always on top when it opens: about
    // one second with vsync, long enough for the console to finish opening.
    static constexpr int kOnTopFrames = 60;

    AppContext m_context;
    ShaderCompiler m_shaderCompiler;
    ShaderWatcher m_shaderWatcher;
    Game m_game;

    bool m_smokeTest = false;
    bool m_imguiReady = false;
    bool m_gameReady = false;
    int m_frameCount = 0;
    Uint64 m_previousTicks = 0;
};
