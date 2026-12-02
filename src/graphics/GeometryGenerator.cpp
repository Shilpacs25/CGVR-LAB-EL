#include "graphics/GeometryGenerator.hpp"
#include <cmath>
#include <numbers>

namespace TileWeaver {
namespace Graphics {

std::unique_ptr<Mesh> GeometryGenerator::createPlane(float width, float depth, int subdivisions, const glm::vec2& worldOffset) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    float halfWidth = width * 0.5f;
    float halfDepth = depth * 0.5f;
    float dx = width / static_cast<float>(subdivisions);
    float dz = depth / static_cast<float>(subdivisions);

    // Height function (layered sine waves)
    auto heightFunc = [](float x, float z) -> float {
        float h = 0.3f * std::sin(0.2f * x) * std::cos(0.2f * z);
        h += 0.1f * std::sin(0.5f * x) * std::sin(0.5f * z);
        return h;
    };

    for (int i = 0; i <= subdivisions; ++i) {
        float z = -halfDepth + i * dz; // local Z
        for (int j = 0; j <= subdivisions; ++j) {
            float x = -halfWidth + j * dx; // local X

            // World coordinates for height evaluation
            float worldX = worldOffset.x + x;
            float worldZ = worldOffset.y + z;
            float y = heightFunc(worldX, worldZ);

            // Analytic normal from gradient
            const float eps = 0.001f;
            float dhdx = (heightFunc(worldX + eps, worldZ) - heightFunc(worldX - eps, worldZ)) / (2.0f * eps);
            float dhdz = (heightFunc(worldX, worldZ + eps) - heightFunc(worldX, worldZ - eps)) / (2.0f * eps);
            glm::vec3 normal = glm::normalize(glm::vec3(-dhdx, 1.0f, -dhdz));

            // Colour based on height (optional visual cue)
            float t = glm::clamp((y + 0.4f) / 0.8f, 0.0f, 1.0f);
            glm::vec3 lowCol  = glm::vec3(0.30f, 0.40f, 0.45f);
            glm::vec3 highCol = glm::vec3(0.65f, 0.80f, 0.90f);
            glm::vec3 col = glm::mix(lowCol, highCol, t);

            Vertex v;
            v.position = glm::vec3(x, y, z); // keep local position
            v.normal   = normal;
            v.texCoords = glm::vec2(static_cast<float>(j) / subdivisions,
                                   static_cast<float>(i) / subdivisions);
            v.color    = col;
            vertices.push_back(v);
        }
    }

    int stride = subdivisions + 1;
    for (int i = 0; i < subdivisions; ++i) {
        for (int j = 0; j < subdivisions; ++j) {
            uint32_t topLeft = i * stride + j;
            uint32_t topRight = topLeft + 1;
            uint32_t bottomLeft = (i + 1) * stride + j;
            uint32_t bottomRight = bottomLeft + 1;

            indices.push_back(topLeft);
            indices.push_back(bottomLeft);
            indices.push_back(topRight);

            indices.push_back(topRight);
            indices.push_back(bottomLeft);
            indices.push_back(bottomRight);
        }
    }

    return std::make_unique<Mesh>(vertices, indices);
}
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    float halfWidth = width * 0.5f;
    float halfDepth = depth * 0.5f;
    float dx = width / static_cast<float>(subdivisions);
    float dz = depth / static_cast<float>(subdivisions);

    for (int i = 0; i <= subdivisions; ++i) {
        float z = -halfDepth + i * dz;
        for (int j = 0; j <= subdivisions; ++j) {
            float x = -halfWidth + j * dx;

            Vertex v;
            v.position = glm::vec3(x, 0.0f, z);
            v.normal = glm::vec3(0.0f, 1.0f, 0.0f);
            v.texCoords = glm::vec2(static_cast<float>(j) / subdivisions, static_cast<float>(i) / subdivisions);

            // Procedural elevation using layered sine waves
            auto heightFunc = [](float x, float z) {
                float h = 0.3f * std::sin(0.2f * x) * std::cos(0.2f * z);
                h += 0.1f * std::sin(0.5f * x) * std::sin(0.5f * z);
                return h;
            };
            // Compute height
            float y = heightFunc(x, z);
            v.position = glm::vec3(x, y, z);
            // Approximate normal via gradient
            const float eps = 0.001f;
            float dhdx = (heightFunc(x + eps, z) - heightFunc(x - eps, z)) / (2.0f * eps);
            float dhdz = (heightFunc(x, z + eps) - heightFunc(x, z - eps)) / (2.0f * eps);
            v.normal = glm::normalize(glm::vec3(-dhdx, 1.0f, -dhdz));
            // Color based on height (low valleys darker, peaks brighter)
            float colorFactor = (y + 0.4f) / 0.8f; // normalize roughly to [0,1]
            glm::vec3 baseLow = glm::vec3(0.30f, 0.40f, 0.45f);
            glm::vec3 baseHigh = glm::vec3(0.65f, 0.80f, 0.90f);
            v.color = glm::mix(baseLow, baseHigh, glm::clamp(colorFactor, 0.0f, 1.0f));

            vertices.push_back(v);
        }
    }

