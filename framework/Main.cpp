// Main.cpp
//
// What it does: the program's entry point. It creates the App and runs it.
//
// Why you are given it: C++ programs start in main. Keeping main this small
// means all the real work lives in the App class, where it is organised
// into methods with clear names.
//
// When you might open it: probably never. Open App.cpp instead.

#include "App.h"

// SDL_main.h lets SDL do any platform specific start up before main runs.
// It must be included in exactly one file, the one that defines main.
#include <SDL3/SDL_main.h>

int main(int argc, char* argv[])
{
    App app;
    return app.Run(argc, argv);
}
