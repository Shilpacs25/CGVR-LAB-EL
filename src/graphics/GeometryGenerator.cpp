#include "graphics/GeometryGenerator.hpp"
#include <cmath>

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

std::unique_ptr<Mesh> GeometryGenerator::createFlatPlane(float width, float depth, int subdivisions, const glm::vec3& color) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    float halfW = width * 0.5f;
    float halfD = depth * 0.5f;
    float dx = width / static_cast<float>(subdivisions);
    float dz = depth / static_cast<float>(subdivisions);

    for (int i = 0; i <= subdivisions; ++i) {
        float z = -halfD + i * dz;
        for (int j = 0; j <= subdivisions; ++j) {
            float x = -halfW + j * dx;
            Vertex v;
            v.position = glm::vec3(x, 0.0f, z);
            v.normal = glm::vec3(0.0f, 1.0f, 0.0f);
            v.texCoords = glm::vec2(static_cast<float>(j) / subdivisions, static_cast<float>(i) / subdivisions);
            v.color = color;
            vertices.push_back(v);
        }
    }

    int stride = subdivisions + 1;
    for (int i = 0; i < subdivisions; ++i) {
        for (int j = 0; j < subdivisions; ++j) {
            uint32_t tl = i * stride + j;
            uint32_t tr = tl + 1;
            uint32_t bl = (i + 1) * stride + j;
            uint32_t br = bl + 1;
            indices.push_back(tl); indices.push_back(bl); indices.push_back(tr);
            indices.push_back(tr); indices.push_back(bl); indices.push_back(br);
        }
    }

    return std::make_unique<Mesh>(vertices, indices);
}

std::unique_ptr<Mesh> GeometryGenerator::createTerrain(float width, float depth, int subdivisions) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    float halfW = width * 0.5f;
    float halfD = depth * 0.5f;
    float dx = width / static_cast<float>(subdivisions);
    float dz = depth / static_cast<float>(subdivisions);

    auto terrainHeight = [](float x, float z) -> float {
        // 1. Flat village plaza & meadow around (0, 0) to (18, 12)
        float distPlaza = glm::length(glm::vec2(x - 2.0f, z - 1.0f));
        float plazaFlat = glm::smoothstep(9.0f, 18.0f, distPlaza);

        // 2. Lake basin on the left side centered around (-17, 2)
        float lakeDx = (x + 17.0f) / 11.0f;
        float lakeDz = (z - 2.0f) / 14.0f;
        float lakeDist = std::sqrt(lakeDx * lakeDx + lakeDz * lakeDz);
        float lakeDepression = -1.6f * (1.0f - glm::smoothstep(0.65f, 1.20f, lakeDist));

        // 3. Distant hills at the back (z < -22) and far sides
        float backHillFactor = glm::smoothstep(-20.0f, -46.0f, z);
        float hillWave = 4.2f * std::sin(0.09f * x + 0.4f) * std::cos(0.08f * z)
                       + 2.4f * std::sin(0.18f * x - 0.12f * z)
                       + 6.5f * backHillFactor;

        // Subtle rolling meadow undulation outside plaza and lake
        float meadowWave = (0.28f * std::sin(0.15f * x) * std::cos(0.15f * z)
                          + 0.12f * std::sin(0.32f * x + 0.25f * z)) * plazaFlat;

        float h = lakeDepression + backHillFactor * hillWave + meadowWave * (1.0f - backHillFactor);
        return h;
    };

    for (int i = 0; i <= subdivisions; ++i) {
        float z = -halfD + i * dz;
        for (int j = 0; j <= subdivisions; ++j) {
            float x = -halfW + j * dx;
            float y = terrainHeight(x, z);

            const float eps = 0.25f;
            float dhdx = (terrainHeight(x + eps, z) - terrainHeight(x - eps, z)) / (2.0f * eps);
            float dhdz = (terrainHeight(x, z + eps) - terrainHeight(x, z - eps)) / (2.0f * eps);
            glm::vec3 normal = glm::normalize(glm::vec3(-dhdx, 1.0f, -dhdz));

            // Natural color palette: sandy shore, lush meadow grass, darker forest floor, rocky hilltops
            glm::vec3 sandCol(0.76f, 0.70f, 0.52f);
            glm::vec3 meadowCol(0.28f, 0.56f, 0.24f);
            glm::vec3 forestCol(0.18f, 0.40f, 0.16f);
            glm::vec3 hillCol(0.34f, 0.44f, 0.32f);
            glm::vec3 rockCol(0.46f, 0.48f, 0.46f);

            glm::vec3 col = meadowCol;
            if (y < -0.05f) {
                col = glm::mix(glm::vec3(0.42f, 0.44f, 0.36f), sandCol, glm::clamp((y + 1.2f) / 1.15f, 0.0f, 1.0f));
            } else if (y < 0.15f) {
                col = glm::mix(sandCol, meadowCol, glm::clamp(y / 0.15f, 0.0f, 1.0f));
            } else if (y < 2.2f) {
                float forestMix = glm::smoothstep(-8.0f, -24.0f, z);
                col = glm::mix(meadowCol, forestCol, forestMix * 0.75f);
            } else if (y < 6.0f) {
                col = glm::mix(forestCol, hillCol, glm::clamp((y - 2.2f) / 3.8f, 0.0f, 1.0f));
            } else {
                col = glm::mix(hillCol, rockCol, glm::clamp((y - 6.0f) / 5.0f, 0.0f, 1.0f));
            }

            Vertex v;
            v.position = glm::vec3(x, y, z);
            v.normal = normal;
            v.texCoords = glm::vec2(static_cast<float>(j) / subdivisions, static_cast<float>(i) / subdivisions);
            v.color = col;
            vertices.push_back(v);
        }
    }

    int stride = subdivisions + 1;
    for (int i = 0; i < subdivisions; ++i) {
        for (int j = 0; j < subdivisions; ++j) {
            uint32_t tl = i * stride + j;
            uint32_t tr = tl + 1;
            uint32_t bl = (i + 1) * stride + j;
            uint32_t br = bl + 1;
            indices.push_back(tl); indices.push_back(bl); indices.push_back(tr);
            indices.push_back(tr); indices.push_back(bl); indices.push_back(br);
        }
    }

    return std::make_unique<Mesh>(vertices, indices);
}

