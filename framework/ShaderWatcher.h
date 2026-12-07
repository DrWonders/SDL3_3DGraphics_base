// ShaderWatcher.h
//
// What it does: watches the shaders folder and notices when you save a file
// in it.
//
// Why you are given it: being able to edit a shader and see the result
// without restarting is a huge help when learning, but checking files for
// changes is plumbing. The framework does the watching. You decide what to
// rebuild, using app.ShadersChanged() (see AppContext.h).
//
// When you might open it: probably never. App.cpp is the only user.
//
// How it works: a few times a second it lists every file in the folder and
// compares each file's "last modified" time with the time it saw before.
// Any difference, including a new or deleted file, counts as a change.
// Watching the whole folder means editing a shared include file also
// triggers a reload.

#pragma once

#include <SDL3/SDL.h>

#include <map>
#include <string>

class ShaderWatcher
{
public:
    // Starts watching a folder, given relative to the project root (for
    // example "shaders"). The files already there do not count as changes.
    void Start(const std::string& assetFolder);

    // Call once per frame with the frame's delta time. Returns true if any
    // file changed since the last check.
    bool HasChanged(float deltaSeconds);

private:
    // Lists every file under the folder with its last modified time.
    std::map<std::string, SDL_Time> ReadModifiedTimes() const;

    // Checking four times a second feels instant but costs almost nothing.
    static constexpr float kSecondsBetweenChecks = 0.25f;

    std::string m_folder;                           // full path of the folder being watched
    std::map<std::string, SDL_Time> m_modifiedTimes; // file name to last modified time
    float m_secondsUntilNextCheck = 0.0f;
};
