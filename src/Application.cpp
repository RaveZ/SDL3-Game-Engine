#define GLM_ENABLE_EXPERIMENTAL


#include "application.h"
#include "engine/Mesh/ModelLoader.h"
#include "engine/Components/CollisionComponent.h"
#include "engine/Components/RenderComponent.h"
#include "engine/Components/TransformComponent.h"
#include "engine/Components/PhysicsComponent.h"
#include "engine/Components/HealthComponent.h"
#include "engine/Components/LifetimeComponent.h"
#include "engine/Components/TagComponent.h"
#include <glm/gtx/euler_angles.hpp>


const int Application::SCREEN_WIDTH = 1200;
const int Application::SCREEN_HEIGHT = 700;
const int Application::HALF_WIDTH = SCREEN_WIDTH / 2;
const int Application::HALF_HEIGHT = SCREEN_HEIGHT / 2;
const int Application::LOGICAL_WIDTH = 640;
const int Application::LOGICAL_HEIGHT = 320;

const int MAX_ENEMIES = 1000;

const int MAP_ROWS = 5;
const int MAP_COLS = 100;


Application::Application()
{
}

bool Application::Initialize()
{
    state = SDLState();
    state.width = SCREEN_WIDTH;
    state.height = SCREEN_HEIGHT;
    state.logW = LOGICAL_WIDTH;
    state.logH = LOGICAL_HEIGHT;

   
    bool initSuccess = true;
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error initializing SDL3", nullptr);
        initSuccess = false;
    }

    //create window
    state.window = SDL_CreateWindow("SDL3 Demo", state.width, state.height, SDL_WINDOW_RESIZABLE);

    if (!state.window)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating window", nullptr);
        cleanup();
        initSuccess = false;
    }
    SDL_SetWindowRelativeMouseMode(state.window, true);

    if (!state.renderer.Init(state.window)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error initializing 3D Renderer", nullptr);
        cleanup();
        initSuccess = false;
    }

    

    //create mixer device
    MIX_Init();
    state.mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    if (!state.mixer)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating mixer device", state.window);
        cleanup();
        initSuccess = false;
    }

   

    gCoordinator.Init();

    
    //Register Components
    gCoordinator.RegisterComponent<TransformComponent>();
    gCoordinator.RegisterComponent<CollisionComponent>();
    gCoordinator.RegisterComponent<RenderComponent>();
    gCoordinator.RegisterComponent<PhysicsComponent>();    
    gCoordinator.RegisterComponent<HealthComponent>();
    gCoordinator.RegisterComponent<LifetimeComponent>();
    gCoordinator.RegisterComponent<TagComponent>();

    //Register Systems
    renderSystem = gCoordinator.RegisterSystem<RenderSystem>();
    movementSystem = gCoordinator.RegisterSystem<MovementSystem>();
    collisionSystem = gCoordinator.RegisterSystem<CollisionSystem>();
    lifetimeSystem = gCoordinator.RegisterSystem<LifetimeSystem>();
	aiSystem = gCoordinator.RegisterSystem<AISystem>();



    Signature renderSig;
    renderSig.set(gCoordinator.GetComponentType<RenderComponent>());
    renderSig.set(gCoordinator.GetComponentType<TransformComponent>());
    gCoordinator.SetSystemSignature<RenderSystem>(renderSig);

    Signature movementSig;
    movementSig.set(gCoordinator.GetComponentType<PhysicsComponent>());
    movementSig.set(gCoordinator.GetComponentType<TransformComponent>());
    gCoordinator.SetSystemSignature<MovementSystem>(movementSig);

    Signature collisionSig;
    collisionSig.set(gCoordinator.GetComponentType<CollisionComponent>());
    collisionSig.set(gCoordinator.GetComponentType<TransformComponent>());
    gCoordinator.SetSystemSignature<CollisionSystem>(collisionSig);


    Signature lifetimeSig;
    lifetimeSig.set(gCoordinator.GetComponentType<LifetimeComponent>());
    gCoordinator.SetSystemSignature<LifetimeSystem>(lifetimeSig);
    return initSuccess;

	Signature aiSig;
    aiSig.set(gCoordinator.GetComponentType<TagComponent>());
	aiSig.set(gCoordinator.GetComponentType<TransformComponent>());
	gCoordinator.SetSystemSignature<AISystem>(aiSig);
}


