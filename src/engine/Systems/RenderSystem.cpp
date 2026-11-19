#include "RenderSystem.h"
#include "../Components/TransformComponent.h"
#include "../Components/RenderComponent.h"
#include "../ECS.h"
#include <map>
#include <vector>

extern Coordinator gCoordinator;

void RenderSystem::Update(Renderer3D& renderer, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* swapchainTexture, float deltaTime)
{
    SDL_GPURenderPass* renderPass = renderer.BeginFrame(cmd, swapchainTexture);

    for (auto const& entity : mEntities)
    {
        auto& renderComp = gCoordinator.GetComponent<RenderComponent>(entity);

        if (renderComp.mesh == nullptr || renderComp.texture == nullptr) continue;


        // 3. Call the renderer to draw the mesh
        renderer.DrawMesh(renderPass, renderComp.mesh, renderComp.texture);
    }

    // 4. End the Render Pass
    renderer.EndFrame(renderPass);
}