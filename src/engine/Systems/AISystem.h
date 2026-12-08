#pragma once

#include "../ECS.h"
#include "../GameState.h"

class AISystem : public System 
{

public:
	void Update(GameState& gs, float deltaTime, Entity player);
};