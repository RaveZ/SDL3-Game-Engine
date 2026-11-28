#define GLM_ENABLE_EXPERIMENTAL

#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include "Components/CollisionComponent.h"
#include <glm/gtx/euler_angles.hpp>

struct AABB
{
    glm::vec3 min;
    glm::vec3 max;
};

inline bool HasAABBIntersection(const SDL_FRect& a, const SDL_FRect& b)
{
    return (a.x < b.x + b.w && a.x + a.w > b.x &&
        a.y < b.y + b.h && a.y + a.h > b.y);
}

inline bool CheckAABB(const SDL_FRect& a, const SDL_FRect& b, SDL_FRect& outOverlap)
{
    float overlapX = std::min(a.x + a.w, b.x + b.w) - std::max(a.x, b.x);
    float overlapY = std::min(a.y + a.h, b.y + b.h) - std::max(a.y, b.y);

    if (overlapX <= 0.0f || overlapY <= 0.0f) return false;

    outOverlap.x = std::max(a.x, b.x);
    outOverlap.y = std::max(a.y, b.y);
    outOverlap.w = overlapX;
    outOverlap.h = overlapY;

    return true;
}

inline AABB GetAABB(
    const TransformComponent& transform,
    const CollisionComponent& collision)
{
    glm::vec3 center = transform.position + collision.offset;

    // Scale the collider to match the entity's transform.
    glm::vec3 scaledHalfSize =
        collision.halfSize * glm::abs(transform.scale);

    return {
        center - scaledHalfSize,
        center + scaledHalfSize
    };
}

inline AABB GetAABBGrounded(
    const TransformComponent& transform,
    const CollisionComponent& collision)
{
    glm::vec3 scaledHalfSize =
        collision.halfSize * glm::abs(transform.scale);

    glm::vec3 bottomPos =
        transform.position
        + collision.offset
        - glm::vec3(0.0f, scaledHalfSize.y, 0.0f);

    glm::vec3 sensorHalfSize(0.4f, 0.05f, 0.4f);

    return {
        bottomPos - sensorHalfSize,
        bottomPos + sensorHalfSize
    };
}


inline bool CheckAABB(const AABB& a, const AABB& b, AABB& outOverlap)
{
	float overlapX = std::min(a.max.x, b.max.x) - std::max(a.min.x, b.min.x);
	float overlapY = std::min(a.max.y, b.max.y) - std::max(a.min.y, b.min.y);
	float overlapZ = std::min(a.max.z, b.max.z) - std::max(a.min.z, b.min.z);

    if (overlapX <= 0.0f || overlapY <= 0.0f || overlapZ <= 0.0f)
		return false;

    outOverlap.min.x = std::max(a.min.x, b.min.x);
    outOverlap.min.y = std::max(a.min.y, b.min.y);
    outOverlap.min.z = std::max(a.min.z, b.min.z);
    outOverlap.max.x = outOverlap.min.x + overlapX;
    outOverlap.max.y = outOverlap.min.y + overlapY;
	outOverlap.max.z = outOverlap.min.z + overlapZ;

	return true;

}

inline bool HasAABBIntersection(const AABB& a, const AABB& b)
{
    return
        a.min.x <= b.max.x && a.max.x >= b.min.x &&
        a.min.y <= b.max.y && a.max.y >= b.min.y &&
        a.min.z <= b.max.z && a.max.z >= b.min.z;
}

