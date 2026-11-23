#pragma once
#include "../ECS.h"
#include "../GameState.h"
#include <SDL3/SDL.h>

class CollisionSystem : public System {
public:

    void Update(GameState& gs, Renderer3D& renderer, float deltaTime);
    

        
};