std::unique_ptr<Mesh> GeometryGenerator::createSkyDome(float radius, unsigned int rings, unsigned int sectors) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    constexpr float PI = 3.14159265358979323846f;
    glm::vec3 horizonColor(0.76f, 0.88f, 0.98f);
    glm::vec3 midSkyColor(0.42f, 0.68f, 0.94f);
    glm::vec3 zenithColor(0.18f, 0.42f, 0.78f);

    for (unsigned int r = 0; r <= rings; ++r) {
        float vFrac = static_cast<float>(r) / static_cast<float>(rings);
        float theta = vFrac * PI; // 0 (top) to PI (bottom)
        float sinT = std::sin(theta);
        float cosT = std::cos(theta);

        float heightT = glm::clamp(cosT, 0.0f, 1.0f);
        glm::vec3 col = (heightT < 0.35f)
            ? glm::mix(horizonColor, midSkyColor, heightT / 0.35f)
            : glm::mix(midSkyColor, zenithColor, (heightT - 0.35f) / 0.65f);

        for (unsigned int s = 0; s <= sectors; ++s) {
            float uFrac = static_cast<float>(s) / static_cast<float>(sectors);
            float phi = uFrac * 2.0f * PI;
            float x = std::cos(phi) * sinT;
            float y = cosT;
            float z = std::sin(phi) * sinT;

            Vertex v;
            v.position = glm::vec3(x, y, z) * radius;
            v.normal = glm::vec3(-x, -y, -z); // inward-facing
            v.texCoords = glm::vec2(uFrac, vFrac);
            v.color = col;
            vertices.push_back(v);
        }
    }

    for (unsigned int r = 0; r < rings; ++r) {
        for (unsigned int s = 0; s < sectors; ++s) {
            uint32_t cur = r * (sectors + 1) + s;
            uint32_t next = (r + 1) * (sectors + 1) + s;
            // Reverse winding so inside of dome is front-facing
            indices.push_back(cur);
            indices.push_back(next + 1);
            indices.push_back(next);

            indices.push_back(cur);
            indices.push_back(cur + 1);
            indices.push_back(next + 1);
        }
    }

    return std::make_unique<Mesh>(vertices, indices);
}

