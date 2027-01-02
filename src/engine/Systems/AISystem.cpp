#include "AISystem.h"
#include "../Components/TagComponent.h"
#include "../Components/TransformComponent.h"
#include "../Components/PhysicsComponent.h"


extern Coordinator gCoordinator;


void AISystem::Update(GameState& gs, float deltaTime, Entity player)
{
    auto* playerTransform = &gCoordinator.GetComponent<TransformComponent>(player);
    if (!playerTransform) return;

    for (auto const& entity : mEntities)
    {
        auto& tag = gCoordinator.GetComponent<TagComponent>(entity);

        if (tag.tag != EntityTag::Enemy) continue;

        auto& transform = gCoordinator.GetComponent<TransformComponent>(entity);

        glm::vec3 toPlayer = playerTransform->position - transform.position;

        float distance = glm::length(toPlayer);

        auto* physics = &gCoordinator.GetComponent<PhysicsComponent>(entity);
        if (physics)
        {
            if (distance > 1.5f)
            {
                float targetYaw = std::atan2(toPlayer.x, toPlayer.z);

                transform.rotation.y = glm::degrees(targetYaw);

                glm::vec3 moveDir = glm::normalize(toPlayer);

                float enemySpeed = 2.0f;
                physics->velocity = moveDir * enemySpeed;
            }
            else
            {
				physics->velocity = glm::vec3(0.0f);
            }
        }
        
    }
}
