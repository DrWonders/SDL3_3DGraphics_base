// Assets.cpp
//
// What it does: implements Assets::Path, declared in Assets.h.
//
// Why you are given it: see Assets.h. The short version is that working out
// where files live is plumbing, not graphics.
//
// When you might open it: if a file you know exists is reported as missing.

#include "Assets.h"

#include <SDL3/SDL.h>

namespace Assets
{
    std::string Path(const std::string& relativePath)
    {
#ifdef COURSE_SOURCE_DIR
        // Debug build: tools/build/Course.props passes in the source folder (with a trailing
        // slash), so we read the very files you are editing.
        std::string root = COURSE_SOURCE_DIR;
#else
        // Release build: SDL_GetBasePath returns the folder containing the
        // executable, with a trailing slash. SDL owns the returned string, so
        // we must not free it.
        const char* basePath = SDL_GetBasePath();
        std::string root = (basePath != nullptr) ? basePath : "";
#endif
        return root + relativePath;
    }
}