std::unique_ptr<Mesh> GeometryGenerator::createCylinder(float bottomRadius, float topRadius, float height, unsigned int radialSegments, unsigned int heightSegments, const glm::vec3& color) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    constexpr float PI = 3.14159265358979323846f;
    float halfH = height * 0.5f;

    // Side surface
    for (unsigned int y = 0; y <= heightSegments; ++y) {
        float vFrac = static_cast<float>(y) / static_cast<float>(heightSegments);
        float curY = -halfH + vFrac * height;
        float curR = glm::mix(bottomRadius, topRadius, vFrac);

        for (unsigned int x = 0; x <= radialSegments; ++x) {
            float uFrac = static_cast<float>(x) / static_cast<float>(radialSegments);
            float phi = uFrac * 2.0f * PI;
            float cosP = std::cos(phi);
            float sinP = std::sin(phi);

            glm::vec3 n = glm::normalize(glm::vec3(cosP, (bottomRadius - topRadius) / (height > 0.001f ? height : 1.0f), sinP));
            Vertex v;
            v.position = glm::vec3(curR * cosP, curY, curR * sinP);
            v.normal = n;
            v.texCoords = glm::vec2(uFrac, vFrac);
            v.color = color;
            vertices.push_back(v);
        }
    }

    uint32_t stride = radialSegments + 1;
    for (unsigned int y = 0; y < heightSegments; ++y) {
        for (unsigned int x = 0; x < radialSegments; ++x) {
            uint32_t i0 = y * stride + x;
            uint32_t i1 = i0 + 1;
            uint32_t i2 = (y + 1) * stride + x;
            uint32_t i3 = i2 + 1;
            indices.push_back(i0); indices.push_back(i2); indices.push_back(i1);
            indices.push_back(i1); indices.push_back(i2); indices.push_back(i3);
        }
    }

    // Top cap
    if (topRadius > 0.0001f) {
        uint32_t topCenterIdx = static_cast<uint32_t>(vertices.size());
        vertices.push_back({glm::vec3(0.0f, halfH, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.5f), color});
        for (unsigned int x = 0; x <= radialSegments; ++x) {
            float phi = (static_cast<float>(x) / radialSegments) * 2.0f * PI;
            vertices.push_back({glm::vec3(topRadius * std::cos(phi), halfH, topRadius * std::sin(phi)), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.5f), color});
        }
        for (unsigned int x = 0; x < radialSegments; ++x) {
            indices.push_back(topCenterIdx);
            indices.push_back(topCenterIdx + 1 + x + 1);
            indices.push_back(topCenterIdx + 1 + x);
        }
    }

    // Bottom cap
    if (bottomRadius > 0.0001f) {
        uint32_t botCenterIdx = static_cast<uint32_t>(vertices.size());
        vertices.push_back({glm::vec3(0.0f, -halfH, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f), glm::vec2(0.5f), color});
        for (unsigned int x = 0; x <= radialSegments; ++x) {
            float phi = (static_cast<float>(x) / radialSegments) * 2.0f * PI;
            vertices.push_back({glm::vec3(bottomRadius * std::cos(phi), -halfH, bottomRadius * std::sin(phi)), glm::vec3(0.0f, -1.0f, 0.0f), glm::vec2(0.5f), color});
        }
        for (unsigned int x = 0; x < radialSegments; ++x) {
            indices.push_back(botCenterIdx);
            indices.push_back(botCenterIdx + 1 + x);
            indices.push_back(botCenterIdx + 1 + x + 1);
        }
    }

    return std::make_unique<Mesh>(vertices, indices);
}

std::unique_ptr<Mesh> GeometryGenerator::createCone(float radius, float height, unsigned int radialSegments, const glm::vec3& color) {
    return createCylinder(radius, 0.001f, height, radialSegments, 1, color);
}

std::unique_ptr<Mesh> GeometryGenerator::createTorus(float majorRadius, float minorRadius, unsigned int majorSegments, unsigned int minorSegments, const glm::vec3& color) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    constexpr float PI = 3.14159265358979323846f;
    for (unsigned int i = 0; i <= majorSegments; ++i) {
        float u = static_cast<float>(i) / static_cast<float>(majorSegments);
        float theta = u * 2.0f * PI;
        float cosT = std::cos(theta);
        float sinT = std::sin(theta);

        for (unsigned int j = 0; j <= minorSegments; ++j) {
            float vFrac = static_cast<float>(j) / static_cast<float>(minorSegments);
            float phi = vFrac * 2.0f * PI;
            float cosP = std::cos(phi);
            float sinP = std::sin(phi);

            float r = majorRadius + minorRadius * cosP;
            glm::vec3 pos(r * cosT, minorRadius * sinP, r * sinT);
            glm::vec3 center(majorRadius * cosT, 0.0f, majorRadius * sinT);
            glm::vec3 norm = glm::normalize(pos - center);

            vertices.push_back({pos, norm, glm::vec2(u, vFrac), color});
        }
    }

    uint32_t stride = minorSegments + 1;
    for (unsigned int i = 0; i < majorSegments; ++i) {
        for (unsigned int j = 0; j < minorSegments; ++j) {
            uint32_t a = i * stride + j;
            uint32_t b = (i + 1) * stride + j;
            uint32_t c = (i + 1) * stride + (j + 1);
            uint32_t d = i * stride + (j + 1);
            indices.push_back(a); indices.push_back(b); indices.push_back(d);
            indices.push_back(b); indices.push_back(c); indices.push_back(d);
        }
    }

    return std::make_unique<Mesh>(vertices, indices);
}

} // namespace Graphics
} // namespace TileWeaver

