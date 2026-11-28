
#pragma once

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <vector>
#include <string>
#include <fstream>
#include <cstring>
#include <cstdint>
#include <cstddef>
#include <algorithm>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Mesh/Mesh.h"
#include "Components/TransformComponent.h"

static constexpr Uint32 MAX_OBJECTS = 1000;

class Renderer3D {
public:

    SDL_GPUDevice* device = nullptr;
    SDL_GPUGraphicsPipeline* pipeline = nullptr;
    SDL_GPUBuffer* cameraBuffer = nullptr;

    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUTexture* depthTexture = nullptr;

    // Renderer-owned GPU resources created by LoadMeshToGPU / LoadTexture.
    std::vector<SDL_GPUBuffer*> ownedMeshBuffers;
    std::vector<SDL_GPUTexture*> ownedTextures;

    SDL_Window* claimedWindow = nullptr;


    SDL_GPUTextureFormat swapchainFormat =
        SDL_GPU_TEXTUREFORMAT_INVALID;

    glm::mat4 currentViewProj = glm::mat4(1.0f);


    // =========================================================
    // INITIALIZATION
    // =========================================================

    bool Init(SDL_Window* window) {

        SDL_SetHint(SDL_HINT_GPU_DRIVER, "direct3d12");

        device = SDL_CreateGPUDevice(
            SDL_GPU_SHADERFORMAT_DXIL,
            true,
            NULL
        );

        if (!device) {
            SDL_Log("Failed to create GPU device: %s", SDL_GetError());
            return false;
        }

        if (!SDL_ClaimWindowForGPUDevice(device, window)) {
            SDL_Log("Failed to claim window: %s", SDL_GetError());
            Cleanup();
            return false;
        }

        claimedWindow = window;

        swapchainFormat =
            SDL_GetGPUSwapchainTextureFormat(device, window);

        if (swapchainFormat == SDL_GPU_TEXTUREFORMAT_INVALID) {
            SDL_Log("Invalid swapchain format!");
            Cleanup();
            return false;
        }

        if (!CreateDepthTexture(window)) {
            Cleanup();
            return false;
        }

        // Camera buffer
        SDL_GPUBufferCreateInfo camBufInfo = {};

        camBufInfo.usage =
            SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;

        camBufInfo.size =
            sizeof(glm::mat4) * MAX_OBJECTS;

        cameraBuffer =
            SDL_CreateGPUBuffer(device, &camBufInfo);

        // Sampler
        SDL_GPUSamplerCreateInfo samplerInfo = {};

        samplerInfo.min_filter = SDL_GPU_FILTER_LINEAR;
        samplerInfo.mag_filter = SDL_GPU_FILTER_LINEAR;

        samplerInfo.mipmap_mode =
            SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;

        samplerInfo.address_mode_u =
            SDL_GPU_SAMPLERADDRESSMODE_REPEAT;

        samplerInfo.address_mode_v =
            SDL_GPU_SAMPLERADDRESSMODE_REPEAT;

        samplerInfo.address_mode_w =
            SDL_GPU_SAMPLERADDRESSMODE_REPEAT;

        sampler = SDL_CreateGPUSampler(device, &samplerInfo);

        if (!sampler) {
            SDL_Log("Failed to create sampler: %s", SDL_GetError());
            Cleanup();
            return false;
        }


        // Create graphics pipeline.
        CreatePipeline(
            "shaders/vertex.dxil",
            "shaders/pixel.dxil"
        );

        if (!pipeline) {
            SDL_Log("Renderer initialization failed: pipeline is null.");
            Cleanup();
            return false;
        }

        SDL_Log("Renderer initialized successfully!");

        return true;
    }


