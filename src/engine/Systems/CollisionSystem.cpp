
#include "CollisionSystem.h"

#include "../Components/TransformComponent.h"
#include "../Components/CollisionComponent.h"
#include "../Components/PhysicsComponent.h"

#include "../MathUtils.h"

#include <algorithm>
#include <cmath>

extern Coordinator gCoordinator;


// ------------------------------------------------------------
// Helper declarations
// ------------------------------------------------------------

static void StopVelocityOnAxis(
    PhysicsComponent& physics,
    const glm::vec3& normal
);

static bool ResolveAABB(
    const AABB& a,
    const AABB& b,
    glm::vec3& normal,
    float& penetration
);

static AABB GetGroundSensorAABB(
    const TransformComponent& transform,
    const CollisionComponent& collider
);

static void ResolveCollision(
    Entity entityA,
    Entity entityB,
    const glm::vec3& normal,
    float penetration
);


// ------------------------------------------------------------
// Main update
// ------------------------------------------------------------

void CollisionSystem::Update(
    GameState& gs,
    Renderer3D& renderer,
    float deltaTime)
{


    // --------------------------------------------------------
    // 1. Reset grounded state
    // --------------------------------------------------------

    for (Entity entity : mEntities)
    {
        auto& collider =
            gCoordinator.GetComponent<CollisionComponent>(entity);

        collider.grounded = false;
    }


    // --------------------------------------------------------
    // 2. Physical collision detection and resolution
    // --------------------------------------------------------

    for (auto itA = mEntities.begin(); itA != mEntities.end(); ++itA)
    {
        auto itB = itA;
        ++itB;

        for (; itB != mEntities.end(); ++itB)
        {
            Entity entityA = *itA;
            Entity entityB = *itB;


            bool dynamicA =
                gCoordinator.HasComponent<PhysicsComponent>(entityA);

            bool dynamicB =
                gCoordinator.HasComponent<PhysicsComponent>(entityB);


            // Both entities are static.
            if (!dynamicA && !dynamicB)
                continue;


            auto& transformA =
                gCoordinator.GetComponent<TransformComponent>(entityA);

            auto& transformB =
                gCoordinator.GetComponent<TransformComponent>(entityB);

            auto& colliderA =
                gCoordinator.GetComponent<CollisionComponent>(entityA);

            auto& colliderB =
                gCoordinator.GetComponent<CollisionComponent>(entityB);


            // Get current world-space AABBs.
            AABB a = GetAABB(transformA, colliderA);
            AABB b = GetAABB(transformB, colliderB);


            glm::vec3 normal(0.0f);
            float penetration = 0.0f;


            if (!ResolveAABB(a, b, normal, penetration))
                continue;


            // Resolve the collision.
            //
            // normal points from A toward B.
            // A moves opposite normal.
            // B moves along normal.

            if (dynamicA && dynamicB)
            {
                transformA.position -= normal * (penetration * 0.5f);
                transformB.position += normal * (penetration * 0.5f);
            }
            else if (dynamicA)
            {
                transformA.position -= normal * penetration;
            }
            else if (dynamicB)
            {
                transformB.position += normal * penetration;
            }


            // Stop velocity into the collision surface.

            if (dynamicA)
            {
                auto& physicsA =
                    gCoordinator.GetComponent<PhysicsComponent>(entityA);

                StopVelocityOnAxis(physicsA, -normal);
            }

            if (dynamicB)
            {
                auto& physicsB =
                    gCoordinator.GetComponent<PhysicsComponent>(entityB);

                StopVelocityOnAxis(physicsB, normal);
            }
        }
    }


    // --------------------------------------------------------
    // 3. Ground detection using a separate sensor
    // --------------------------------------------------------

    for (Entity entityA : mEntities)
    {
        if (!gCoordinator.HasComponent<PhysicsComponent>(entityA))
            continue;


        auto& transformA =
            gCoordinator.GetComponent<TransformComponent>(entityA);

        auto& colliderA =
            gCoordinator.GetComponent<CollisionComponent>(entityA);

        auto& physicsA =
            gCoordinator.GetComponent<PhysicsComponent>(entityA);


        // A player moving upward should not be grounded.
        // Assumes Y is the upward axis.
        if (physicsA.velocity.y > 0.01f)
            continue;


        AABB playerBounds = GetAABB(transformA, colliderA);

        AABB sensor = GetGroundSensorAABB(transformA, colliderA);


        for (Entity entityB : mEntities)
        {
            if (entityA == entityB)
                continue;


            auto& transformB =
                gCoordinator.GetComponent<TransformComponent>(entityB);

            auto& colliderB =
                gCoordinator.GetComponent<CollisionComponent>(entityB);


            AABB groundBounds = GetAABB(transformB, colliderB);


            // Only consider surfaces beneath or very close
            // to the player's bottom.
            constexpr float groundTolerance = 0.03f;

            if (groundBounds.max.y > playerBounds.min.y + groundTolerance)
                continue;


            // The surface must be within the sensor's vertical range.
            if (groundBounds.max.y < sensor.min.y)
                continue;


            if (CheckAABB(sensor, groundBounds))
            {
                colliderA.grounded = true;
                break;
            }
        }
    }
}


