#include "TileManager.hpp"
#include "graphics/GeometryGenerator.hpp"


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
            tile.x = x;
            tile.y = y;
            tile.width = tileWidth;
            tile.height = tileHeight;
            tile.center = glm::vec2(x + tileWidth / 2.0f, y + tileHeight / 2.0f);
            // Normalized bounds: left, right, top, bottom in [0,1]
            tile.normalized = glm::vec4(
                static_cast<float>(x) / m_config.viewportWidth,
                static_cast<float>(x + tileWidth) / m_config.viewportWidth,
                static_cast<float>(y) / m_config.viewportHeight,
                static_cast<float>(y + tileHeight) / m_config.viewportHeight);
            tile.quality = TileQuality::High; // default quality level
            tile.estimatedComplexity = 0.0f;
            tile.resolutionLevel = 0.0f;
            m_tiles.push_back(tile);
        }
    }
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


}

} // namespace Tiling
} // namespace TileWeaver

