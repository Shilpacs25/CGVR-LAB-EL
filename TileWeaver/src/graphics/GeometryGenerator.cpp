#include <algorithm>
#include "graphics/GeometryGenerator.hpp"
#include <cmath>
#include <numbers>

namespace TileWeaver {
namespace Graphics {

std::unique_ptr<Mesh> GeometryGenerator::createPlane(float width, float depth, int subdivisions) {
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

            // Subtle grid / checker color pattern for depth perception
            bool checker = ((i + j) % 2 == 0);
            v.color = checker ? glm::vec3(0.42f, 0.45f, 0.50f) : glm::vec3(0.32f, 0.35f, 0.40f);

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

float GeometryGenerator::sampleTerrainHeight(float worldX, float worldZ) {
    // Keep a flat central plaza (r < 4.5m) so hero primitives rest cleanly on y = 0
    float r = std::sqrt(worldX * worldX + worldZ * worldZ);
    float mask = std::clamp((r - 3.5f) / 4.5f, 0.0f, 1.0f);
    mask = mask * mask * (3.0f - 2.0f * mask); // smoothstep

    // Multi-frequency ridges & rolling terrain
    float h = 1.35f * std::sin(worldX * 0.28f) * std::cos(worldZ * 0.28f)
            + 0.65f * std::sin((worldX + worldZ) * 0.52f)
            + 0.30f * std::cos(worldX * 0.95f - worldZ * 0.75f);
    return h * mask;
}

std::unique_ptr<Mesh> GeometryGenerator::createAdaptiveTile(
    float worldCenterX,
    float worldCenterZ,
    float width,
    float depth,
    int subdivisions,
    int northSubdivs,
    int southSubdivs,
    int eastSubdivs,
    int westSubdivs) {

    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    float halfWidth = width * 0.5f;
    float halfDepth = depth * 0.5f;
    float dx = width / static_cast<float>(subdivisions);
    float dz = depth / static_cast<float>(subdivisions);

    auto evalTerrainPoint = [&](float localX, float localZ) -> glm::vec3 {
        float wx = worldCenterX + localX;
        float wz = worldCenterZ + localZ;
        return glm::vec3(localX, sampleTerrainHeight(wx, wz), localZ);
    };

    // Helper to snap a boundary vertex along an edge when the adjacent neighbor has coarser subdivisions
    auto stitchEdgePosition = [&](int stepIdx, int totalSteps, int neighborSteps,
                                  float startX, float startZ, float endX, float endZ) -> glm::vec3 {
        float t = static_cast<float>(stepIdx) / static_cast<float>(totalSteps);
        if (neighborSteps > 0 && neighborSteps < totalSteps) {
            float scaled = t * static_cast<float>(neighborSteps);
            int seg0 = static_cast<int>(std::floor(scaled));
            if (seg0 >= neighborSteps) seg0 = neighborSteps - 1;
            int seg1 = seg0 + 1;
            float frac = scaled - static_cast<float>(seg0);

            float t0 = static_cast<float>(seg0) / static_cast<float>(neighborSteps);
            float t1 = static_cast<float>(seg1) / static_cast<float>(neighborSteps);
            glm::vec3 p0 = evalTerrainPoint(startX + (endX - startX) * t0, startZ + (endZ - startZ) * t0);
            glm::vec3 p1 = evalTerrainPoint(startX + (endX - startX) * t1, startZ + (endZ - startZ) * t1);
            return glm::mix(p0, p1, frac);
        }
        return evalTerrainPoint(startX + (endX - startX) * t, startZ + (endZ - startZ) * t);
    };

    const float eps = 0.08f;
    for (int i = 0; i <= subdivisions; ++i) {
        float z = -halfDepth + i * dz;
        for (int j = 0; j <= subdivisions; ++j) {
            float x = -halfWidth + j * dx;

            glm::vec3 pos = evalTerrainPoint(x, z);

            // Watertight T-junction stitching along all 4 tile borders
            if (i == 0 && northSubdivs < subdivisions) {
                pos = stitchEdgePosition(j, subdivisions, northSubdivs, -halfWidth, -halfDepth, halfWidth, -halfDepth);
            } else if (i == subdivisions && southSubdivs < subdivisions) {
                pos = stitchEdgePosition(j, subdivisions, southSubdivs, -halfWidth, halfDepth, halfWidth, halfDepth);
            } else if (j == 0 && westSubdivs < subdivisions) {
                pos = stitchEdgePosition(i, subdivisions, westSubdivs, -halfWidth, -halfDepth, -halfWidth, halfDepth);
            } else if (j == subdivisions && eastSubdivs < subdivisions) {
                pos = stitchEdgePosition(i, subdivisions, eastSubdivs, halfWidth, -halfDepth, halfWidth, halfDepth);
            }

            // Analytical central-difference normal in world XZ
            float wx = worldCenterX + pos.x;
            float wz = worldCenterZ + pos.z;
            float hL = sampleTerrainHeight(wx - eps, wz);
            float hR = sampleTerrainHeight(wx + eps, wz);
            float hD = sampleTerrainHeight(wx, wz - eps);
            float hU = sampleTerrainHeight(wx, wz + eps);
            glm::vec3 normal = glm::normalize(glm::vec3(hL - hR, 2.0f * eps, hD - hU));

            Vertex v;
            v.position = pos;
            v.normal = normal;
            v.texCoords = glm::vec2(static_cast<float>(j) / subdivisions, static_cast<float>(i) / subdivisions);

            // Elevation-tinted terrain palette
            float heightFactor = std::clamp((pos.y + 1.5f) / 3.2f, 0.0f, 1.0f);
            v.color = glm::mix(glm::vec3(0.28f, 0.36f, 0.44f), glm::vec3(0.62f, 0.68f, 0.64f), heightFactor);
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
} // namespace Graphics
} // namespace TileWeaver



