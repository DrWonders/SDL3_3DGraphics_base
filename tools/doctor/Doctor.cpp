// Doctor.cpp
//
// What it does: implements the Doctor class declared in Doctor.h.
//
// When you might open it: only if you are curious how the checks work.

#include "Doctor.h"

#include "GpuDevice.h"
#include "TriangleTest.h"
#include "WindowsVersion.h"

#include <SDL3_shadercross/SDL_shadercross.h>

#include <cstdio>

int Doctor::Run()
{
    std::puts("3D Graphics Course doctor");
    std::puts("=========================");
    std::puts("");

    CheckVersions();
    if (CheckVideo())
    {
        const bool debugLayerAvailable = CheckDebugLayer();
        if (CheckDevice(debugLayerAvailable))
        {
            DescribeDevice();
            if (m_shaderCompiler.Init())
            {
                CheckShadersAndTriangle();
                CheckBrokenShaderIsReported();
                m_shaderCompiler.Shutdown();
            }
            else
            {
                m_report.AddLine(Report::Status::Fail, "Shader compiler", SDL_GetError());
            }
            ReleaseDevice();
        }
        SDL_Quit();
    }

    PrintAndSaveReport();
    return m_report.Failures() == 0 ? 0 : 1;
}

void Doctor::CheckVersions()
{
    const int version = SDL_GetVersion();
    char text[64];
    SDL_snprintf(text, sizeof(text), "%d.%d.%d", SDL_VERSIONNUM_MAJOR(version), SDL_VERSIONNUM_MINOR(version),
                 SDL_VERSIONNUM_MICRO(version));
    m_report.AddLine(Report::Status::Info, "SDL version", text);

    SDL_snprintf(text, sizeof(text), "%d.%d.%d", SDL_SHADERCROSS_MAJOR_VERSION, SDL_SHADERCROSS_MINOR_VERSION,
                 SDL_SHADERCROSS_MICRO_VERSION);
    m_report.AddLine(Report::Status::Info, "SDL_shadercross version", text);
    m_report.AddLine(Report::Status::Info, "Operating system", WindowsVersion::Describe());
}

bool Doctor::CheckVideo()
{
    // The GPU device needs the video subsystem, even though the doctor never
    // opens a window.
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        m_report.AddLine(Report::Status::Fail, "SDL video subsystem", SDL_GetError());
        return false;
    }
    m_report.AddLine(Report::Status::Pass, "SDL video subsystem", "started");
    return true;
}

bool Doctor::CheckDebugLayer()
{
    // The debug layer is part of Windows' optional Graphics Tools feature.
    // Checking whether its DLL loads needs no Windows headers.
    SDL_SharedObject* debugLayer = SDL_LoadObject("d3d12SDKLayers.dll");
    if (debugLayer != nullptr)
    {
        SDL_UnloadObject(debugLayer);
        m_report.AddLine(Report::Status::Pass, "D3D12 debug layer", "available");
        return true;
    }

    m_report.AddLine(Report::Status::Warn, "D3D12 debug layer",
                     "not installed (the course works without it, but you lose helpful error messages)");
    m_report.AddNote("       To install it on Windows 11: Settings, System, Optional features, View features.\n"
                     "       On Windows 10: Settings, Apps, Optional features, Add a feature.\n"
                     "       Search for Graphics Tools, tick it, install it, then restart your computer.\n");
    return false;
}

bool Doctor::CheckDevice(bool debugMode)
{
    m_device = GpuDevice::Create(debugMode);
    if (m_device == nullptr)
    {
        m_report.AddLine(Report::Status::Fail, "GPU device", SDL_GetError());
        m_report.AddNote("       Your GPU or driver may not support Direct3D 12 with shader model 6.\n"
                         "       Update your graphics driver from the GPU maker's website and try again.\n");
        return false;
    }
    m_report.AddLine(Report::Status::Pass, "GPU device", "created, requesting DXIL shaders only");

    const char* driver = SDL_GetGPUDeviceDriver(m_device);
    if (driver != nullptr && SDL_strcmp(driver, "direct3d12") == 0)
    {
        m_report.AddLine(Report::Status::Pass, "GPU driver", driver);
    }
    else
    {
        m_report.AddLine(Report::Status::Fail, "GPU driver", std::string(driver ? driver : "unknown") + " (the course needs direct3d12)");
    }
    return true;
}

void Doctor::DescribeDevice()
{
    m_report.AddLine(Report::Status::Info, "Device shader formats", ShaderFormatNames(SDL_GetGPUShaderFormats(m_device)));

    // SDL leaves out any string the driver does not report, so each has a
    // fallback.
    SDL_PropertiesID properties = SDL_GetGPUDeviceProperties(m_device);
    m_report.AddLine(Report::Status::Info, "GPU adapter", SDL_GetStringProperty(properties, SDL_PROP_GPU_DEVICE_NAME_STRING, "not reported"));
    m_report.AddLine(Report::Status::Info, "GPU driver name", SDL_GetStringProperty(properties, SDL_PROP_GPU_DEVICE_DRIVER_NAME_STRING, "not reported"));
    m_report.AddLine(Report::Status::Info, "GPU driver version", SDL_GetStringProperty(properties, SDL_PROP_GPU_DEVICE_DRIVER_VERSION_STRING, "not reported"));
    m_report.AddLine(Report::Status::Info, "GPU driver info", SDL_GetStringProperty(properties, SDL_PROP_GPU_DEVICE_DRIVER_INFO_STRING, "not reported"));
}