int Application::run()
{
    if (!Initialize())
    {
        return 1;
    }

    //load the assets
    res.load(state);


    //setup game data
    gs = GameState(state);
    createMap();
    uint64_t prevTime = SDL_GetTicks();



    //start the game loop
    bool running = true;
    while (running)
    {
        uint64_t nowTime = SDL_GetTicks();
        float deltaTime = (nowTime - prevTime) / 1000.f; // convert to seconds 
        SDL_Event event{ 0 };
        while (SDL_PollEvent(&event))
        {
            switch (event.type)
            {
                case SDL_EVENT_QUIT:
                {
                    running = false;
                    break;
                }
                case SDL_EVENT_WINDOW_RESIZED:
                {
                    state.width = event.window.data1;
                    state.height = event.window.data2;
                    break;
                }
                case SDL_EVENT_KEY_UP:
                {
                    if (event.key.scancode == SDL_SCANCODE_F10)
                    {
                        gs.debugMode = !gs.debugMode;
                    }

                    if (event.key.scancode == SDL_SCANCODE_F11)
                    {
                        state.fullscreen = !state.fullscreen;
                        SDL_SetWindowFullscreen(state.window, state.fullscreen);
                    }
                    if (event.key.scancode == SDL_SCANCODE_LALT)
                    {
                        SDL_SetWindowRelativeMouseMode(state.window, false);
                    }
                    break;
                }
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                {
                    // If left click, lock the mouse to the window
                    if (event.button.button == SDL_BUTTON_LEFT && SDL_GetWindowRelativeMouseMode(state.window) == false)
                    {
                        SDL_SetWindowRelativeMouseMode(state.window, true);
                    }
                    break;
                }
                case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                {
                    state.width = event.window.data1;
                    state.height = event.window.data2;

                    state.renderer.ResizeDepthTexture(state.window);

                    break;
                }

            }
            
        }

        update(deltaTime);
       
        prevTime = nowTime;
    }

    cleanup();
    return 0;

}

void Application::update(float deltaTime)
{

    std::string title =
        "SDL Game | Entities: " +
        std::to_string(gCoordinator.GetEntityCount());

    SDL_SetWindowTitle(state.window, title.c_str());

    if (shootCooldown > 0.0f)
    {
        shootCooldown -= deltaTime;
    }
    handleInput(deltaTime);

    movementSystem->Update(deltaTime);
	collisionSystem->Update(gs, state.renderer, deltaTime);
    aiSystem->Update(gs, deltaTime, player);
    lifetimeSystem->Update(deltaTime);

	spawnEnemies(deltaTime);
    
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(state.renderer.device);
    SDL_GPUTexture* swapchainTexture = nullptr;
    SDL_AcquireGPUSwapchainTexture(cmd, state.window, &swapchainTexture, nullptr, nullptr);

    if (swapchainTexture) {
        renderSystem->Update(state.renderer, cmd, swapchainTexture, deltaTime);
    }

    SDL_SubmitGPUCommandBuffer(cmd);
}

