#include "RenderSystem.h"
#include "../Components/TransformComponent.h"
#include "../Components/RenderComponent.h"
#include "../ECS.h"

extern Coordinator gCoordinator;

void RenderSystem::Update(
    Renderer3D& renderer,
    SDL_GPUCommandBuffer* cmd,
    SDL_GPUTexture* swapchainTexture,
    float deltaTime)
{
    SDL_GPURenderPass* renderPass =
        renderer.BeginFrame(cmd, swapchainTexture);

    for (auto const& entity : mEntities)
    {
        auto& renderComp =
            gCoordinator.GetComponent<RenderComponent>(entity);

        auto& transformComp =
            gCoordinator.GetComponent<TransformComponent>(entity);


        if (!renderComp.mesh || !renderComp.texture)
            continue;


        renderer.DrawMesh(
            cmd,
            renderPass,
            renderComp.mesh,
            renderComp.texture,
            transformComp
        );
    }


    renderer.EndFrame(renderPass);
}