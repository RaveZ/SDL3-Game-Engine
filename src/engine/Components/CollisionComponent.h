#pragma once

#include <SDL3/SDL.h>

//component that stores an entity's collision data.
struct CollisionComponent
{
	glm::vec3 halfSize = glm::vec3(0.5f, 0.5f, 0.5f); 

	glm::vec3 offset{ 0.0f };

	glm::vec3 groundSensorSize{ 0.4f, 0.05f, 0.4f };
	float groundSensorOffset = 0.05f;

	bool grounded = false;
	bool isStatic = false;

	CollisionComponent() = default;

	CollisionComponent(glm::vec3 size, bool staticObject = false)
		: halfSize(size * 0.5f), isStatic(staticObject)
	{
	}


};