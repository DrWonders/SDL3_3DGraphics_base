// Doctor.h
//
// What it does: the Doctor class runs every check the doctor program makes,
// in order, and records the results in a Report.
//
// Why you are given it: when something does not work on a student's
// computer, the first question is always "what hardware, drivers and
// versions do you have?". The doctor answers all of that at once. It is a
// separate program from Starter and you never need to change it.
//
// When you might open it: only if you are curious how the checks work.
//
// PASS means the check worked. WARN means something is missing that you can
// live without, with advice on fixing it. FAIL means the course's code will
// not work until it is fixed.

#pragma once

#include "Report.h"
#include "ShaderCompiler.h"

#include <SDL3/SDL.h>

#include <string>

class Doctor
{
public:
    // Runs all the checks, prints and saves the report, and returns the
    // program's exit code: 0 if nothing failed, 1 otherwise.
    int Run();

private:
    // The checks, in the order Run calls them. Each returns false if later
    // checks cannot run without it.
    void CheckVersions();
    bool CheckVideo();
    bool CheckDebugLayer();
    bool CheckDevice(bool debugMode);
    void DescribeDevice();
    void CheckShadersAndTriangle();
    void CheckBrokenShaderIsReported();
    void ReleaseDevice();

    void PrintAndSaveReport();
    std::string ShaderFormatNames(SDL_GPUShaderFormat formats) const;

    // SDL calls this for every log message while it is installed. It has to
    // be static because SDL is a C library and cannot call a member function
    // directly; SDL hands back the Doctor object as userdata instead.
    static void CaptureLog(void* userdata, int category, SDL_LogPriority priority, const char* message);

    Report m_report;
    ShaderCompiler m_shaderCompiler;
    SDL_GPUDevice* m_device = nullptr;
    std::string m_capturedLog;
};