    void ResizeDepthTexture(SDL_Window* window)
    {
        int width, height;
        SDL_GetWindowSizeInPixels(window, &width, &height);

        if (width <= 0 || height <= 0)
            return;

        // Release the old depth texture.
        if (depthTexture)
        {
            SDL_ReleaseGPUTexture(device, depthTexture);
            depthTexture = nullptr;
        }

        SDL_GPUTextureCreateInfo depthInfo = {};

        depthInfo.type = SDL_GPU_TEXTURETYPE_2D;
        depthInfo.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

        depthInfo.width = width;
        depthInfo.height = height;

        depthInfo.layer_count_or_depth = 1;
        depthInfo.num_levels = 1;

        depthInfo.usage =
            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;

        depthTexture = SDL_CreateGPUTexture(device, &depthInfo);

        if (!depthTexture)
        {
            SDL_Log("Failed to resize depth texture: %s", SDL_GetError());
        }
    }

    // =========================================================
    // LOAD MESH TO GPU
    // =========================================================

    void LoadMeshToGPU(ModelData& mesh) {

        if (!device) {
            SDL_Log("Cannot upload mesh: GPU device is null.");
            return;
        }

        if (mesh.vertices.empty() || mesh.indices.empty()) {
            SDL_Log("WARNING: Attempted to upload an empty mesh!");
            return;
        }

        // Avoid allocating a second set of GPU buffers for the same ModelData.
        if (mesh.vertexBuffer || mesh.indexBuffer) {
            SDL_Log("WARNING: Mesh already has GPU buffers; skipping upload.");
            return;
        }

        Uint32 vSize = static_cast<Uint32>(
            mesh.vertices.size() * sizeof(Vertex)
            );

        Uint32 iSize = static_cast<Uint32>(
            mesh.indices.size() * sizeof(uint32_t)
            );

        mesh.indexCount =
            static_cast<uint32_t>(mesh.indices.size());

        SDL_GPUBufferCreateInfo vBufInfo = {};

        vBufInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        vBufInfo.size = vSize;

        mesh.vertexBuffer =
            SDL_CreateGPUBuffer(device, &vBufInfo);

        SDL_GPUBufferCreateInfo iBufInfo = {};

        iBufInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
        iBufInfo.size = iSize;

        mesh.indexBuffer =
            SDL_CreateGPUBuffer(device, &iBufInfo);

        if (mesh.vertexBuffer)
            ownedMeshBuffers.push_back(mesh.vertexBuffer);
        if (mesh.indexBuffer)
            ownedMeshBuffers.push_back(mesh.indexBuffer);

        if (!mesh.vertexBuffer || !mesh.indexBuffer) {
            SDL_Log("Failed to create mesh GPU buffers: %s", SDL_GetError());
            return;
        }

        SDL_GPUCommandBuffer* cmd =
            SDL_AcquireGPUCommandBuffer(device);

        if (!cmd) {
            SDL_Log("Failed to acquire GPU command buffer!");
            return;
        }

        // Vertex transfer buffer.
        SDL_GPUTransferBufferCreateInfo tInfoV = {};

        tInfoV.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        tInfoV.size = vSize;

        SDL_GPUTransferBuffer* tBufV =
            SDL_CreateGPUTransferBuffer(device, &tInfoV);

        // Index transfer buffer.
        SDL_GPUTransferBufferCreateInfo tInfoI = {};

        tInfoI.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        tInfoI.size = iSize;

        SDL_GPUTransferBuffer* tBufI =
            SDL_CreateGPUTransferBuffer(device, &tInfoI);

        if (!tBufV || !tBufI) {
            SDL_Log("Failed to create mesh transfer buffers!");

            if (tBufV) SDL_ReleaseGPUTransferBuffer(device, tBufV);
            if (tBufI) SDL_ReleaseGPUTransferBuffer(device, tBufI);

            SDL_CancelGPUCommandBuffer(cmd);
            return;
        }

        // Upload vertices.
        void* mappedV =
            SDL_MapGPUTransferBuffer(device, tBufV, false);

        if (!mappedV) {
            SDL_ReleaseGPUTransferBuffer(device, tBufV);
            SDL_ReleaseGPUTransferBuffer(device, tBufI);
            SDL_CancelGPUCommandBuffer(cmd);
            return;
        }

        memcpy(mappedV, mesh.vertices.data(), vSize);

        SDL_UnmapGPUTransferBuffer(device, tBufV);

        SDL_GPUCopyPass* copyPassV =
            SDL_BeginGPUCopyPass(cmd);

        SDL_GPUTransferBufferLocation vLoc = {};
        vLoc.transfer_buffer = tBufV;

        SDL_GPUBufferRegion vReg = {};
        vReg.buffer = mesh.vertexBuffer;
        vReg.size = vSize;

        SDL_UploadToGPUBuffer(
            copyPassV,
            &vLoc,
            &vReg,
            false
        );

        SDL_EndGPUCopyPass(copyPassV);


        // Upload indices.
        void* mappedI =
            SDL_MapGPUTransferBuffer(device, tBufI, false);

        if (!mappedI) {
            SDL_ReleaseGPUTransferBuffer(device, tBufV);
            SDL_ReleaseGPUTransferBuffer(device, tBufI);
            SDL_CancelGPUCommandBuffer(cmd);
            return;
        }

        memcpy(mappedI, mesh.indices.data(), iSize);

        SDL_UnmapGPUTransferBuffer(device, tBufI);

        SDL_GPUCopyPass* copyPassI =
            SDL_BeginGPUCopyPass(cmd);

        SDL_GPUTransferBufferLocation iLoc = {};
        iLoc.transfer_buffer = tBufI;

        SDL_GPUBufferRegion iReg = {};
        iReg.buffer = mesh.indexBuffer;
        iReg.size = iSize;

        SDL_UploadToGPUBuffer(
            copyPassI,
            &iLoc,
            &iReg,
            false
        );

        SDL_EndGPUCopyPass(copyPassI);

        SDL_SubmitGPUCommandBuffer(cmd);

        SDL_ReleaseGPUTransferBuffer(device, tBufV);
        SDL_ReleaseGPUTransferBuffer(device, tBufI);
    }


