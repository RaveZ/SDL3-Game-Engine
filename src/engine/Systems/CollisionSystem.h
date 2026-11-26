#pragma once
#include "../ECS.h"
#include "../GameState.h"
#include <SDL3/SDL.h>
#include "../MathUtils.h"

class CollisionSystem : public System {
public:

    void Update(GameState& gs, Renderer3D& renderer, float deltaTime);
    void CollisionResponse(Entity entityA, Entity entityB,  const AABB& boxA, const AABB& boxB, const AABB& overlap, std::vector<Entity>& entitiesToDestroy);    
        
};