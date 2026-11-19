#pragma once
#include "../ECS.h"
#include "../GameState.h"
#include <SDL3/SDL.h>

class CollisionSystem : public System {
public:

    void Update(GameState& gs, SDL_Renderer* renderer, float deltaTime);


};