    bool CreateDepthTexture(SDL_Window* window)
    {
        int width, height;
        SDL_GetWindowSizeInPixels(window, &width, &height);

        SDL_GPUTextureCreateInfo depthInfo = {};

        depthInfo.type = SDL_GPU_TEXTURETYPE_2D;
        depthInfo.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

        depthInfo.width = width;
        depthInfo.height = height;

        depthInfo.layer_count_or_depth = 1;
        depthInfo.num_levels = 1;

        depthInfo.usage =
            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;

        depthTexture = SDL_CreateGPUTexture(device, &depthInfo);

        if (!depthTexture)
        {
            SDL_Log("Failed to create depth texture: %s", SDL_GetError());
            return false;
        }

        return true;
    }

    // =========================================================
    // LOAD TEXTURE
    // =========================================================

    SDL_GPUTexture* LoadTexture(const std::string& filepath) {

        if (!device) {
            SDL_Log("Cannot load texture: GPU device is null.");
            return nullptr;
        }

        SDL_Surface* surface = IMG_Load(filepath.c_str());

        if (!surface) {
            SDL_Log("Failed to load texture %s: %s",
                filepath.c_str(), SDL_GetError());

            return nullptr;
        }

        SDL_Surface* converted =
            SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);

        SDL_DestroySurface(surface);

        if (!converted) {
            SDL_Log("Failed to convert texture: %s", SDL_GetError());
            return nullptr;
        }

        SDL_GPUTextureCreateInfo texInfo = {};

        texInfo.type = SDL_GPU_TEXTURETYPE_2D;
        texInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

        texInfo.width = converted->w;
        texInfo.height = converted->h;

        texInfo.layer_count_or_depth = 1;
        texInfo.num_levels = 1;

        texInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;

        SDL_GPUTexture* texture =
            SDL_CreateGPUTexture(device, &texInfo);

        if (!texture) {
            SDL_DestroySurface(converted);
            return nullptr;
        }

        Uint32 dataSize =
            static_cast<Uint32>(converted->w * converted->h * 4);

        SDL_GPUTransferBufferCreateInfo tInfo = {};

        tInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        tInfo.size = dataSize;

        SDL_GPUTransferBuffer* tBuf =
            SDL_CreateGPUTransferBuffer(device, &tInfo);

