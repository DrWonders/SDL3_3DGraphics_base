// App.cpp
//
// What it does: implements the App class declared in App.h.
//
// Why you are given it: see App.h.
//
// When you might open it: module 1, to see when each of your Game's
// methods is called. Start at RunFrame.

#include "App.h"

#include "Check.h"
#include "GpuDevice.h"

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>

int App::Run(int argc, char* argv[])
{
    ReadCommandLine(argc, argv);

    int exitCode = 0;
    if (Startup())
    {
        MainLoop();
    }
    else
    {
        exitCode = 1;
    }
    Shutdown();
    return exitCode;
}

void App::ReadCommandLine(int argc, char* argv[])
{
    for (int i = 1; i < argc; ++i)
    {
        if (SDL_strcmp(argv[i], "--smoke-test") == 0)
        {
            m_smokeTest = true;
        }
    }
}

bool App::Startup()
{
    SDL_SetAppMetadata("3D Graphics Course", "1.0", nullptr);
    if (!SDL_CHECK(SDL_Init(SDL_INIT_VIDEO)))
    {
        return false;
    }

    m_context.m_window = SDL_CreateWindow(WindowTitle(), 1280, 720,
                                            SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_ALWAYS_ON_TOP);
    if (m_context.m_window == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }

    // Debug builds turn on the GPU debug layer; Release builds do not.
#ifdef NDEBUG
    const bool debugMode = false;
#else
    const bool debugMode = true;
#endif
    m_context.m_device = GpuDevice::Create(debugMode);
    if (m_context.m_device == nullptr)
    {
        return false;
    }

    // Hands the window to the GPU device, which creates its swapchain.
    if (!SDL_CHECK(SDL_ClaimWindowForGPUDevice(m_context.m_device, m_context.m_window)))
    {
        return false;
    }
    SDL_CHECK(SDL_SetGPUSwapchainParameters(m_context.m_device, m_context.m_window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_VSYNC));
    m_context.m_swapchainFormat = SDL_GetGPUSwapchainTextureFormat(m_context.m_device, m_context.m_window);

    int pixelWidth = 0;
    int pixelHeight = 0;
    SDL_GetWindowSizeInPixels(m_context.m_window, &pixelWidth, &pixelHeight);
    m_context.m_width = static_cast<Uint32>(pixelWidth);
    m_context.m_height = static_cast<Uint32>(pixelHeight);

    if (!m_shaderCompiler.Init())
    {
        return false;
    }
    m_context.m_shaderCompiler = &m_shaderCompiler;
    m_shaderWatcher.Start("shaders");
#ifdef NDEBUG
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                "Release build: shaders are read from the copy next to the executable, so saving a shader in "
                "Visual Studio does not reload it. Switch to Debug to edit shaders while the program runs.");
#endif

    m_imguiReady = InitImGui();
    if (!m_imguiReady)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not set up ImGui.");
        return false;
    }

    m_gameReady = m_game.OnInit(m_context);
    if (!m_gameReady)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Game::OnInit returned false, quitting.");
        return false;
    }
    return true;
}

void App::FinishOpeningWindow()
{
    // The window stops being always on top, so other windows can cover it
    // again. Windows normally refuses to let a program give its own window
    // the keyboard focus, so the hint asks SDL to insist, which means
    // Escape works without clicking the window first.
    SDL_SetWindowAlwaysOnTop(m_context.m_window, false);
    SDL_SetHint(SDL_HINT_FORCE_RAISEWINDOW, "1");
    SDL_RaiseWindow(m_context.m_window);
}

const char* App::WindowTitle() const
{
    // The title says which build is running, because Debug and Release read
    // shaders from different places and only Debug follows your edits.
#ifdef NDEBUG
    return "3D Graphics Course (Release: shader edits need Debug)";
#else
    return "3D Graphics Course (Debug)";
#endif
}

bool App::InitImGui()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    // Scale ImGui to match the display, so text is readable on high DPI
    // laptop screens.
    float scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (scale <= 0.0f)
    {
        scale = 1.0f;
    }
    ImGui::GetStyle().ScaleAllSizes(scale);
    ImGui::GetStyle().FontScaleDpi = scale;

    if (!ImGui_ImplSDL3_InitForSDLGPU(m_context.m_window))
    {
        return false;
    }

    ImGui_ImplSDLGPU3_InitInfo initInfo = {};
    initInfo.Device = m_context.m_device;
    initInfo.ColorTargetFormat = m_context.m_swapchainFormat;
    initInfo.MSAASamples = SDL_GPU_SAMPLECOUNT_1;
    return ImGui_ImplSDLGPU3_Init(&initInfo);
}

void App::MainLoop()
{
    m_previousTicks = SDL_GetTicksNS();
    while (RunFrame())
    {
    }
}

