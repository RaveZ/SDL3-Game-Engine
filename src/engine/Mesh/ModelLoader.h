#pragma once
#include <string>
#include <vector>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "Mesh.h"

class MeshLoader {
public:
    static ModelData LoadModel(const std::string& filepath) {
        ModelData model;
        Assimp::Importer importer;

        const aiScene* scene = importer.ReadFile(filepath,
            aiProcess_Triangulate |
            aiProcess_FlipUVs |
            aiProcess_GenSmoothNormals |
            aiProcess_JoinIdenticalVertices);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
            SDL_Log("ERROR::ASSIMP:: %s", importer.GetErrorString());
            return model;
        }

        // Process the root node recursively
        ProcessNode(scene->mRootNode, scene, model);

        SDL_Log("Loaded model: %s (%d vertices, %d indices)", filepath.c_str(), model.vertices.size(), model.indices.size());
        return model;
    }

private:
    static void ProcessNode(aiNode* node, const aiScene* scene, ModelData& model) {
        // Process all meshes attached to this node
        for (unsigned int i = 0; i < node->mNumMeshes; i++) {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            ProcessMesh(mesh, model);
        }

        // Recursively process all children nodes
        for (unsigned int i = 0; i < node->mNumChildren; i++) {
            ProcessNode(node->mChildren[i], scene, model);
        }
    }

    static void ProcessMesh(aiMesh* mesh, ModelData& model) {
        // Keep track of the current vertex offset so indices point to the right place
        uint32_t vertexOffset = static_cast<uint32_t>(model.vertices.size());

        for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
            Vertex vertex;
            vertex.position = glm::vec3(
                -mesh->mVertices[i].x,
                mesh->mVertices[i].z,
                mesh->mVertices[i].y
            );

            if (mesh->mTextureCoords[0]) {
                vertex.uv = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
            }
            else {
                vertex.uv = glm::vec2(0.0f, 0.0f);
            }
            model.vertices.push_back(vertex);
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++) {
                // Add the vertexOffset so the indices point correctly in the combined array
                model.indices.push_back(face.mIndices[j] + vertexOffset);
            }
        }
    }
};