        if (!tBuf) {
            SDL_DestroySurface(converted);
            SDL_ReleaseGPUTexture(device, texture);
            return nullptr;
        }

        void* mapped =
            SDL_MapGPUTransferBuffer(device, tBuf, false);

        if (!mapped) {
            SDL_DestroySurface(converted);
            SDL_ReleaseGPUTransferBuffer(device, tBuf);
            SDL_ReleaseGPUTexture(device, texture);
            return nullptr;
        }

        Uint8* destination = static_cast<Uint8*>(mapped);
        Uint8* source = static_cast<Uint8*>(converted->pixels);

        for (int y = 0; y < converted->h; ++y) {
            memcpy(
                destination + y * converted->w * 4,
                source + y * converted->pitch,
                converted->w * 4
            );
        }

        SDL_UnmapGPUTransferBuffer(device, tBuf);

        SDL_DestroySurface(converted);

        SDL_GPUCommandBuffer* cmd =
            SDL_AcquireGPUCommandBuffer(device);

        if (!cmd) {
            SDL_ReleaseGPUTransferBuffer(device, tBuf);
            SDL_ReleaseGPUTexture(device, texture);
            return nullptr;
        }

        SDL_GPUCopyPass* copyPass =
            SDL_BeginGPUCopyPass(cmd);

        SDL_GPUTextureTransferInfo tLoc = {};
        tLoc.transfer_buffer = tBuf;

        tLoc.pixels_per_row = texInfo.width;
        tLoc.rows_per_layer = texInfo.height;

        SDL_GPUTextureRegion tReg = {};

        tReg.texture = texture;
        tReg.w = texInfo.width;
        tReg.h = texInfo.height;
        tReg.d = 1;

        SDL_UploadToGPUTexture(
            copyPass,
            &tLoc,
            &tReg,
            false
        );

        SDL_EndGPUCopyPass(copyPass);

        if (!SDL_SubmitGPUCommandBuffer(cmd)) {
            SDL_ReleaseGPUTransferBuffer(device, tBuf);
            SDL_ReleaseGPUTexture(device, texture);
            return nullptr;
        }

        SDL_ReleaseGPUTransferBuffer(device, tBuf);