bool App::RunFrame()
{
    // Delta time: how long the last frame took, in seconds.
    const Uint64 nowTicks = SDL_GetTicksNS();
    const float dt = static_cast<float>(nowTicks - m_previousTicks) / 1.0e9f;
    m_previousTicks = nowTicks;

    bool forceShaderReload = false;
    if (!PumpEvents(forceShaderReload))
    {
        return false;
    }
    if (m_smokeTest && m_frameCount == kSmokeTestFrames / 2)
    {
        forceShaderReload = true;
    }

    m_context.m_shadersChanged = m_shaderWatcher.HasChanged(dt) || forceShaderReload;
    if (m_context.m_shadersChanged)
    {
        SDL_Log("Shaders changed, rebuilding.");
    }

    const Uint64 updateStartTicks = SDL_GetTicksNS();
    m_game.OnUpdate(m_context, dt);

    // Rebuilding pipelines happens inside OnUpdate, so timing it tells you
    // how long a hot reload took.
    if (m_context.m_shadersChanged)
    {
        const double milliseconds = static_cast<double>(SDL_GetTicksNS() - updateStartTicks) / 1.0e6;
        SDL_Log("Rebuild finished in %.0f ms.", milliseconds);
    }

    ImGui_ImplSDLGPU3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    m_game.OnImGui(m_context);
    ImGui::Render();

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(m_context.m_device);
    if (cmd == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_AcquireGPUCommandBuffer failed: %s", SDL_GetError());
        return false;
    }

    // Waits until the GPU is ready for another frame. The texture comes back
    // null when there is nothing to draw to, most often because the window
    // is minimised. That is not an error.
    SDL_GPUTexture* swapchainTexture = nullptr;
    Uint32 width = 0;
    Uint32 height = 0;
    if (!SDL_CHECK(SDL_WaitAndAcquireGPUSwapchainTexture(cmd, m_context.m_window, &swapchainTexture, &width, &height)))
    {
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }

    if (swapchainTexture != nullptr)
    {
        m_context.m_width = width;
        m_context.m_height = height;
        m_game.OnRender(m_context, cmd, swapchainTexture);
        RenderImGui(cmd, swapchainTexture);
    }

    // Always submit, even with nothing drawn: an acquired command buffer
    // must be either submitted or cancelled.
    SDL_CHECK(SDL_SubmitGPUCommandBuffer(cmd));

    if (swapchainTexture == nullptr)
    {
        // Minimised: sleep briefly instead of spinning the CPU at 100%.
        SDL_Delay(10);
    }

    ++m_frameCount;
    if (m_frameCount == kOnTopFrames)
    {
        FinishOpeningWindow();
    }
    if (m_smokeTest && m_frameCount >= kSmokeTestFrames)
    {
        SDL_Log("Smoke test finished %d frames.", m_frameCount);
        return false;
    }
    return true;
}

bool App::PumpEvents(bool& forceShaderReload)
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        // Let ImGui see every event, so its windows respond to the mouse.
        ImGui_ImplSDL3_ProcessEvent(&event);

        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
        {
            return false;
        }
        if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
        {
            if (event.key.key == SDLK_ESCAPE)
            {
                return false;
            }
            if (event.key.key == SDLK_F5)
            {
                forceShaderReload = true;
            }
        }
    }
    return true;
}

void App::RenderImGui(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* swapchainTexture)
{
    ImDrawData* drawData = ImGui::GetDrawData();

    // ImGui must upload its vertices before any render pass begins.
    ImGui_ImplSDLGPU3_PrepareDrawData(drawData, cmd);

    // LOAD, not CLEAR, keeps the Game's image so the interface goes on top.
    SDL_GPUColorTargetInfo target = {};
    target.texture = swapchainTexture;
    target.load_op = SDL_GPU_LOADOP_LOAD;
    target.store_op = SDL_GPU_STOREOP_STORE;

    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
    ImGui_ImplSDLGPU3_RenderDrawData(drawData, cmd, pass);
    SDL_EndGPURenderPass(pass);
}

void App::Shutdown()
{
    // Shut down in the reverse order of creation. Waiting for the GPU first
    // means nothing is released while the GPU might still be using it.
    if (m_context.m_device != nullptr)
    {
        SDL_WaitForGPUIdle(m_context.m_device);
    }
    if (m_gameReady)
    {
        m_game.OnShutdown(m_context);
    }
    if (m_imguiReady)
    {
        ImGui_ImplSDL3_Shutdown();
        ImGui_ImplSDLGPU3_Shutdown();
        ImGui::DestroyContext();
    }
    m_shaderCompiler.Shutdown();
    if (m_context.m_device != nullptr)
    {
        if (m_context.m_window != nullptr)
        {
            SDL_ReleaseWindowFromGPUDevice(m_context.m_device, m_context.m_window);
        }
        SDL_DestroyGPUDevice(m_context.m_device);
    }
    if (m_context.m_window != nullptr)
    {
        SDL_DestroyWindow(m_context.m_window);
    }
    SDL_Quit();
}
