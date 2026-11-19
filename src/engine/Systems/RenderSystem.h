#pragma once

#include <SDL3/SDL.h>
#include "../ECS.h"
#include "../GameState.h"

class RenderSystem : public System {
public:

    void Update(Renderer3D& renderer, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* swapchainTexture, float deltaTime);

};