        // Renderer owns successfully loaded textures until Cleanup().
        ownedTextures.push_back(texture);
        return texture;
    }


    // =========================================================
    // CAMERA
    // =========================================================

    void UpdateCamera(
        const glm::mat4& view,
        const glm::mat4& proj
    ) {
        currentViewProj = proj * view;
    }


    void UploadMVP(const glm::mat4& mvp) {

        SDL_GPUTransferBufferCreateInfo tInfo = {};

        tInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        tInfo.size = sizeof(glm::mat4);

        SDL_GPUTransferBuffer* tBuf =
            SDL_CreateGPUTransferBuffer(device, &tInfo);

        if (!tBuf)
            return;

        void* mapped =
            SDL_MapGPUTransferBuffer(device, tBuf, false);

        if (!mapped) {
            SDL_ReleaseGPUTransferBuffer(device, tBuf);
            return;
        }

        memcpy(mapped, &mvp, sizeof(glm::mat4));

        SDL_UnmapGPUTransferBuffer(device, tBuf);

        SDL_GPUCommandBuffer* cmd =
            SDL_AcquireGPUCommandBuffer(device);

        if (!cmd) {
            SDL_ReleaseGPUTransferBuffer(device, tBuf);
            return;
        }

        SDL_GPUCopyPass* copyPass =
            SDL_BeginGPUCopyPass(cmd);

        SDL_GPUTransferBufferLocation tLoc = {};
        tLoc.transfer_buffer = tBuf;

        SDL_GPUBufferRegion bReg = {};
        bReg.buffer = cameraBuffer;
        bReg.size = sizeof(glm::mat4);

        SDL_UploadToGPUBuffer(
            copyPass,
            &tLoc,
            &bReg,
            false
        );

        SDL_EndGPUCopyPass(copyPass);

        SDL_SubmitGPUCommandBuffer(cmd);

        SDL_ReleaseGPUTransferBuffer(device, tBuf);
    }


    // =========================================================
    // BEGIN FRAME
    // =========================================================

    SDL_GPURenderPass* BeginFrame(
        SDL_GPUCommandBuffer* cmd,
        SDL_GPUTexture* swapchainTexture
    ) {
        if (!pipeline || !cmd || !swapchainTexture || !depthTexture)
            return nullptr;

        // Color target
        SDL_GPUColorTargetInfo colorTargetInfo = {};

        colorTargetInfo.texture = swapchainTexture;

        colorTargetInfo.clear_color =
            SDL_FColor{ 0.1f, 0.1f, 0.1f, 1.0f };

        colorTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
        colorTargetInfo.store_op = SDL_GPU_STOREOP_STORE;

        // Depth target
        SDL_GPUDepthStencilTargetInfo depthTargetInfo = {};

        depthTargetInfo.texture = depthTexture;

        depthTargetInfo.clear_depth = 1.0f;
        depthTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
        depthTargetInfo.store_op = SDL_GPU_STOREOP_DONT_CARE;

        depthTargetInfo.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        depthTargetInfo.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

        // Begin render pass
        SDL_GPURenderPass* renderPass =
            SDL_BeginGPURenderPass(
                cmd,
                &colorTargetInfo,
                1,
                &depthTargetInfo
            );

        if (!renderPass)
            return nullptr;

        SDL_BindGPUGraphicsPipeline(renderPass, pipeline);

        return renderPass;
    }


    // =========================================================
    // DRAW MESH
    // =========================================================

    void DrawMesh(
        SDL_GPUCommandBuffer* cmd,
        SDL_GPURenderPass* renderPass,
        ModelData* mesh,
        SDL_GPUTexture* texture,
        const TransformComponent& transform
    ) {

        // Texture is OPTIONAL.
        if (!mesh || !renderPass || mesh->indexCount == 0)
            return;

        if (!mesh->vertexBuffer || !mesh->indexBuffer)
            return;


        if (!texture)
            return;


        // Model matrix.
        glm::mat4 model = glm::mat4(1.0f);

        model = glm::translate(model, transform.position);

        model = glm::rotate(
            model,
            glm::radians(transform.rotation.x),
            glm::vec3(1, 0, 0)
        );

        model = glm::rotate(
            model,
            glm::radians(transform.rotation.y),
            glm::vec3(0, 1, 0)
        );

        model = glm::rotate(
            model,
            glm::radians(transform.rotation.z),
            glm::vec3(0, 0, 1)
        );

        //importRotationOffset
        model = glm::rotate(
            model,
            glm::radians(mesh->importRotationOffset.x),
            glm::vec3(1, 0, 0)
        );

        model = glm::rotate(
            model,
            glm::radians(mesh->importRotationOffset.y),
            glm::vec3(0, 1, 0)
        );

        model = glm::rotate(
            model,
            glm::radians(mesh->importRotationOffset.z),
            glm::vec3(0, 0, 1)
        );

        model = glm::scale(model, transform.scale);

        glm::mat4 mvp = currentViewProj * model;


        // Push MVP for this draw call.
        SDL_PushGPUVertexUniformData(
            cmd,
            0,
            &mvp,
            sizeof(glm::mat4)
        );


        // Vertex buffer.
        SDL_GPUBufferBinding vBinding = {};
        vBinding.buffer = mesh->vertexBuffer;

        SDL_BindGPUVertexBuffers(
            renderPass,
            0,
            &vBinding,
            1
        );


        // Index buffer.
        SDL_GPUBufferBinding iBinding = {};
        iBinding.buffer = mesh->indexBuffer;

        SDL_BindGPUIndexBuffer(
            renderPass,
            &iBinding,
            SDL_GPU_INDEXELEMENTSIZE_32BIT
        );


        // Texture and sampler.
        SDL_GPUTextureSamplerBinding texBinding = {};

        texBinding.texture = texture;
        texBinding.sampler = sampler;

        SDL_BindGPUFragmentSamplers(
            renderPass,
            0,
            &texBinding,
            1
        );


        // Draw.
        SDL_DrawGPUIndexedPrimitives(
            renderPass,
            mesh->indexCount,
            1,
            0,
            0,
            0
        );
    }


    // =========================================================
    // END FRAME
    // =========================================================

    void EndFrame(SDL_GPURenderPass* renderPass) {

        if (renderPass)
            SDL_EndGPURenderPass(renderPass);
    }


    // =========================================================
    // CLEANUP
    // =========================================================

    void Cleanup() {

        if (!device)
            return;

        // Wait until submitted uploads/draws have finished before releasing
        // resources that may still be referenced by the GPU.
        SDL_WaitForGPUIdle(device);

        // Release every mesh vertex/index buffer created by this renderer.
        for (SDL_GPUBuffer* buffer : ownedMeshBuffers) {
            if (buffer)
                SDL_ReleaseGPUBuffer(device, buffer);
        }
        ownedMeshBuffers.clear();

        // Release every texture successfully returned by LoadTexture().
        for (SDL_GPUTexture* texture : ownedTextures) {
            if (texture)
                SDL_ReleaseGPUTexture(device, texture);
        }
        ownedTextures.clear();

        if (cameraBuffer) {
            SDL_ReleaseGPUBuffer(device, cameraBuffer);
            cameraBuffer = nullptr;
        }

        if (pipeline) {
            SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
            pipeline = nullptr;
        }

        if (sampler) {
            SDL_ReleaseGPUSampler(device, sampler);
            sampler = nullptr;
        }

        if (depthTexture) {
            SDL_ReleaseGPUTexture(device, depthTexture);
            depthTexture = nullptr;
        }

        // Release the window claim before destroying the device.
        if (claimedWindow) {
            SDL_ReleaseWindowFromGPUDevice(device, claimedWindow);
            claimedWindow = nullptr;
        }

        SDL_DestroyGPUDevice(device);
        device = nullptr;

        swapchainFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
    }


