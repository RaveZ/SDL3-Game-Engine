#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include <string>
#include <fstream>
#include <cstring>
#include "Mesh/Mesh.h" 
#include "Components/TransformComponent.h"
#include <SDL3_image/SDL_image.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

static constexpr Uint32 MAX_OBJECTS = 1000;

class Renderer3D {
public:
    SDL_GPUDevice* device = nullptr;
    SDL_GPUGraphicsPipeline* pipeline = nullptr;
    SDL_GPUBuffer* cameraBuffer = nullptr;
    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUTextureFormat swapchainFormat = SDL_GPU_TEXTUREFORMAT_INVALID;

    glm::mat4 currentViewProj = glm::mat4(1.0f);

    bool Init(SDL_Window* window) {
        SDL_SetHint(SDL_HINT_GPU_DRIVER, "direct3d12");
        device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL, true, NULL);
        if (!device) return false;

        SDL_ClaimWindowForGPUDevice(device, window);
        swapchainFormat = SDL_GetGPUSwapchainTextureFormat(device, window);

        SDL_GPUBufferCreateInfo camBufInfo = {
        .usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ,
        .size = sizeof(glm::mat4) * MAX_OBJECTS
            };

        cameraBuffer = SDL_CreateGPUBuffer(device, &camBufInfo);

        SDL_GPUSamplerCreateInfo samplerInfo = {};
        samplerInfo.min_filter = SDL_GPU_FILTER_LINEAR;
        samplerInfo.mag_filter = SDL_GPU_FILTER_LINEAR;
        samplerInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
        samplerInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
        samplerInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
        samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
        sampler = SDL_CreateGPUSampler(device, &samplerInfo);

