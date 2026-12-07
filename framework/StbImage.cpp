// StbImage.cpp
//
// What it does: compiles the stb_image library into the framework.
//
// Why you are given it: stb_image is a "single header" library. The header
// contains both the declarations and the code, and exactly one .cpp file in
// the whole program must define STB_IMAGE_IMPLEMENTATION before including it
// to switch the code on. This is that file. Getting it wrong gives linker
// errors, which teach you nothing about graphics.
//
// When you might open it: the textures module. Elsewhere, just write
// #include <stb_image.h> and call stbi_load.

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
