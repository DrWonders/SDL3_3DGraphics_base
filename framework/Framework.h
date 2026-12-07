// Framework.h
//
// What it does: the one framework header your Game includes. It brings in
// AppContext (what the framework gives your Game), the SDL_CHECK error
// helper, asset paths and ImGui.
//
// Why you are given it: one include instead of five means you can start
// writing graphics code straight away.
//
// When you might open it: module 1, to see what is available.

#pragma once

#include <SDL3/SDL.h>
#include <imgui.h>

#include "AppContext.h"
#include "Assets.h"
#include "Check.h"
