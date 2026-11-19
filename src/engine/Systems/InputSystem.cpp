#include "InputSystem.h"
#include "../Components/PhysicsComponent.h"
#include "../Components/CollisionComponent.h"
#include "../Components/TransformComponent.h"
#include "../Components/RenderComponent.h"
#include "../Components/LifetimeComponent.h"
#include "../Components/TagComponent.h"
#include <SDL3/SDL.h>

extern Coordinator gCoordinator;

void InputSystem::Update(Entity player, Resources& res, const bool* keys, float deltaTime)
{
   
}