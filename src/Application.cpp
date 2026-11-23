#include "application.h"
#include "engine/Mesh/ModelLoader.h"
#include "engine/Components/CollisionComponent.h"
#include "engine/Components/RenderComponent.h"
#include "engine/Components/TransformComponent.h"
#include "engine/Components/PhysicsComponent.h"
#include "engine/Components/AnimationComponent.h"
#include "engine/Components/HealthComponent.h"
#include "engine/Components/LifetimeComponent.h"
#include "engine/Components/TagComponent.h"


const int Application::SCREEN_WIDTH = 1200;
const int Application::SCREEN_HEIGHT = 700;
const int Application::HALF_WIDTH = SCREEN_WIDTH / 2;
const int Application::HALF_HEIGHT = SCREEN_HEIGHT / 2;
const int Application::LOGICAL_WIDTH = 640;
const int Application::LOGICAL_HEIGHT = 320;

const int MAP_ROWS = 5;
const int MAP_COLS = 100;

void drawParalaxBackground(SDL_Renderer* renderer, SDL_Texture* texture, float xVelocity, float& scrollPos, float scrollFactor, float deltaTime);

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
    gCoordinator.RegisterComponent<AnimationComponent>();
    gCoordinator.RegisterComponent<HealthComponent>();
    gCoordinator.RegisterComponent<LifetimeComponent>();
    gCoordinator.RegisterComponent<TagComponent>();

    //Register Systems
    renderSystem = gCoordinator.RegisterSystem<RenderSystem>();
    movementSystem = gCoordinator.RegisterSystem<MovementSystem>();
    collisionSystem = gCoordinator.RegisterSystem<CollisionSystem>();
    inputSystem = gCoordinator.RegisterSystem<InputSystem>();
    animationSystem = gCoordinator.RegisterSystem<AnimationSystem>();
    lifetimeSystem = gCoordinator.RegisterSystem<LifetimeSystem>();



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

    Signature inputSig;
    inputSig.set(gCoordinator.GetComponentType<TransformComponent>());
    inputSig.set(gCoordinator.GetComponentType<PhysicsComponent>());
    gCoordinator.SetSystemSignature<InputSystem>(inputSig);

    Signature animationSig;
    animationSig.set(gCoordinator.GetComponentType<AnimationComponent>());
    gCoordinator.SetSystemSignature<AnimationSystem>(animationSig);

    Signature lifetimeSig;
    lifetimeSig.set(gCoordinator.GetComponentType<LifetimeComponent>());
    gCoordinator.SetSystemSignature<LifetimeSystem>(lifetimeSig);
    return initSuccess;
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
                    if (event.key.scancode == SDL_SCANCODE_ESCAPE)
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

    handleInput(deltaTime);

    // inputSystem->Update(player, res, state.keys, deltaTime);
    movementSystem->Update(deltaTime);
	collisionSystem->Update(gs, state.renderer, deltaTime);
    // enemyAISystem->Update(player, deltaTime);
    // animationStateSystem->Update(res, deltaTime);
    // animationSystem->Update(deltaTime);
    // lifetimeSystem->Update(deltaTime);


    // --- 4. Render ---
     SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(state.renderer.device);
    SDL_GPUTexture* swapchainTexture = nullptr;
    SDL_AcquireGPUSwapchainTexture(cmd, state.window, &swapchainTexture, nullptr, nullptr);

    if (swapchainTexture) {
        // Let the RenderSystem handle the loop!
        renderSystem->Update(state.renderer, cmd, swapchainTexture, deltaTime);
    }

    SDL_SubmitGPUCommandBuffer(cmd);
}

