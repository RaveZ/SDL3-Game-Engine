#pragma once

#include <glm/glm.hpp>

struct PhysicsComponent
{
    glm::vec3 velocity{ 0.0f };
    glm::vec3 acceleration{ 0.0f };


    bool useGravity = true;
    float gravity = 9.81f;

    float friction = 5.0f;
};