    int stride = subdivisions + 1;
    for (int i = 0; i < subdivisions; ++i) {
        for (int j = 0; j < subdivisions; ++j) {
            uint32_t topLeft = i * stride + j;
            uint32_t topRight = topLeft + 1;
            uint32_t bottomLeft = (i + 1) * stride + j;
            uint32_t bottomRight = bottomLeft + 1;

            indices.push_back(topLeft);
            indices.push_back(bottomLeft);
            indices.push_back(topRight);

            indices.push_back(topRight);
            indices.push_back(bottomLeft);
            indices.push_back(bottomRight);
        }
    }

    return std::make_unique<Mesh>(vertices, indices);
}

std::unique_ptr<Mesh> GeometryGenerator::createCube(float size) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    float h = size * 0.5f;

    struct FaceData {
        glm::vec3 normal;
        glm::vec3 c1, c2, c3, c4;
        glm::vec3 color;
    };

    FaceData faces[] = {
        // Front (+Z)
        { glm::vec3(0, 0, 1), {-h, -h,  h}, { h, -h,  h}, { h,  h,  h}, {-h,  h,  h}, {0.9f, 0.35f, 0.35f} },
        // Back (-Z)
        { glm::vec3(0, 0, -1), { h, -h, -h}, {-h, -h, -h}, {-h,  h, -h}, { h,  h, -h}, {0.35f, 0.65f, 0.9f} },
        // Top (+Y)
        { glm::vec3(0, 1, 0), {-h,  h,  h}, { h,  h,  h}, { h,  h, -h}, {-h,  h, -h}, {0.4f, 0.85f, 0.45f} },
        // Bottom (-Y)
        { glm::vec3(0, -1, 0), {-h, -h, -h}, { h, -h, -h}, { h, -h,  h}, {-h, -h,  h}, {0.8f, 0.7f, 0.3f} },
        // Right (+X)
        { glm::vec3(1, 0, 0), { h, -h,  h}, { h, -h, -h}, { h,  h, -h}, { h,  h,  h}, {0.85f, 0.45f, 0.85f} },
        // Left (-X)
        { glm::vec3(-1, 0, 0), {-h, -h, -h}, {-h, -h,  h}, {-h,  h,  h}, {-h,  h, -h}, {0.35f, 0.85f, 0.85f} }
    };

    uint32_t baseIndex = 0;
    for (const auto& f : faces) {
        Vertex v1{f.c1, f.normal, glm::vec2(0.0f, 0.0f), f.color};
        Vertex v2{f.c2, f.normal, glm::vec2(1.0f, 0.0f), f.color};
        Vertex v3{f.c3, f.normal, glm::vec2(1.0f, 1.0f), f.color};
        Vertex v4{f.c4, f.normal, glm::vec2(0.0f, 1.0f), f.color};

        vertices.push_back(v1);
        vertices.push_back(v2);
        vertices.push_back(v3);
        vertices.push_back(v4);

        indices.push_back(baseIndex);
        indices.push_back(baseIndex + 1);
        indices.push_back(baseIndex + 2);

        indices.push_back(baseIndex);
        indices.push_back(baseIndex + 2);
        indices.push_back(baseIndex + 3);

        baseIndex += 4;
    }

    return std::make_unique<Mesh>(vertices, indices);
}

std::unique_ptr<Mesh> GeometryGenerator::createSphere(float radius, unsigned int rings, unsigned int sectors) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    constexpr float PI = 3.14159265358979323846f;
    float const R = 1.0f / static_cast<float>(rings);
    float const S = 1.0f / static_cast<float>(sectors);

    for (unsigned int r = 0; r <= rings; ++r) {
        float const theta = r * PI * R;
        float const sinTheta = std::sin(theta);
        float const cosTheta = std::cos(theta);

        for (unsigned int s = 0; s <= sectors; ++s) {
            float const phi = s * 2.0f * PI * S;
            float const sinPhi = std::sin(phi);
            float const cosPhi = std::cos(phi);

            float const x = cosPhi * sinTheta;
            float const y = cosTheta;
            float const z = sinPhi * sinTheta;

            Vertex v;
            v.position = glm::vec3(x, y, z) * radius;
            v.normal = glm::vec3(x, y, z);
            v.texCoords = glm::vec2(s * S, r * R);
            // Default white color, overridden by object tint/material
            v.color = glm::vec3(0.9f, 0.9f, 0.95f);

            vertices.push_back(v);
        }
    }

    for (unsigned int r = 0; r < rings; ++r) {
        for (unsigned int s = 0; s < sectors; ++s) {
            uint32_t curRow = r * (sectors + 1);
            uint32_t nextRow = (r + 1) * (sectors + 1);

            indices.push_back(curRow + s);
            indices.push_back(nextRow + s);
            indices.push_back(nextRow + (s + 1));

            indices.push_back(curRow + s);
            indices.push_back(nextRow + (s + 1));
            indices.push_back(curRow + (s + 1));
        }
    }

    return std::make_unique<Mesh>(vertices, indices);
}

} // namespace Graphics
} // namespace TileWeaver