void Application::handleInput(float deltaTime)
{
    auto& transform =
        gCoordinator.GetComponent<TransformComponent>(player);

    auto& physics =
        gCoordinator.GetComponent<PhysicsComponent>(player);

    float sensitivity = 0.1f;

    // Mouse look
    float mouseX, mouseY;
    SDL_GetRelativeMouseState(&mouseX, &mouseY);

    transform.rotation.y += mouseX * sensitivity;
    cameraPitch -= mouseY * sensitivity;

    cameraPitch = glm::clamp(cameraPitch, -75.0f, 75.0f);

    // Calculate camera direction
    glm::vec3 front;

    front.x = cos(glm::radians(transform.rotation.y)) *
        cos(glm::radians(cameraPitch));

    front.y = sin(glm::radians(cameraPitch));

    front.z = sin(glm::radians(transform.rotation.y)) *
        cos(glm::radians(cameraPitch));

    cameraFront = glm::normalize(front);

    // Calculate horizontal movement directions
    glm::vec3 forward = glm::normalize(
        glm::vec3(cameraFront.x, 0.0f, cameraFront.z)
    );

    glm::vec3 right = glm::normalize(
        glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f))
    );

    // Movement input
    glm::vec3 movement(0.0f);

    if (state.keys[SDL_SCANCODE_W])
        movement += forward;

    if (state.keys[SDL_SCANCODE_S])
        movement -= forward;

    if (state.keys[SDL_SCANCODE_A])
        movement -= right;

    if (state.keys[SDL_SCANCODE_D])
        movement += right;

    // Normalize diagonal movement
    if (glm::length(movement) > 0.0f)
        movement = glm::normalize(movement);

    // Apply movement acceleration
    physics.acceleration.x = movement.x * 30.0f;
    physics.acceleration.z = movement.z * 30.0f;

    // Camera position follows player
    glm::vec3 cameraPos = transform.position;

    // Eye height
    cameraPos.y += 0.7f;

    // Camera matrices
    glm::mat4 view = glm::lookAt(
        cameraPos,
        cameraPos + cameraFront,
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    glm::mat4 proj = glm::perspective(
        glm::radians(45.0f),
        static_cast<float>(state.width) / static_cast<float>(state.height),
        0.1f,
        100.0f
    );

    bool bViewportFocused =
        SDL_GetWindowRelativeMouseMode(state.window);

    if (bViewportFocused)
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
    //floor
    Entity floor = gCoordinator.CreateEntity();

    TransformComponent floorTransform(0.0f, -0.5f, 0.0f);
    floorTransform.scale = glm::vec3(100.0f, 1.0f, 100.0f);
    gCoordinator.AddComponent(floor, CollisionComponent(glm::vec3(0.5f)));

    gCoordinator.AddComponent(floor, floorTransform);

    RenderComponent renderFloor;
    renderFloor.mesh = &res.boxMesh;
    renderFloor.texture = res.greyTexture;
    gCoordinator.AddComponent(floor, renderFloor);

    // --- Chair 1 (Left) ---
    Entity chair1 = gCoordinator.CreateEntity();
    gCoordinator.AddComponent(chair1, TransformComponent(-2.0f, 0.0f, 0.0f)); // X = -2

    RenderComponent renderChair1;
    renderChair1.mesh = &res.chairMesh;
    renderChair1.texture = res.chairTexture;
    gCoordinator.AddComponent(chair1, renderChair1);

    // --- Chair 2 (Right) ---
    Entity chair2 = gCoordinator.CreateEntity();
    gCoordinator.AddComponent(chair2, TransformComponent(2.0f, 0.0f, 0.0f)); // X = 2

    RenderComponent renderChair2;
    renderChair2.mesh = &res.chairMesh;
    renderChair2.texture = res.chairTexture;
    gCoordinator.AddComponent(chair2, renderChair2);

    //box

    Entity box = gCoordinator.CreateEntity();
    gCoordinator.AddComponent(box, TransformComponent(0.0f, 0.0f, 0.0f));

    RenderComponent renderBox;
    renderBox.mesh = &res.boxMesh;
	renderBox.texture = res.whiteTexture;
    gCoordinator.AddComponent(box, renderBox);

    //player
    player = gCoordinator.CreateEntity();

    TransformComponent playerTransform(0.0f, 2.0f, 3.0f);
    playerTransform.scale = glm::vec3(1.0f);

    gCoordinator.AddComponent(player, playerTransform);

    //RenderComponent renderPlayer;
    //renderPlayer.mesh = &res.boxMesh; // Temporary player model
    //renderPlayer.texture = res.whiteTexture;
    //gCoordinator.AddComponent(player, renderPlayer);

    gCoordinator.AddComponent(player, PhysicsComponent{});

    gCoordinator.AddComponent(
        player,
        CollisionComponent(glm::vec3(0.5f, 1.0f, 0.5f))
    );

}
//void Application::createTiles()
//{
//    /*
// *   1 - Ground
// *   2 - Panel
// *   3 - Enemy
// *   4 - Player
// *   5 - Grass
// *   6 - Brick
// */
//    short map[MAP_ROWS][MAP_COLS] = {
//        0, 0, 0, 0, 0, 0, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 0, 0, 3, 2, 3, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 0, 0, 0, 0, 3, 2, 0, 0, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 2, 0, 2, 2, 2, 2, 0, 0, 0, 0, 4, 0, 0, 0, 0, 3, 2, 2, 2, 2, 2, 2, 2, 0, 0, 3, 2, 0, 2, 2, 0, 0, 3, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
//    };
//
//    short foreground[MAP_ROWS][MAP_COLS] = {
//        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//    };
//
//    short background[MAP_ROWS][MAP_COLS] = {
//        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 0, 0, 0, 6, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 0, 0, 0, 0, 6, 6, 6, 0, 0, 0, 0, 0, 0, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 6, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//    };
//
//
//    const auto loadMap = [this](short layer[MAP_ROWS][MAP_COLS])
//        {
//            for (int r = 0; r < MAP_ROWS; r++)
//            {
//                for (int c = 0; c < MAP_COLS; c++)
//                {
//					float posX = static_cast<float>(c * TILE_SIZE);
//					float posY = static_cast<float>(state.logH - (MAP_ROWS - r) * TILE_SIZE);
//                    switch (layer[r][c])
//                    {
//                    case 1: //ground
//                    {
//                        Entity e = gCoordinator.CreateEntity();
//                        gCoordinator.AddComponent(e, TransformComponent(posX, posY));
//                        gCoordinator.AddComponent(e, CollisionComponent(SDL_FRect{ .x = 0, .y = 0, .w = 32, .h = 32 }));
//                        gCoordinator.AddComponent(e, RenderComponent(res.texGround, RenderLayer::LEVEL));
//                        gCoordinator.AddComponent(e, TagComponent(EntityTag::Level));
//                        break;
//                    }
//                    case 2: //panel
//                    {
//                        Entity e = gCoordinator.CreateEntity();
//                        gCoordinator.AddComponent(e, TransformComponent(posX, posY));
//                        gCoordinator.AddComponent(e, CollisionComponent(SDL_FRect{ .x = 0, .y = 0, .w = 32, .h = 32 }));
//                        gCoordinator.AddComponent(e, RenderComponent(res.texPanel, RenderLayer::LEVEL));
//                        gCoordinator.AddComponent(e, TagComponent(EntityTag::Level));
//                        break;
//                    }
//                    case 3: //enemy
//                    {
//                        Entity e = gCoordinator.CreateEntity();
//
//                        gCoordinator.AddComponent(e, TransformComponent(posX, posY));
//                        gCoordinator.AddComponent(e, CollisionComponent(SDL_FRect{ .x = 10, .y = 4, .w = 12, .h = 28 }));
//
//                        PhysicsComponent enemyPhysics;
//                        enemyPhysics.maxSpeedX = 15.0f;
//                        enemyPhysics.useGravity = true;
//                        gCoordinator.AddComponent(e, enemyPhysics);
//
//                        gCoordinator.AddComponent(e, RenderComponent(res.texEnemy, RenderLayer::CHARACTER));
//
//                        gCoordinator.AddComponent(e, TagComponent(EntityTag::Enemy));
//
//                        AnimationComponent enemyAnim;
//                        enemyAnim.texture = res.texEnemy;
//                        enemyAnim.frameCount = 8;
//                        enemyAnim.totalDuration = 1.0f;
//                        enemyAnim.isLooping = true;
//                        gCoordinator.AddComponent(e, enemyAnim);
//
//                        gCoordinator.AddComponent(e, HealthComponent(50, 50));
//                        break;
//                    }
//                    case 4: //player
//                    {
//                        player = gCoordinator.CreateEntity();
//                        gCoordinator.AddComponent(player, TransformComponent(posX, posY));
//                        gCoordinator.AddComponent(player, RenderComponent(res.texIdle, RenderLayer::CHARACTER));
//                        gCoordinator.AddComponent(player, CollisionComponent(SDL_FRect{ .x = 11, .y = 6, .w = 10, .h = 26 }));
//                        gCoordinator.AddComponent(player, PhysicsComponent());
//
//                        AnimationComponent playerAnim;
//                        playerAnim.texture = res.texIdle;
//                        playerAnim.frameCount = 8;
//                        playerAnim.totalDuration = 1.6f;
//                        playerAnim.isLooping = true;
//                        gCoordinator.AddComponent(player, playerAnim);
//
//                        gCoordinator.AddComponent(player, HealthComponent(100, 100));
//                        gCoordinator.AddComponent(player, TagComponent(EntityTag::Player));
//                        break;
//                    }
//                    case 5: //grass
//                    {
//                        Entity e = gCoordinator.CreateEntity();
//                        gCoordinator.AddComponent(e, TransformComponent(posX, posY));
//                        gCoordinator.AddComponent(e, RenderComponent(res.texGrass, RenderLayer::FOREGROUND));
//                        break;
//                    }
//                    case 6: //brick
//                    {
//                        Entity e = gCoordinator.CreateEntity();
//                        gCoordinator.AddComponent(e, TransformComponent(posX, posY));
//                        gCoordinator.AddComponent(e, RenderComponent(res.texBrick, RenderLayer::BACKGROUND));
//                        break;
//                    }
//                    }
//                }
//            }
//        };
//
//    loadMap(map);
//    loadMap(foreground);
//    loadMap(background);
//
//}


void drawParalaxBackground(SDL_Renderer* renderer, SDL_Texture* texture, float xVelocity, float& scrollPos, float scrollFactor, float deltaTime)
{
    scrollPos -= xVelocity * scrollFactor * deltaTime;

    if (scrollPos <= -texture->w)
    {
        scrollPos = 0;
    }

    SDL_FRect dst{
        .x = scrollPos, .y = 30,
        .w = texture->w * 2.0f, .h = static_cast<float>(texture->h)
    };

    SDL_RenderTextureTiled(renderer, texture, nullptr, 1, &dst);
}