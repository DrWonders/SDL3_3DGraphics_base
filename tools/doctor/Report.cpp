// Report.cpp
//
// What it does: implements the Report class declared in Report.h.
//
// When you might open it: only if you are curious how the doctor works.

#include "Report.h"

#include <SDL3/SDL.h>

#include <cstdio>

void Report::AddLine(Status status, const std::string& check, const std::string& detail)
{
    char line[512];
    SDL_snprintf(line, sizeof(line), "[%-4s] %-28s %s\n", StatusName(status), check.c_str(), detail.c_str());
    m_text += line;

    // Print straight away as well, so a check that hangs or crashes still
    // leaves the earlier results on screen.
    std::fputs(line, stdout);
    std::fflush(stdout);

    if (status == Status::Fail)
    {
        ++m_failures;
    }
    else if (status == Status::Warn)
    {
        ++m_warnings;
    }
}

void Report::AddNote(const std::string& note)
{
    m_text += note;
    std::fputs(note.c_str(), stdout);
}

std::string Report::CopyableBlock() const
{
    char summary[128];
    SDL_snprintf(summary, sizeof(summary), "Result: %s (%d failed, %d warnings)",
                 m_failures == 0 ? "PASS" : "FAIL", m_failures, m_warnings);

    std::string block;
    block += "----- BEGIN DOCTOR REPORT -----\n";
    block += m_text;
    block += summary;
    block += "\n----- END DOCTOR REPORT -----\n";
    return block;
}

bool Report::SaveTo(const std::string& path) const
{
    const std::string block = CopyableBlock();
    if (!SDL_SaveFile(path.c_str(), block.c_str(), block.size()))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not save the report to %s: %s", path.c_str(), SDL_GetError());
        return false;
    }
    return true;
}

const char* Report::StatusName(Status status) const
{
    switch (status)
    {
    case Status::Info:
        return "INFO";
    case Status::Pass:
        return "PASS";
    case Status::Warn:
        return "WARN";
    case Status::Fail:
        return "FAIL";
    }
    return "?";
}
