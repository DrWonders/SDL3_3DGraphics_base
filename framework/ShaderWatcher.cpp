// ShaderWatcher.cpp
//
// What it does: implements the ShaderWatcher class declared in
// ShaderWatcher.h.
//
// Why you are given it: see ShaderWatcher.h.
//
// When you might open it: if saving a shader does not seem to trigger a
// reload. Remember that only Debug builds read shaders from the source
// folder.

#include "ShaderWatcher.h"

#include "Assets.h"

void ShaderWatcher::Start(const std::string& assetFolder)
{
    m_folder = Assets::Path(assetFolder);
    m_modifiedTimes = ReadModifiedTimes();
    m_secondsUntilNextCheck = kSecondsBetweenChecks;

    // Saying where we look makes a reload that never happens easy to
    // explain: Release builds watch the copy next to the executable, not the
    // files you are editing.
    SDL_Log("Watching %s for shader changes (%d files).", m_folder.c_str(), static_cast<int>(m_modifiedTimes.size()));
}

bool ShaderWatcher::HasChanged(float deltaSeconds)
{
    m_secondsUntilNextCheck -= deltaSeconds;
    if (m_secondsUntilNextCheck > 0.0f)
    {
        return false;
    }
    m_secondsUntilNextCheck = kSecondsBetweenChecks;

    std::map<std::string, SDL_Time> latest = ReadModifiedTimes();
    if (latest == m_modifiedTimes)
    {
        return false;
    }

    m_modifiedTimes = latest;
    return true;
}

std::map<std::string, SDL_Time> ShaderWatcher::ReadModifiedTimes() const
{
    std::map<std::string, SDL_Time> times;

    // A null pattern matches everything, including files in subfolders.
    int count = 0;
    char** names = SDL_GlobDirectory(m_folder.c_str(), nullptr, 0, &count);
    if (names == nullptr)
    {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not list %s: %s", m_folder.c_str(), SDL_GetError());
        return times;
    }

    for (int i = 0; i < count; ++i)
    {
        const std::string fullPath = m_folder + "/" + names[i];
        SDL_PathInfo info;
        if (SDL_GetPathInfo(fullPath.c_str(), &info) && info.type == SDL_PATHTYPE_FILE)
        {
            times[names[i]] = info.modify_time;
        }
    }

    // SDL_GlobDirectory returns one block of memory, freed with one call.
    SDL_free(names);
    return times;
}
