#pragma once
#include <glm/glm.hpp>

struct TransformComponent
{
    glm::vec3 position;
    glm::vec3 rotation; 
    glm::vec3 scale;

    TransformComponent()
    {
        position = glm::vec3(0.0f);
        rotation = glm::vec3(0.0f);
        scale = glm::vec3(1.0f);
    }
    TransformComponent(float x, float y, float z)
    {
        position = glm::vec3(x, y, z);
        rotation = glm::vec3(0.0f);
        scale = glm::vec3(1.0f);
    }
};