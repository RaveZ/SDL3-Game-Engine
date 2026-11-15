#pragma once
#include <vector>
#include <cmath>
#include <glm/glm.hpp>

struct Vertex {
    glm::vec3 position;
    glm::vec2 uv;
};

struct SphereMesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    void Create(float radius, int segments, int rings) {
        vertices.clear();
        indices.clear();

        for (int y = 0; y <= rings; ++y) {
            for (int x = 0; x <= segments; ++x) {
                float xSegment = (float)x / (float)segments;
                float ySegment = (float)y / (float)rings;

                float xPos = std::cos(xSegment * 2.0f * 3.14159265f) * std::sin(ySegment * 3.14159265f);
                float yPos = std::cos(ySegment * 3.14159265f);
                float zPos = std::sin(xSegment * 2.0f * 3.14159265f) * std::sin(ySegment * 3.14159265f);

                Vertex v;
                v.position = glm::vec3(xPos, yPos, zPos) * radius;
                v.uv = glm::vec2(xSegment, ySegment);
                vertices.push_back(v);
            }
        }

        for (int y = 0; y < rings; ++y) {
            for (int x = 0; x < segments; ++x) {
                uint32_t topLeft = y * (segments + 1) + x;
                uint32_t topRight = topLeft + 1;
                uint32_t bottomLeft = (y + 1) * (segments + 1) + x;
                uint32_t bottomRight = bottomLeft + 1;

                indices.push_back(topLeft);
                indices.push_back(bottomLeft);
                indices.push_back(topRight);

                indices.push_back(topRight);
                indices.push_back(bottomLeft);
                indices.push_back(bottomRight);
            }
        }
    }
};