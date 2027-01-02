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

struct Ray
{
    glm::vec3 origin;
    glm::vec3 direction;
};
struct Sphere
{
    glm::vec3 center;
    float radius;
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

inline glm::vec3 GetForwardVector(const TransformComponent& transform)
{
    // Convert degrees to radians (assuming your transform.rotation is in degrees)
    float yaw = glm::radians(transform.rotation.y);
    float pitch = glm::radians(transform.rotation.x);

    // Calculate the direction vector
    glm::vec3 direction;
    direction.x = cos(yaw) * cos(pitch);
    direction.y = sin(pitch);
    direction.z = sin(yaw) * cos(pitch);

    return glm::normalize(direction);
}

inline float DotProduct(const glm::vec3& a, const glm::vec3& b)
{
    return (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
}

inline glm::vec3 CrossProduct(const glm::vec3& a, const glm::vec3& b)
{
    return glm::vec3(
        (a.y * b.z) - (a.z * b.y),
        (a.z * b.x) - (a.x * b.z),
        (a.x * b.y) - (a.y * b.x)
    );
}

inline float Lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

inline glm::vec3 LerpVec3(const glm::vec3& a, const glm::vec3& b, float t)
{
    return a + (b - a) * t;
}

inline Sphere GetSphere(
    const TransformComponent& transform,
    const CollisionComponent& collision)
{
    glm::vec3 center = transform.position + collision.offset;

    glm::vec3 scale = glm::abs(transform.scale);

    float maxScale = std::max(
        scale.x,
        std::max(scale.y, scale.z)
    );

    float radius = collision.halfSize.x * maxScale;

    return {
        center,
        radius
    };
}

inline bool CheckSphere(const Sphere& a, const Sphere& b)
{
    glm::vec3 difference = a.center - b.center;

    float distanceSquared = glm::dot(difference, difference);

    float radiusSum = a.radius + b.radius;

    return distanceSquared <= radiusSum * radiusSum;
}

inline bool CheckRayAABB(
    const Ray& ray,
    const AABB& box,
    float& outDistance)
{
    float tMin = 0.0f;
    float tMax = FLT_MAX;

    for (int i = 0; i < 3; i++)
    {
        float origin = ray.origin[i];
        float direction = ray.direction[i];

        float min = box.min[i];
        float max = box.max[i];

        if (std::abs(direction) < 0.000001f)
        {
            if (origin < min || origin > max)
                return false;
        }
        else
        {
            float t1 = (min - origin) / direction;
            float t2 = (max - origin) / direction;

            if (t1 > t2)
                std::swap(t1, t2);

            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);

            if (tMin > tMax)
                return false;
        }
    }

    outDistance = tMin;

    return true;
}