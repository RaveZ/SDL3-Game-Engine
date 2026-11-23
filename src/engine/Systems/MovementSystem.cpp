#include "MovementSystem.h"

#include "../Components/PhysicsComponent.h"
#include "../Components/TransformComponent.h"
#include "../Components/CollisionComponent.h"

#include <cmath>
#include <algorithm>

extern Coordinator gCoordinator;

float ApplyFriction(float velocity, float friction, float deltaTime);

void MovementSystem::Update(float deltaTime)
{
    for (auto const& entity : mEntities)
    {
        auto& physics =
            gCoordinator.GetComponent<PhysicsComponent>(entity);

        auto& transform =
            gCoordinator.GetComponent<TransformComponent>(entity);

        CollisionComponent* collision = nullptr;

        if (gCoordinator.HasComponent<CollisionComponent>(entity))
        {
            collision = &gCoordinator.GetComponent<CollisionComponent>(entity);
        }

        // Apply gravity.
        if (physics.useGravity && (!collision || !collision->grounded))
        {
            physics.velocity.y -= physics.gravity * deltaTime;
        }

        // Apply acceleration to velocity.
        physics.velocity += physics.acceleration * deltaTime;

        // Clamp maximum velocity.
        physics.velocity.x = std::clamp(
            physics.velocity.x,
            -physics.maxSpeed.x,
            physics.maxSpeed.x
        );

        physics.velocity.y = std::clamp(
            physics.velocity.y,
            -physics.maxSpeed.y,
            physics.maxSpeed.y
        );

        physics.velocity.z = std::clamp(
            physics.velocity.z,
            -physics.maxSpeed.z,
            physics.maxSpeed.z
        );

        // Apply horizontal friction when grounded.
        if (collision && collision->grounded)
        {
            if (physics.acceleration.x == 0.0f)
            {
                physics.velocity.x = ApplyFriction(
                    physics.velocity.x,
                    physics.friction,
                    deltaTime
                );
            }

            if (physics.acceleration.z == 0.0f)
            {
                physics.velocity.z = ApplyFriction(
                    physics.velocity.z,
                    physics.friction,
                    deltaTime
                );
            }
        }

        // Integrate position.
        transform.position += physics.velocity * deltaTime;

        // Reset acceleration after applying it.
        physics.acceleration = glm::vec3(0.0f);
    }
}

float ApplyFriction(float velocity, float friction, float deltaTime)
{
    float amount = friction * deltaTime;

    if (std::abs(velocity) <= amount)
        return 0.0f;

    return velocity - std::copysign(amount, velocity);
}