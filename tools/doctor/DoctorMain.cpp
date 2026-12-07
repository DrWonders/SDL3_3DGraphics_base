// DoctorMain.cpp
//
// What it does: the doctor program's entry point. Run the doctor before
// module 1. It checks your computer can build and run the course's code,
// prints PASS, WARN or FAIL for each check, and writes a report you can
// paste into a help request. The work is done by the Doctor class.
//
// When you might open it: never. Open Doctor.cpp if you are curious.

#include "Doctor.h"

// SDL_main.h must be included in exactly one file, the one that defines main.
#include <SDL3/SDL_main.h>

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[])
{
    Doctor doctor;
    return doctor.Run();
}