        CreatePipeline("shaders/vertex.dxil", "shaders/pixel.dxil");
        return true;
    }

    void LoadMeshToGPU(ModelData& mesh) {
        if (mesh.vertices.empty() || mesh.indices.empty()) {
            SDL_Log("WARNING: Attempted to upload an empty mesh!");
            return;
        }

        uint32_t vSize = static_cast<uint32_t>(mesh.vertices.size() * sizeof(Vertex));
        uint32_t iSize = static_cast<uint32_t>(mesh.indices.size() * sizeof(uint32_t));

        mesh.indexCount = static_cast<uint32_t>(mesh.indices.size());

        SDL_GPUBufferCreateInfo vBufInfo = { .usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = vSize };
        mesh.vertexBuffer = SDL_CreateGPUBuffer(device, &vBufInfo);

        SDL_GPUBufferCreateInfo iBufInfo = { .usage = SDL_GPU_BUFFERUSAGE_INDEX, .size = iSize };
        mesh.indexBuffer = SDL_CreateGPUBuffer(device, &iBufInfo);

        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);

        // Vertices
        SDL_GPUTransferBufferCreateInfo tInfoV = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = vSize };
        SDL_GPUTransferBuffer* tBufV = SDL_CreateGPUTransferBuffer(device, &tInfoV);
        void* mappedV = SDL_MapGPUTransferBuffer(device, tBufV, false);
        memcpy(mappedV, mesh.vertices.data(), vSize);
        SDL_UnmapGPUTransferBuffer(device, tBufV);
        SDL_GPUCopyPass* copyPassV = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTransferBufferLocation vLoc = { tBufV, 0 };
        SDL_GPUBufferRegion vReg = { mesh.vertexBuffer, 0, vSize };
        SDL_UploadToGPUBuffer(copyPassV, &vLoc, &vReg, false);
        SDL_EndGPUCopyPass(copyPassV);

        // Indices
        SDL_GPUTransferBufferCreateInfo tInfoI = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = iSize };
        SDL_GPUTransferBuffer* tBufI = SDL_CreateGPUTransferBuffer(device, &tInfoI);
        void* mappedI = SDL_MapGPUTransferBuffer(device, tBufI, false);
        memcpy(mappedI, mesh.indices.data(), iSize);
        SDL_UnmapGPUTransferBuffer(device, tBufI);
        SDL_GPUCopyPass* copyPassI = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTransferBufferLocation iLoc = { tBufI, 0 };
        SDL_GPUBufferRegion iReg = { mesh.indexBuffer, 0, iSize };
        SDL_UploadToGPUBuffer(copyPassI, &iLoc, &iReg, false);
        SDL_EndGPUCopyPass(copyPassI);

        SDL_SubmitGPUCommandBuffer(cmd);
        
        SDL_ReleaseGPUTransferBuffer(device, tBufV);
        SDL_ReleaseGPUTransferBuffer(device, tBufI);
    }

    SDL_GPUTexture* LoadTexture(const std::string& filepath) {
        SDL_Surface* surface = IMG_Load(filepath.c_str());
        if (!surface) return nullptr;

        SDL_Surface* converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(surface);
        if (!converted) return nullptr;

        SDL_GPUTextureCreateInfo texInfo = {};
        texInfo.type = SDL_GPU_TEXTURETYPE_2D;
        texInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        texInfo.width = converted->w;
        texInfo.height = converted->h;
        texInfo.layer_count_or_depth = 1;
        texInfo.num_levels = 1;
        texInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;

        SDL_GPUTexture* texture = SDL_CreateGPUTexture(device, &texInfo);

        SDL_GPUTransferBufferCreateInfo tInfo = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = (Uint32)(converted->w * converted->h * 4) };
        SDL_GPUTransferBuffer* tBuf = SDL_CreateGPUTransferBuffer(device, &tInfo);
        void* mapped = SDL_MapGPUTransferBuffer(device, tBuf, false);
        memcpy(mapped, converted->pixels, tInfo.size);
        SDL_UnmapGPUTransferBuffer(device, tBuf);
        SDL_DestroySurface(converted);

        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
        SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTextureTransferInfo tLoc = { tBuf, 0 };
        SDL_GPUTextureRegion tReg = { texture, 0, 0, 0, (Uint32)texInfo.width, (Uint32)texInfo.height, 1 };
        SDL_UploadToGPUTexture(copyPass, &tLoc, &tReg, false);
        SDL_EndGPUCopyPass(copyPass);
        SDL_SubmitGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(device, tBuf);

        return texture;
    }

    void UpdateCamera(const glm::mat4& view, const glm::mat4& proj) {
        currentViewProj = proj * view;
    }

    void UploadMVP(const glm::mat4& mvp) {
        SDL_GPUTransferBufferCreateInfo tInfo = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = sizeof(glm::mat4) };
        SDL_GPUTransferBuffer* tBuf = SDL_CreateGPUTransferBuffer(device, &tInfo);

        void* mapped = SDL_MapGPUTransferBuffer(device, tBuf, false);
        memcpy(mapped, &mvp, sizeof(glm::mat4));
        SDL_UnmapGPUTransferBuffer(device, tBuf);

        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
        SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(cmd);

        SDL_GPUTransferBufferLocation tLoc = { tBuf, 0 };
        SDL_GPUBufferRegion bReg = { cameraBuffer, 0, sizeof(glm::mat4) };
        SDL_UploadToGPUBuffer(copyPass, &tLoc, &bReg, false);

        SDL_EndGPUCopyPass(copyPass);
        SDL_SubmitGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(device, tBuf);
    }

    SDL_GPURenderPass* BeginFrame(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* swapchainTexture) {
        SDL_GPUColorTargetInfo colorTargetInfo = {};
        colorTargetInfo.texture = swapchainTexture;
        colorTargetInfo.clear_color = SDL_FColor{ 0.1f, 0.1f, 0.1f, 1.0f };
        colorTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
        colorTargetInfo.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(cmd, &colorTargetInfo, 1, nullptr);
        SDL_BindGPUGraphicsPipeline(renderPass, pipeline);

        // Camera buffer is bound in DrawMesh now, because it changes per object
        return renderPass;
    }

    void DrawMesh(
        SDL_GPUCommandBuffer* cmd,
        SDL_GPURenderPass* renderPass,
        ModelData* mesh,
        SDL_GPUTexture* texture,
        const TransformComponent& transform)
    {
        if (!mesh || !texture || mesh->indexCount == 0)
            return;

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

        model = glm::scale(model, transform.scale);

        glm::mat4 mvp = currentViewProj * model;

        // Push MVP for THIS draw call.
        SDL_PushGPUVertexUniformData(
            cmd,
            0,
            &mvp,
            sizeof(glm::mat4)
        );

        SDL_GPUBufferBinding vBinding = { mesh->vertexBuffer, 0 };
        SDL_BindGPUVertexBuffers(renderPass, 0, &vBinding, 1);

        SDL_GPUBufferBinding iBinding = { mesh->indexBuffer, 0 };
        SDL_BindGPUIndexBuffer(
            renderPass,
            &iBinding,
            SDL_GPU_INDEXELEMENTSIZE_32BIT
        );

        SDL_GPUTextureSamplerBinding texBinding = { texture, sampler };
        SDL_BindGPUFragmentSamplers(renderPass, 0, &texBinding, 1);

        SDL_DrawGPUIndexedPrimitives(
            renderPass,
            mesh->indexCount,
            1,
            0,
            0,
            0
        );
    }

    void EndFrame(SDL_GPURenderPass* renderPass) {
        SDL_EndGPURenderPass(renderPass);
    }

    void Cleanup() {
        if (cameraBuffer) SDL_ReleaseGPUBuffer(device, cameraBuffer);
        if (pipeline) SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
        if (sampler) SDL_ReleaseGPUSampler(device, sampler);
        if (device) SDL_DestroyGPUDevice(device);
    }