// ------------------------------------------------------------
// Ground sensor
// ------------------------------------------------------------

static AABB GetGroundSensorAABB(
    const TransformComponent& transform,
    const CollisionComponent& collider)
{
    AABB playerBounds = GetAABB(transform, collider);

    glm::vec3 sensorHalfSize =
        collider.groundSensorSize * glm::abs(transform.scale);


    // The sensor slightly overlaps the player's bottom
    // and extends downward.
    constexpr float sensorSkin = 0.02f;

    glm::vec3 center(
        (playerBounds.min.x + playerBounds.max.x) * 0.5f,
        playerBounds.min.y - sensorHalfSize.y + sensorSkin,
        (playerBounds.min.z + playerBounds.max.z) * 0.5f
    );


    return {
        center - sensorHalfSize,
        center + sensorHalfSize
    };
}


// ------------------------------------------------------------
// Collision response
// ------------------------------------------------------------

static void StopVelocityOnAxis(
    PhysicsComponent& physics,
    const glm::vec3& normal)
{
    float velocityIntoSurface =
        glm::dot(physics.velocity, normal);


    // Only stop velocity when moving into the surface.
    if (velocityIntoSurface < 0.0f)
    {
        if (normal.x != 0.0f)
            physics.velocity.x = 0.0f;

        if (normal.y != 0.0f)
            physics.velocity.y = 0.0f;

        if (normal.z != 0.0f)
            physics.velocity.z = 0.0f;
    }
}


// ------------------------------------------------------------
// AABB collision resolution
// ------------------------------------------------------------

static bool ResolveAABB(
    const AABB& a,
    const AABB& b,
    glm::vec3& normal,
    float& penetration)
{
    if (!CheckAABB(a, b))
        return false;


    float overlapX =
        std::min(a.max.x, b.max.x) -
        std::max(a.min.x, b.min.x);

    float overlapY =
        std::min(a.max.y, b.max.y) -
        std::max(a.min.y, b.min.y);

    float overlapZ =
        std::min(a.max.z, b.max.z) -
        std::max(a.min.z, b.min.z);


    // Touching is not penetration.
    // Ground detection handles contact separately.
    if (overlapX <= 0.0f ||
        overlapY <= 0.0f ||
        overlapZ <= 0.0f)
    {
        return false;
    }


    glm::vec3 centerA = (a.min + a.max) * 0.5f;
    glm::vec3 centerB = (b.min + b.max) * 0.5f;


    // Find the axis with the smallest overlap.
    // The normal points from A toward B.

    if (overlapX <= overlapY && overlapX <= overlapZ)
    {
        normal = glm::vec3(
            centerA.x < centerB.x ? 1.0f : -1.0f,
            0.0f,
            0.0f
        );

        penetration = overlapX;
    }
    else if (overlapY <= overlapX && overlapY <= overlapZ)
    {
        normal = glm::vec3(
            0.0f,
            centerA.y < centerB.y ? 1.0f : -1.0f,
            0.0f
        );

        penetration = overlapY;
    }
    else
    {
        normal = glm::vec3(
            0.0f,
            0.0f,
            centerA.z < centerB.z ? 1.0f : -1.0f
        );

        penetration = overlapZ;
    }

    return true;
}