private:

    // =========================================================
    // READ SHADER FILE
    // =========================================================

    std::vector<uint8_t> ReadFile(const std::string& path) {

        std::ifstream file(
            path,
            std::ios::ate | std::ios::binary
        );

        if (!file.is_open())
            return {};

        size_t fileSize = static_cast<size_t>(file.tellg());

        std::vector<uint8_t> buffer(fileSize);

        file.seekg(0);

        file.read(
            reinterpret_cast<char*>(buffer.data()),
            fileSize
        );

        return buffer;
    }


    // =========================================================
    // CREATE GRAPHICS PIPELINE
    // =========================================================

    void CreatePipeline(
        const std::string& vertPath,
        const std::string& fragPath
    ) {

        auto vertCode = ReadFile(vertPath);
        auto fragCode = ReadFile(fragPath);

        if (vertCode.empty() || fragCode.empty()) {
            SDL_Log("Failed to load shaders!");
            return;
        }


        // Vertex shader.
        SDL_GPUShaderCreateInfo vertInfo = {};

        vertInfo.code = vertCode.data();
        vertInfo.code_size = vertCode.size();

        vertInfo.entrypoint = "main";

        vertInfo.format = SDL_GPU_SHADERFORMAT_DXIL;
        vertInfo.stage = SDL_GPU_SHADERSTAGE_VERTEX;

        vertInfo.num_storage_buffers = 0;
        vertInfo.num_uniform_buffers = 1;

        SDL_GPUShader* vShader =
            SDL_CreateGPUShader(device, &vertInfo);

        if (!vShader) {
            SDL_Log(
                "Failed to create vertex shader: %s",
                SDL_GetError()
            );

            return;
        }


        // Fragment shader.
        SDL_GPUShaderCreateInfo fragInfo = {};

        fragInfo.code = fragCode.data();
        fragInfo.code_size = fragCode.size();

        fragInfo.entrypoint = "main";

        fragInfo.format = SDL_GPU_SHADERFORMAT_DXIL;
        fragInfo.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;

        fragInfo.num_samplers = 1;
        fragInfo.num_storage_textures = 0;
        fragInfo.num_storage_buffers = 0;
        fragInfo.num_uniform_buffers = 0;

        SDL_GPUShader* fShader =
            SDL_CreateGPUShader(device, &fragInfo);

        if (!fShader) {

            SDL_Log(
                "Failed to create fragment shader: %s",
                SDL_GetError()
            );

            SDL_ReleaseGPUShader(device, vShader);

            return;
        }


        // Vertex buffer layout.
        SDL_GPUVertexBufferDescription vertexBufferDesc = {};

        vertexBufferDesc.slot = 0;
        vertexBufferDesc.pitch = sizeof(Vertex);

        vertexBufferDesc.input_rate =
            SDL_GPU_VERTEXINPUTRATE_VERTEX;


        // Vertex attributes.
        SDL_GPUVertexAttribute vertexAttributes[2] = {};

        // Position.
        vertexAttributes[0].location = 0;
        vertexAttributes[0].buffer_slot = 0;

        vertexAttributes[0].format =
            SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;

        vertexAttributes[0].offset =
            offsetof(Vertex, position);


        // UV.
        vertexAttributes[1].location = 1;
        vertexAttributes[1].buffer_slot = 0;

        vertexAttributes[1].format =
            SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;

        vertexAttributes[1].offset =
            offsetof(Vertex, uv);


        // Pipeline.
        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo = {};

        pipelineInfo.vertex_shader = vShader;
        pipelineInfo.fragment_shader = fShader;

        pipelineInfo.vertex_input_state.vertex_buffer_descriptions =
            &vertexBufferDesc;

        pipelineInfo.vertex_input_state.num_vertex_buffers = 1;

        pipelineInfo.vertex_input_state.vertex_attributes =
            vertexAttributes;

        pipelineInfo.vertex_input_state.num_vertex_attributes = 2;

        pipelineInfo.primitive_type =
            SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

        pipelineInfo.rasterizer_state.fill_mode =
            SDL_GPU_FILLMODE_FILL;

        pipelineInfo.rasterizer_state.cull_mode =
            SDL_GPU_CULLMODE_BACK;

        pipelineInfo.rasterizer_state.front_face =
            SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;


        // Render target.
        pipelineInfo.target_info.num_color_targets = 1;

        SDL_GPUColorTargetDescription colorTarget = {};

        colorTarget.format = swapchainFormat;

        colorTarget.blend_state.enable_blend = false;

        colorTarget.blend_state.src_color_blendfactor =
            SDL_GPU_BLENDFACTOR_ONE;

        colorTarget.blend_state.dst_color_blendfactor =
            SDL_GPU_BLENDFACTOR_ZERO;

        colorTarget.blend_state.color_blend_op =
            SDL_GPU_BLENDOP_ADD;

        colorTarget.blend_state.src_alpha_blendfactor =
            SDL_GPU_BLENDFACTOR_ONE;

        colorTarget.blend_state.dst_alpha_blendfactor =
            SDL_GPU_BLENDFACTOR_ZERO;

        colorTarget.blend_state.alpha_blend_op =
            SDL_GPU_BLENDOP_ADD;

        colorTarget.blend_state.color_write_mask = 0xF;

        pipelineInfo.target_info.color_target_descriptions =
            &colorTarget;


        // Enable depth testing.
        pipelineInfo.depth_stencil_state.enable_depth_test = true;
        pipelineInfo.depth_stencil_state.enable_depth_write = true;

        pipelineInfo.depth_stencil_state.compare_op =
            SDL_GPU_COMPAREOP_LESS;

        // Configure depth target.
        pipelineInfo.target_info.has_depth_stencil_target = true;

        pipelineInfo.target_info.depth_stencil_format =
            SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

        // Create pipeline.
        pipeline =
            SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);

        if (!pipeline) {

            SDL_Log(
                "Failed to create graphics pipeline: %s",
                SDL_GetError()
            );

        }
        else {

            SDL_Log("Graphics pipeline created successfully!");

        }


        // Release shader objects after pipeline creation.
        SDL_ReleaseGPUShader(device, vShader);
        SDL_ReleaseGPUShader(device, fShader);
    }

    

};
