#pragma once

#include "engine/GameState.h"
#include "engine/SDLState.h"
#include "resources.h"
#include "engine/Systems/RenderSystem.h"
#include "engine/Systems/MovementSystem.h"
#include "engine/Systems/CollisionSystem.h"
#include "engine/Systems/LifetimeSystem.h"
#include "engine/Systems/AISystem.h"
#include "engine/ECS.h"

#ifndef APPLICATION_H
#define APPLICATION_H



class Application
{
public:
    static const int SCREEN_WIDTH;
    static const int SCREEN_HEIGHT;
    static const int HALF_WIDTH;
    static const int HALF_HEIGHT;
	static const int LOGICAL_WIDTH;
	static const int LOGICAL_HEIGHT;

    Application();

    int run();
    bool Initialize();
	void update(float deltaTime);   
	void handleInput(float deltaTime);
    void cleanup();
    void createMap();
	void spawnEnemies(float deltaTime);

private:
    GameState gs;
    SDLState state;
    Resources res;

    //Entities
    Entity player;
    Entity rifle;

    //shooting
    float shootCooldown = 0.0f;
    float shootFireRate = 0.1f;

    //Enemy spawn
	float enemySpawnTimer = 0.0f;
    float enemySpawnCooldown = 1.0f;
	int enemyCount = 0;


    glm::vec3 cameraPos = glm::vec3(0.0f, 1.0f, 3.0f);
    float cameraYaw = -90.0f; // Looking down -Z
    float cameraPitch = 0.0f;
    glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);


    std::shared_ptr<RenderSystem> renderSystem;
    std::shared_ptr<MovementSystem> movementSystem;
    std::shared_ptr<CollisionSystem> collisionSystem;
    std::shared_ptr<LifetimeSystem> lifetimeSystem;
	std::shared_ptr<AISystem> aiSystem;

};


#endif // APPLICATION_H