private:
    std::vector<uint8_t> ReadFile(const std::string& path) {
        std::ifstream file(path, std::ios::ate | std::ios::binary);
        if (!file.is_open()) return {};
        size_t fileSize = (size_t)file.tellg();
        std::vector<uint8_t> buffer(fileSize);
        file.seekg(0);
        file.read((char*)buffer.data(), fileSize);
        return buffer;
    }

    void CreatePipeline(const std::string& vertPath, const std::string& fragPath) {
        auto vertCode = ReadFile(vertPath);
        auto fragCode = ReadFile(fragPath);

        if (vertCode.empty() || fragCode.empty()) {
            SDL_Log("Failed to load shaders!");
            return;
        }

        SDL_GPUShaderCreateInfo vertInfo = {};
        vertInfo.code = vertCode.data();
        vertInfo.code_size = vertCode.size();
        vertInfo.entrypoint = "main";
        vertInfo.format = SDL_GPU_SHADERFORMAT_DXIL;
        vertInfo.stage = SDL_GPU_SHADERSTAGE_VERTEX;
        vertInfo.num_storage_buffers = 0;
        vertInfo.num_uniform_buffers = 1;
        SDL_GPUShader* vShader = SDL_CreateGPUShader(device, &vertInfo);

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

        SDL_GPUShader* fShader = SDL_CreateGPUShader(device, &fragInfo);

        if (!fShader)
        {
            SDL_Log("Failed to create fragment shader: %s", SDL_GetError());
            SDL_ReleaseGPUShader(device, vShader);
            return;
        }

        SDL_GPUVertexBufferDescription vertexBufferDesc = {};
        vertexBufferDesc.slot = 0;
        vertexBufferDesc.pitch = sizeof(Vertex);
        vertexBufferDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

        SDL_GPUVertexAttribute vertexAttributes[2] = {};

        vertexAttributes[0].location = 0;
        vertexAttributes[0].buffer_slot = 0;
        vertexAttributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        vertexAttributes[0].offset = offsetof(Vertex, position);

        vertexAttributes[1].location = 1;
        vertexAttributes[1].buffer_slot = 0;
        vertexAttributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        vertexAttributes[1].offset = offsetof(Vertex, uv);


        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo = {};
        pipelineInfo.vertex_shader = vShader;
        pipelineInfo.fragment_shader = fShader;
        pipelineInfo.vertex_input_state.vertex_buffer_descriptions = &vertexBufferDesc;
        pipelineInfo.vertex_input_state.num_vertex_buffers = 1;
        pipelineInfo.vertex_input_state.vertex_attributes = vertexAttributes;
        pipelineInfo.vertex_input_state.num_vertex_attributes = 2;
        pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pipelineInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        pipelineInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_BACK;
        pipelineInfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;

        pipelineInfo.target_info.num_color_targets = 1;
        SDL_GPUColorTargetDescription colorTarget = {};
        colorTarget.format = swapchainFormat;

        // CRITICAL FIX: Explicit blend state prevents 0x80070057
        colorTarget.blend_state.enable_blend = false;
        colorTarget.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        colorTarget.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        colorTarget.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTarget.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        colorTarget.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        colorTarget.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTarget.blend_state.color_write_mask = 0xF;

        pipelineInfo.target_info.color_target_descriptions = &colorTarget;

        pipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);

        if (!pipeline) SDL_Log("ERROR: Failed to create graphics pipeline: %s", SDL_GetError());
        else SDL_Log("SUCCESS: Graphics pipeline created!");

        SDL_ReleaseGPUShader(device, vShader);
        SDL_ReleaseGPUShader(device, fShader);
    }
};