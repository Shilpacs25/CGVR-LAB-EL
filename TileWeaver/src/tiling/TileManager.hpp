#pragma once

#include <vector>
#include <cstdint>
#include <glm/glm.hpp>
#include <memory>

#include "Tile.hpp"
#include "graphics/GeometryGenerator.hpp"

namespace TileWeaver {
namespace Tiling {

/**
 * Manages a grid of tiles covering the viewport.
 * Handles generation, resizing and provides access to tile data.
 */
class TileManager {
public:
    TileManager();
    explicit TileManager(const TileGridConfig& config);

    // Regenerate tiles for a new grid configuration.
    void setConfig(const TileGridConfig& config);
    // Update viewport size (e.g., on window resize).
    void onResize(uint32_t newWidth, uint32_t newHeight);

    const std::vector<Tile>& getTiles() const { return m_tiles; }
    const TileGridConfig& getConfig() const { return m_config; }

    // Helper to compute total number of tiles.
    uint32_t tileCount() const { return static_cast<uint32_t>(m_tiles.size()); }

    // Adaptive tiling: rebuild meshes based on complexity threshold.
    void rebuildTiles(float complexityThreshold);

private:
    void generateTiles();
    TileGridConfig m_config{};
    std::vector<Tile> m_tiles;
};

} // namespace Tiling
} // namespace TileWeaver


#include <vector>
#include <cstdint>
#include <glm/glm.hpp>