void Application::handleInput(float deltaTime)
{
    bool bViewportFocused = SDL_GetWindowRelativeMouseMode(state.window);
    if (!bViewportFocused) return;

    auto& transform = gCoordinator.GetComponent<TransformComponent>(player);
    auto& physics = gCoordinator.GetComponent<PhysicsComponent>(player);

    float sensitivity = 0.1f;

    // Mouse look
    float mouseX, mouseY;
    SDL_GetRelativeMouseState(&mouseX, &mouseY);

    transform.rotation.y += mouseX * sensitivity;
    cameraPitch -= mouseY * sensitivity;
    cameraPitch = glm::clamp(cameraPitch, -65.0f, 55.0f);

    // Calculate camera direction
    glm::vec3 front;
    front.x = cos(glm::radians(transform.rotation.y)) * cos(glm::radians(cameraPitch));
    front.y = sin(glm::radians(cameraPitch));
    front.z = sin(glm::radians(transform.rotation.y)) * cos(glm::radians(cameraPitch));
    cameraFront = glm::normalize(front);

    // Calculate horizontal movement directions
    glm::vec3 forward = glm::normalize(glm::vec3(cameraFront.x, 0.0f, cameraFront.z));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));

    // Movement input
    glm::vec3 movement(0.0f);
    if (state.keys[SDL_SCANCODE_W]) movement += forward;
    if (state.keys[SDL_SCANCODE_S]) movement -= forward;
    if (state.keys[SDL_SCANCODE_A]) movement -= right;
    if (state.keys[SDL_SCANCODE_D]) movement += right;

    if (glm::length(movement) > 0.0f)
    {
        movement = glm::normalize(movement);
        float moveSpeed = 5.0f;
        physics.velocity.x = movement.x * moveSpeed;
        physics.velocity.z = movement.z * moveSpeed;
    }

    // Camera position follows player
    glm::vec3 cameraPos = transform.position;
    cameraPos.y += 0.7f; 

    //WEAPON 
    if (gCoordinator.HasComponent<TransformComponent>(rifle))
    {
        auto& rifleTransform = gCoordinator.GetComponent<TransformComponent>(rifle);

        glm::vec3 weaponPos = cameraPos;
        weaponPos += right * 0.3f;        
        weaponPos += glm::vec3(0, -0.25f, 0); 
        weaponPos += cameraFront * .8f;   

        rifleTransform.position = weaponPos;

        
        glm::mat4 cameraRotation(1.0f);

        cameraRotation = glm::rotate( cameraRotation, glm::radians(-transform.rotation.y), glm::vec3(0, 1, 0));

        cameraRotation = glm::rotate(
            cameraRotation,
            glm::radians(cameraPitch),
            glm::vec3(0, 0, 1)
        );

        float rx, ry, rz;

        glm::extractEulerAngleXYZ(cameraRotation, rx, ry, rz);

        rifleTransform.rotation = glm::degrees(glm::vec3(rx, ry, rz));

        //Shooting
        Uint32 mouseButtons = SDL_GetMouseState(nullptr, nullptr);

        bool bShootPressed = (mouseButtons & SDL_BUTTON_LEFT) != 0;

        if (bShootPressed && shootCooldown <= 0.0f)
        {
            shootCooldown = shootFireRate;

            Entity bullet = gCoordinator.CreateEntity();


            glm::vec3 bulletPosition = cameraPos + right * 0.35f + glm::vec3(0.0f, -.1f, 0.0f) + cameraFront * 1.2f;

            TransformComponent bulletTransform(bulletPosition.x, bulletPosition.y, bulletPosition.z);

            bulletTransform.scale = glm::vec3(0.1f);


            gCoordinator.AddComponent(bullet, bulletTransform);

            PhysicsComponent bulletPhysics;

            glm::vec3 aimPoint = cameraPos + cameraFront * 10000.0f;
            glm::vec3 bulletDirection = glm::normalize(aimPoint - bulletPosition);

            bulletPhysics.velocity = bulletDirection * 100.f;
			bulletPhysics.useGravity = false;

            gCoordinator.AddComponent(bullet, bulletPhysics);
            gCoordinator.AddComponent( bullet, CollisionComponent(glm::vec3(0.05f)) );

            RenderComponent bulletRender;
            bulletRender.mesh = &res.sphereMesh;
            bulletRender.texture = res.redTexture;

            gCoordinator.AddComponent(bullet, bulletRender);

            gCoordinator.AddComponent(bullet, LifetimeComponent(3.0f));

            gCoordinator.AddComponent(bullet, TagComponent(EntityTag::Bullet));
        }
    }

    // Camera matrices
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)state.width / (float)state.height, 0.1f, 100.0f);

    state.renderer.UpdateCamera(view, proj);
    

    
}




void Application::cleanup()
{
    res.unload();
    state.renderer.Cleanup();

    SDL_DestroyWindow(state.window);
    SDL_Quit();
}


