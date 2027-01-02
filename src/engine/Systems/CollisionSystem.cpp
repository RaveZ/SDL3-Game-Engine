
#include "CollisionSystem.h"

#include "../Components/TransformComponent.h"
#include "../Components/CollisionComponent.h"
#include "../Components/PhysicsComponent.h"


#include <algorithm>
#include <cmath>
#include "../Components/TagComponent.h"
#include "../Components/HealthComponent.h"
#include "../Components/LifetimeComponent.h"

extern Coordinator gCoordinator;


void CollisionSystem::Update(
    GameState& gs,
    Renderer3D& renderer,
    float deltaTime)
{

    std::vector<Entity> entitiesToDestroy;

    for (auto const& entity : mEntities)
    {
		auto& collider = gCoordinator.GetComponent<CollisionComponent>(entity);
        collider.grounded = false;
    }


    for (auto const& entityA : mEntities)
    {
		auto& transformA = gCoordinator.GetComponent<TransformComponent>(entityA);
		auto& collisionA = gCoordinator.GetComponent<CollisionComponent>(entityA);

		AABB boxA = GetAABB(transformA, collisionA);
		AABB groundSensorA = GetAABBGrounded(transformA, collisionA);

        for (auto const& entityB : mEntities)
        {
			if (entityA == entityB) continue;

			auto& transformB = gCoordinator.GetComponent<TransformComponent>(entityB);
			auto& collisionB = gCoordinator.GetComponent<CollisionComponent>(entityB);

			AABB boxB = GetAABB(transformB, collisionB);
            
            if(HasAABBIntersection(groundSensorA, boxB))
            {
                collisionA.grounded = true;
			}

			AABB overlap;
            if (CheckAABB(boxA, boxB, overlap))
            {
				CollisionResponse(entityA, entityB, boxA, boxB, overlap, entitiesToDestroy);
            }
        }


    }

    for (Entity e : entitiesToDestroy)
    {
        gCoordinator.DestroyEntity(e);
    }
}

void CollisionSystem::CollisionResponse(
    Entity entityA, Entity entityB,
    const AABB& boxA, const AABB& boxB, const AABB& overlap,
    std::vector<Entity>& entitiesToDestroy)
{

    auto& transformA =
        gCoordinator.GetComponent<TransformComponent>(entityA);

    PhysicsComponent* physicsA = nullptr;

    if (gCoordinator.HasComponent<PhysicsComponent>(entityA))
    {
        physicsA = &gCoordinator.GetComponent<PhysicsComponent>(entityA);
    }

    // Static objects should not be moved.
    if (!physicsA)
        return;

    float overlapX = overlap.max.x - overlap.min.x;
    float overlapY = overlap.max.y - overlap.min.y;
    float overlapZ = overlap.max.z - overlap.min.z;


	auto* tagA = &gCoordinator.GetComponent<TagComponent>(entityA);
	auto* tagB = &gCoordinator.GetComponent<TagComponent>(entityB);
    

    const auto genericResponse = [&]()
    {
            if (overlapX < overlapY && overlapX < overlapZ)
            {
                if (boxA.min.x + boxA.max.x < boxB.min.x + boxB.max.x)
                {
                    transformA.position.x -= overlapX;

                    if (physicsA->velocity.x > 0.0f)
                        physicsA->velocity.x = 0.0f;
                }
                else
                {
                    transformA.position.x += overlapX;

                    if (physicsA->velocity.x < 0.0f)
                        physicsA->velocity.x = 0.0f;
                }
            }
            else if (overlapY < overlapZ)
            {
                if (boxA.min.y + boxA.max.y < boxB.min.y + boxB.max.y)
                {
                    transformA.position.y -= overlapY;

                    if (physicsA->velocity.y > 0.0f)
                        physicsA->velocity.y = 0.0f;
                }
                else
                {
                    transformA.position.y += overlapY;

                    if (physicsA->velocity.y < 0.0f)
                        physicsA->velocity.y = 0.0f;
                }
            }
            else
            {
                if (boxA.min.z + boxA.max.z < boxB.min.z + boxB.max.z)
                {
                    transformA.position.z -= overlapZ;

                    if (physicsA->velocity.z > 0.0f)
                        physicsA->velocity.z = 0.0f;
                }
                else
                {
                    transformA.position.z += overlapZ;

                    if (physicsA->velocity.z < 0.0f)
                        physicsA->velocity.z = 0.0f;
                }
            }
    };


    if (!tagA || !tagB)
    {
		genericResponse();
        return;
    }

    switch (tagA->tag)
    {
	    case EntityTag::Bullet:
        {
            switch (tagB->tag)
            {
                case EntityTag::Enemy:
                    if (gCoordinator.HasComponent<HealthComponent>(entityB))
                    {
                        auto& enemyHealth = gCoordinator.GetComponent<HealthComponent>(entityB);
                        if (enemyHealth.health > 0)
                        {
                            enemyHealth.health -= 10;
                            if (enemyHealth.health <= 0)
                            {
								entitiesToDestroy.push_back(entityB);
                            }
                        }
						entitiesToDestroy.push_back(entityA);
                    }
                    break;
                default:
                    genericResponse();
                    break;
            }
            break;
        }
        case EntityTag::Enemy:
        {
            switch (tagB->tag)
            {
                case EntityTag::Enemy:
					genericResponse();
                    break;

                default:
                    genericResponse();
                    break;
            }
            break;
		}
        default:
        {
            genericResponse();
            break;
        }
		    
    }
    
}