void Doctor::CheckShadersAndTriangle()
{
    // Shader compilation goes through exactly the class the course uses.
    SDL_GPUShader* vertexShader = m_shaderCompiler.Load(m_device, "tools/doctor/shaders/DoctorTriangle.vert.hlsl", SDL_GPU_SHADERSTAGE_VERTEX);
    SDL_GPUShader* fragmentShader = m_shaderCompiler.Load(m_device, "tools/doctor/shaders/DoctorTriangle.frag.hlsl", SDL_GPU_SHADERSTAGE_FRAGMENT);

    if (vertexShader != nullptr && fragmentShader != nullptr)
    {
        m_report.AddLine(Report::Status::Pass, "Shader compilation", "HLSL compiled to DXIL and created");

        TriangleTest triangleTest;
        const bool passed = triangleTest.Run(m_device, vertexShader, fragmentShader);
        m_report.AddLine(passed ? Report::Status::Pass : Report::Status::Fail, "Offscreen triangle", triangleTest.Detail());
    }
    else
    {
        m_report.AddLine(Report::Status::Fail, "Shader compilation", "see the error printed above");
        m_report.AddLine(Report::Status::Fail, "Offscreen triangle", "skipped, the shaders did not compile");
    }

    SDL_ReleaseGPUShader(m_device, vertexShader);
    SDL_ReleaseGPUShader(m_device, fragmentShader);
}

void Doctor::CheckBrokenShaderIsReported()
{
    // Capture log messages while the deliberately broken shader compiles, so
    // we can check the error names the file and line without printing a
    // scary error in the middle of the report.
    SDL_LogOutputFunction previousFunction = nullptr;
    void* previousUserdata = nullptr;
    SDL_GetLogOutputFunction(&previousFunction, &previousUserdata);
    SDL_SetLogOutputFunction(&Doctor::CaptureLog, this);

    m_capturedLog.clear();
    SDL_GPUShader* broken = m_shaderCompiler.Load(m_device, "tools/doctor/shaders/DeliberatelyBroken.frag.hlsl", SDL_GPU_SHADERSTAGE_FRAGMENT);

    SDL_SetLogOutputFunction(previousFunction, previousUserdata);

    // The error should name the file, then the line and column in brackets,
    // the form Visual Studio's Output window can jump to.
    const bool namesFileAndLine = m_capturedLog.find("DeliberatelyBroken.frag.hlsl(") != std::string::npos;
    if (broken == nullptr && namesFileAndLine)
    {
        m_report.AddLine(Report::Status::Pass, "Shader error reporting", "broken shader rejected, error names file and line");
    }
    else if (broken == nullptr)
    {
        m_report.AddLine(Report::Status::Warn, "Shader error reporting", "broken shader rejected, but the error did not name the file and line");
    }
    else
    {
        m_report.AddLine(Report::Status::Fail, "Shader error reporting", "a deliberately broken shader compiled");
        SDL_ReleaseGPUShader(m_device, broken);
    }
}

void Doctor::ReleaseDevice()
{
    SDL_DestroyGPUDevice(m_device);
    m_device = nullptr;
}

void Doctor::PrintAndSaveReport()
{
    const std::string block = m_report.CopyableBlock();
    std::printf("\n%s", block.c_str());

    // Save a copy next to the executable, where it is easy to find.
    const char* basePath = SDL_GetBasePath();
    const std::string reportPath = std::string(basePath != nullptr ? basePath : "") + "doctor_report.txt";
    if (m_report.SaveTo(reportPath))
    {
        std::printf("\nReport saved to %s\n", reportPath.c_str());
    }
}

std::string Doctor::ShaderFormatNames(SDL_GPUShaderFormat formats) const
{
    std::string names;
    if (formats & SDL_GPU_SHADERFORMAT_PRIVATE) names += "PRIVATE ";
    if (formats & SDL_GPU_SHADERFORMAT_SPIRV) names += "SPIRV ";
    if (formats & SDL_GPU_SHADERFORMAT_DXBC) names += "DXBC ";
    if (formats & SDL_GPU_SHADERFORMAT_DXIL) names += "DXIL ";
    if (formats & SDL_GPU_SHADERFORMAT_MSL) names += "MSL ";
    if (formats & SDL_GPU_SHADERFORMAT_METALLIB) names += "METALLIB ";
    return names.empty() ? "none" : names;
}

void Doctor::CaptureLog(void* userdata, [[maybe_unused]] int category, [[maybe_unused]] SDL_LogPriority priority, const char* message)
{
    Doctor* doctor = static_cast<Doctor*>(userdata);
    doctor->m_capturedLog += message;
    doctor->m_capturedLog += "\n";
}
