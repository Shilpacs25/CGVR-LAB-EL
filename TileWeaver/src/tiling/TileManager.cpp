#include "TileManager.hpp"
#include "Tile.hpp"
#include "graphics/GeometryGenerator.hpp"

#include <cmath>
#include <vector>
#include <algorithm>
#include <glm/glm.hpp>

namespace TileWeaver {
namespace Tiling {

TileManager::TileManager() {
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

void TileManager::generateTiles() {
    m_tiles.clear();
    if (m_config.columns == 0 || m_config.rows == 0 || m_config.viewportWidth == 0 || m_config.viewportHeight == 0) {
        return;
    }

    uint32_t baseTileWidth = m_config.viewportWidth / m_config.columns;
    uint32_t baseTileHeight = m_config.viewportHeight / m_config.rows;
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
            tile.x = x;
            tile.y = y;
            tile.width = tileWidth;
            tile.height = tileHeight;
            tile.center = glm::vec2(x + tileWidth / 2.0f, y + tileHeight / 2.0f);
            tile.normalized = glm::vec4(
                static_cast<float>(x) / m_config.viewportWidth,
                static_cast<float>(x + tileWidth) / m_config.viewportWidth,
                static_cast<float>(y) / m_config.viewportHeight,
                static_cast<float>(y + tileHeight) / m_config.viewportHeight);
            tile.quality = TileQuality::High;
            tile.estimatedComplexity = 0.5f;
            tile.resolutionLevel = 0.0f;
            tile.mesh.reset();
            m_tiles.push_back(tile);
        }
    }
}

void TileManager::rebuildTiles(float complexityThreshold) {
    const float worldSpan = 36.0f;
    const uint32_t cols = m_config.columns;
    const uint32_t rows = m_config.rows;
    if (m_tiles.size() != static_cast<size_t>(cols * rows)) {
        return;
    }

    std::vector<int> tileSubdivs(m_tiles.size(), 2);

    // Pass 1: Estimate geometric slope/curvature complexity + object-zone proximity for every tile
    for (size_t idx = 0; idx < m_tiles.size(); ++idx) {
        auto& tile = m_tiles[idx];
        float worldCx = (0.5f * (tile.normalized.x + tile.normalized.y) - 0.5f) * worldSpan;
        float worldCz = (0.5f * (tile.normalized.z + tile.normalized.w) - 0.5f) * worldSpan;
        float worldW = (tile.normalized.y - tile.normalized.x) * worldSpan;
        float worldD = (tile.normalized.w - tile.normalized.z) * worldSpan;

        // Sample 5x5 grid across the tile to measure terrain curvature & slope variance
        float curvatureSum = 0.0f;
        const float step = 0.35f;
        for (int sy = -2; sy <= 2; ++sy) {
            for (int sx = -2; sx <= 2; ++sx) {
                float px = worldCx + (sx / 4.0f) * worldW;
                float pz = worldCz + (sy / 4.0f) * worldD;
                float hC = Graphics::GeometryGenerator::sampleTerrainHeight(px, pz);
                float hX1 = Graphics::GeometryGenerator::sampleTerrainHeight(px - step, pz);
                float hX2 = Graphics::GeometryGenerator::sampleTerrainHeight(px + step, pz);
                float hZ1 = Graphics::GeometryGenerator::sampleTerrainHeight(px, pz - step);
                float hZ2 = Graphics::GeometryGenerator::sampleTerrainHeight(px, pz + step);
                float laplacian = std::abs(hX1 + hX2 + hZ1 + hZ2 - 4.0f * hC) / (step * step);
                curvatureSum += laplacian;
            }
        }
        float terrainComplexity = std::clamp((curvatureSum / 25.0f) * 0.55f, 0.0f, 1.0f);

        // Combine terrain curvature with central hero-zone focal weight
        float distFromCenter = glm::length(glm::vec2(worldCx, worldCz)) / (worldSpan * 0.5f);
        float focalWeight = std::clamp(1.0f - distFromCenter * 0.75f, 0.0f, 1.0f);
        tile.estimatedComplexity = std::clamp(0.60f * terrainComplexity + 0.40f * focalWeight, 0.05f, 1.0f);

        if (tile.estimatedComplexity < complexityThreshold * 0.65f) {
            tile.resolutionLevel = 0.0f;
            tile.quality = TileQuality::Low;
            tileSubdivs[idx] = 2;
        } else if (tile.estimatedComplexity < complexityThreshold * 1.15f) {
            tile.resolutionLevel = 0.5f;
            tile.quality = TileQuality::Medium;
            tileSubdivs[idx] = 8;
        } else {
            tile.resolutionLevel = 1.0f;
            tile.quality = TileQuality::High;
            tileSubdivs[idx] = 24;
        }
    }

    // Pass 2: Build watertight tile meshes stitched against North/South/East/West neighbors
    for (uint32_t r = 0; r < rows; ++r) {
        for (uint32_t c = 0; c < cols; ++c) {
            size_t idx = r * cols + c;
            auto& tile = m_tiles[idx];

            int selfSub = tileSubdivs[idx];
            int northSub = (r > 0)        ? tileSubdivs[(r - 1) * cols + c] : selfSub;
            int southSub = (r + 1 < rows) ? tileSubdivs[(r + 1) * cols + c] : selfSub;
            int westSub  = (c > 0)        ? tileSubdivs[r * cols + (c - 1)] : selfSub;
            int eastSub  = (c + 1 < cols) ? tileSubdivs[r * cols + (c + 1)] : selfSub;

            float worldCx = (0.5f * (tile.normalized.x + tile.normalized.y) - 0.5f) * worldSpan;
            float worldCz = (0.5f * (tile.normalized.z + tile.normalized.w) - 0.5f) * worldSpan;
            float worldW = (tile.normalized.y - tile.normalized.x) * worldSpan;
            float worldD = (tile.normalized.w - tile.normalized.z) * worldSpan;

            tile.mesh = Graphics::GeometryGenerator::createAdaptiveTile(
                worldCx, worldCz, worldW, worldD,
                selfSub, northSub, southSub, eastSub, westSub);
        }
    }
}

} // namespace Tiling
} // namespace TileWeaver
