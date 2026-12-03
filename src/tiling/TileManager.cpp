#include "TileManager.hpp"
#include "graphics/GeometryGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>

namespace TileWeaver {
namespace Tiling {

TileManager::TileManager() {
    // Default configuration
    generateTiles();
}

TileManager::TileManager(const TileGridConfig& config)
    : m_config(config) {
    generateTiles();
}

void TileManager::setConfig(const TileGridConfig& config) {
    m_config = config;
    generateTiles();
}

void TileManager::onResize(uint32_t newWidth, uint32_t newHeight) {
    if (m_config.viewportWidth != newWidth || m_config.viewportHeight != newHeight) {
        m_config.viewportWidth = newWidth;
        m_config.viewportHeight = newHeight;
        generateTiles();
    }
}

// Existing generateTiles implementation
void TileManager::generateTiles() {
    m_tiles.clear();
    // Guard against zero dimensions
    if (m_config.columns == 0 || m_config.rows == 0 || m_config.viewportWidth == 0 || m_config.viewportHeight == 0) {
        return;
    }
    // Compute base tile size (integer division)
    uint32_t baseTileWidth = m_config.viewportWidth / m_config.columns;
    uint32_t baseTileHeight = m_config.viewportHeight / m_config.rows;
    // Compute remainder pixels that need to be distributed to the last column/row
    uint32_t remainderW = m_config.viewportWidth % m_config.columns;
    uint32_t remainderH = m_config.viewportHeight % m_config.rows;

    uint32_t tileId = 0;
    for (uint32_t row = 0; row < m_config.rows; ++row) {
        uint32_t y = row * baseTileHeight;
        uint32_t tileHeight = baseTileHeight + (row == m_config.rows - 1 ? remainderH : 0);
        for (uint32_t col = 0; col < m_config.columns; ++col) {
            uint32_t x = col * baseTileWidth;
            uint32_t tileWidth = baseTileWidth + (col == m_config.columns - 1 ? remainderW : 0);

            Tile tile;
            tile.id = tileId++;
            tile.col = col;
            tile.row = row;
            tile.x = x;
            tile.y = y;
            tile.width = tileWidth;
            tile.height = tileHeight;
            tile.center = glm::vec2(x + tileWidth / 2.0f, y + tileHeight / 2.0f);
            // Normalized bounds: left, right, bottom, top in [0,1]
            tile.normalized = glm::vec4(
                static_cast<float>(x) / m_config.viewportWidth,
                static_cast<float>(x + tileWidth) / m_config.viewportWidth,
                static_cast<float>(y) / m_config.viewportHeight,
                static_cast<float>(y + tileHeight) / m_config.viewportHeight);
            tile.quality = TileQuality::High;
            tile.estimatedComplexity = 0.0f;
            tile.smoothedComplexity = 0.0f;
            tile.resolutionLevel = 1.0f;
            tile.resolutionScale = 1.0f;
            m_tiles.push_back(tile);
        }
    }
    m_hasPrevSmoothed = false;
}

TileQuality TileManager::classifyComplexity(float score) {
    if (score < 0.33f) return TileQuality::Low;
    if (score < 0.66f) return TileQuality::Medium;
    return TileQuality::High;
}

float TileManager::applyEMA(float current, float previous, float alpha) {
    return alpha * current + (1.0f - alpha) * previous;
}

float TileManager::qualityToScale(TileQuality quality) {
    switch (quality) {
        case TileQuality::Low:    return 0.50f;
        case TileQuality::Medium: return 0.75f;
        case TileQuality::High:
        case TileQuality::Ultra:
        default:                  return 1.00f;
    }
}

void TileManager::updateComplexityAndQuality(const std::vector<ComplexityObjectInput>& objects,
                                             const glm::mat4& viewMatrix,
                                             const glm::mat4& projectionMatrix,
                                             bool tcsEnabled,
                                             bool fovealMode,
                                             TileQuality globalCap) {
    if (m_tiles.empty()) return;

    // 1. Detect camera movement by comparing current and previous view matrices
    m_cameraMoving = false;
    if (m_hasPrevView) {
        float maxDiff = 0.0f;
        for (int c = 0; c < 4; ++c) {
            for (int r = 0; r < 4; ++r) {
                maxDiff = std::max(maxDiff, std::abs(viewMatrix[c][r] - m_prevViewMatrix[c][r]));
            }
        }
        m_cameraMoving = (maxDiff > 1e-4f);
    }
    m_prevViewMatrix = viewMatrix;
    m_hasPrevView = true;

    m_lastAlpha = m_cameraMoving ? ALPHA_FAST : ALPHA_SLOW;

    // 2. Project each object's AABB to screen space and accumulate per-tile complexity
    std::vector<float> rawScores(m_tiles.size(), 0.0f);
    std::vector<float> triEstimates(m_tiles.size(), 0.0f);

    const glm::mat4 vp = projectionMatrix * viewMatrix;

    for (const auto& obj : objects) {
        if (obj.isSky || obj.triangleCount == 0) continue;

        const glm::vec3& bMin = obj.boundsMin;
        const glm::vec3& bMax = obj.boundsMax;
        const glm::vec3 corners[8] = {
            {bMin.x, bMin.y, bMin.z}, {bMax.x, bMin.y, bMin.z},
            {bMin.x, bMax.y, bMin.z}, {bMax.x, bMax.y, bMin.z},
            {bMin.x, bMin.y, bMax.z}, {bMax.x, bMin.y, bMax.z},
            {bMin.x, bMax.y, bMax.z}, {bMax.x, bMax.y, bMax.z}
        };

        const glm::mat4 mvp = vp * obj.model;
        int behindCount = 0;
        int outLeft = 0, outRight = 0, outBottom = 0, outTop = 0, outFar = 0;

        float minU = 1.0f, maxU = 0.0f;
        float minV = 1.0f, maxV = 0.0f;

        for (int i = 0; i < 8; ++i) {
            glm::vec4 clip = mvp * glm::vec4(corners[i], 1.0f);
            if (clip.w <= 0.001f) {
                behindCount++;
                continue;
            }
            if (clip.x < -clip.w) outLeft++;
            if (clip.x >  clip.w) outRight++;
            if (clip.y < -clip.w) outBottom++;
            if (clip.y >  clip.w) outTop++;
            if (clip.z >  clip.w) outFar++;

            float ndcX = glm::clamp(clip.x / clip.w, -1.0f, 1.0f);
            float ndcY = glm::clamp(clip.y / clip.w, -1.0f, 1.0f);
            float u = (ndcX + 1.0f) * 0.5f;
            float v = (ndcY + 1.0f) * 0.5f;
            minU = std::min(minU, u);
            maxU = std::max(maxU, u);
            minV = std::min(minV, v);
            maxV = std::max(maxV, v);
        }

        // Frustum cull if all corners are behind camera or outside one plane
        if (behindCount == 8 || outLeft == 8 || outRight == 8 || outBottom == 8 || outTop == 8 || outFar == 8) {
            continue;
        }

        // If some corners were behind the near plane, expand bounds conservatively
        if (behindCount > 0) {
            minU = 0.0f; maxU = 1.0f;
            minV = 0.0f; maxV = 1.0f;
        }

        float objArea = std::max(0.0005f, (maxU - minU) * (maxV - minV));
        float weightedTris = static_cast<float>(obj.triangleCount) * obj.complexityWeight;

        for (size_t ti = 0; ti < m_tiles.size(); ++ti) {
            const Tile& tile = m_tiles[ti];
            float tLeft = tile.normalized.x;
            float tRight = tile.normalized.y;
            float tBottom = tile.normalized.z;
            float tTop = tile.normalized.w;

            float ovW = std::min(maxU, tRight) - std::max(minU, tLeft);
            float ovH = std::min(maxV, tTop) - std::max(minV, tBottom);
            if (ovW > 0.0f && ovH > 0.0f) {
                float overlapFraction = (ovW * ovH) / objArea;
                rawScores[ti] += weightedTris * overlapFraction;
                triEstimates[ti] += static_cast<float>(obj.triangleCount) * overlapFraction;
            }
        }
    }

    // 3. Normalize into [0, 1]
    float maxRaw = 1.0f;
    for (float s : rawScores) {
        maxRaw = std::max(maxRaw, s);
    }

    // Center tile coordinates for optional Foveal Priority Mode
    const uint32_t centerCol = m_config.columns / 2;
    const uint32_t centerRow = m_config.rows / 2;

    for (size_t ti = 0; ti < m_tiles.size(); ++ti) {
        Tile& tile = m_tiles[ti];
        float normalizedScore = glm::clamp(rawScores[ti] / maxRaw, 0.0f, 1.0f);
        tile.estimatedComplexity = normalizedScore;
        tile.estimatedTriangles = triEstimates[ti];

        if (!m_hasPrevSmoothed || !tcsEnabled) {
            tile.smoothedComplexity = normalizedScore;
        } else {
            tile.smoothedComplexity = applyEMA(normalizedScore, tile.smoothedComplexity, m_lastAlpha);
        }

        TileQuality assigned = classifyComplexity(tile.smoothedComplexity);

        // Optional Foveal Priority Mode (center tile High, 8-neighbors >= Medium)
        if (fovealMode) {
            int dc = std::abs(static_cast<int>(tile.col) - static_cast<int>(centerCol));
            int dr = std::abs(static_cast<int>(tile.row) - static_cast<int>(centerRow));
            if (dc == 0 && dr == 0) {
                assigned = TileQuality::High;
            } else if (dc <= 1 && dr <= 1) {
                if (assigned < TileQuality::Medium) {
                    assigned = TileQuality::Medium;
                }
            }
        }

        // Enforce global quality cap
        if (assigned > globalCap) {
            assigned = globalCap;
        }

        if (m_hasPrevSmoothed && tile.quality != assigned) {
            tile.qualityTransitions++;
            m_totalTransitions++;
        }

        tile.quality = assigned;
        tile.resolutionScale = qualityToScale(assigned);
        tile.resolutionLevel = tile.smoothedComplexity;
    }

    m_hasPrevSmoothed = true;
}

// Rebuild tile meshes based on terrain complexity.
void TileManager::rebuildTiles(float complexityThreshold) {
    // Ensure GeometryGenerator is available
    using TileWeaver::Graphics::GeometryGenerator;
    for (auto &tile : m_tiles) {
        // Simple heuristic: compare estimatedComplexity with threshold
        float ratio = (complexityThreshold > 0.0f) ? (tile.estimatedComplexity / complexityThreshold) : 0.0f;
        // Determine resolution level and subdivisions
        int subdivisions = 2; // low
        if (ratio < 0.33f) {
            tile.resolutionLevel = 0.0f;
            subdivisions = 2;
        } else if (ratio < 0.66f) {
            tile.resolutionLevel = 0.5f;
            subdivisions = 8;
        } else {
            tile.resolutionLevel = 1.0f;
            subdivisions = 24;
        }
        // Generate the plane mesh for this tile. The mesh is currently not stored in Tile;
        // this call can be extended to assign the generated mesh to a tile-specific field.
        auto mesh = GeometryGenerator::createPlane(static_cast<float>(tile.width), static_cast<float>(tile.height), subdivisions, tile.center);
        (void)mesh; // suppress unused variable warning
    }
}

} // namespace Tiling
} // namespace TileWeaver

