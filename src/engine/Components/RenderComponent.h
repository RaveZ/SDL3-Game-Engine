#pragma once
#include <SDL3/SDL.h>
#include "../Mesh/Mesh.h"

const int TILE_SIZE = 32;

struct RenderComponent
{
    ModelData* mesh = nullptr;        // The 3D geometry
    SDL_GPUTexture* texture = nullptr; // The GPU texture

    RenderComponent() = default;
};