void Application::createMap()
{
    //Player
    player = gCoordinator.CreateEntity();

    TransformComponent playerTransform(0.0f, 2.0f, 3.0f);
    playerTransform.scale = glm::vec3(1.0f);
    playerTransform.rotation.y = -90.0f;

    gCoordinator.AddComponent(player, playerTransform);

    PhysicsComponent playerPhysics;
    playerPhysics.friction = 30.f;
    gCoordinator.AddComponent(player, playerPhysics);

    gCoordinator.AddComponent(player, TagComponent(EntityTag::Player));
    gCoordinator.AddComponent(
        player,
        CollisionComponent(glm::vec3(0.5f, 1.0f, 0.5f))
    );

    //Rifle (child of player)
    rifle = gCoordinator.CreateEntity();

	TransformComponent rifleTransform(0.0f, 0.0f, 0.0f);
	rifleTransform.scale = glm::vec3(0.025f);
    gCoordinator.AddComponent(rifle, rifleTransform);

    RenderComponent renderRifle;
    renderRifle.mesh = &res.rifle;
    renderRifle.texture = res.rifleTexture;
    gCoordinator.AddComponent(rifle, renderRifle);


    //floor
    Entity floor = gCoordinator.CreateEntity();

    TransformComponent floorTransform(0.0f, -0.5f, 0.0f);
    floorTransform.scale = glm::vec3(1000.0f, 1.0f, 1000.0f);
    gCoordinator.AddComponent(floor, CollisionComponent(glm::vec3(0.5f)));

    gCoordinator.AddComponent(floor, floorTransform);

    RenderComponent renderFloor;
    renderFloor.mesh = &res.boxMesh;
    renderFloor.texture = res.greyTexture;
    gCoordinator.AddComponent(floor, renderFloor);

	

    // --- Chair 2 (Right) ---
    Entity chair2 = gCoordinator.CreateEntity();
    gCoordinator.AddComponent(chair2, TransformComponent(2.0f, 0.0f, 0.0f)); // X = 2

    RenderComponent renderChair2;
    renderChair2.mesh = &res.chairMesh;
    renderChair2.texture = res.chairTexture;
    gCoordinator.AddComponent(chair2, renderChair2);

   

}

void Application::spawnEnemies(float deltaTime)
{
	enemySpawnTimer += deltaTime;
    auto& playerTransform = gCoordinator.GetComponent<TransformComponent>(player);
    glm::vec3 playerPos = playerTransform.position;

    if(enemyCount >= MAX_ENEMIES)
    {
        return;
	}
    if (enemySpawnTimer >= enemySpawnCooldown)
    {
        enemySpawnTimer = 0.0f;

        for (int i = 0; i < 5; i++)
        {
            enemyCount++;
            Entity enemy = gCoordinator.CreateEntity();
            TransformComponent enemyTransform = TransformComponent(-1.0f, 1.0f, 0.0f);
            enemyTransform.scale = glm::vec3(0.5f);

            //spawn the enemy at a random position around the player
            float angle = static_cast<float>(rand()) / RAND_MAX * 2.0f * 3.14159f;
            const float radius = 20.0f;

            glm::vec3 spawnOffset = glm::vec3(cos(angle) * radius, 10.0f, sin(angle) * radius);
            glm::vec3 spawnPos = playerPos + spawnOffset;
            enemyTransform.position = spawnPos;
            gCoordinator.AddComponent(enemy, enemyTransform);

            RenderComponent enemyRender;
            enemyRender.mesh = &res.enemy;
            enemyRender.texture = res.enemyTexture;
            gCoordinator.AddComponent(enemy, enemyRender);

			gCoordinator.AddComponent(enemy, CollisionComponent(glm::vec3(2.f)));

            PhysicsComponent enemyPhysics;
            enemyPhysics.useGravity = false;
            gCoordinator.AddComponent(enemy, enemyPhysics);

			gCoordinator.AddComponent(enemy, TagComponent(EntityTag::Enemy));
			gCoordinator.AddComponent(enemy, HealthComponent(10, 10));

        }
    }

}
