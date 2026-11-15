#pragma once
#include "SDL3/SDL.h"
#include "SDL3_mixer/SDL_mixer.h"
#include "Renderer3D.h"

struct SDLState
{
    SDL_Window* window;
    MIX_Mixer* mixer;
    Renderer3D renderer; 
    int width, height, logW, logH;
    const bool* keys;
    bool fullscreen;

    SDLState() : keys(SDL_GetKeyboardState(nullptr))
    {
        fullscreen = false;
    }
};