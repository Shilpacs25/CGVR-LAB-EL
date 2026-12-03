#pragma once

#include <vector>
#include <cstdint>
#include <glm/glm.hpp>

#include "Tile.hpp"

namespace TileWeaver {
namespace Tiling {

struct ComplexityObjectInput {
    glm::mat4 model{1.0f};
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
    size_t triangleCount{0};
    float complexityWeight{1.0f};
    bool isSky{false};
};

/**
 * Manages a grid of tiles covering the viewport.
 * Handles generation, resizing, complexity scoring, and Temporal Complexity Smoothing (TCS).
 */
class TileManager {
public:
    static constexpr float ALPHA_SLOW = 0.15f;
    static constexpr float ALPHA_FAST = 0.60f;

    TileManager();
    explicit TileManager(const TileGridConfig& config);

    // Regenerate tiles for a new grid configuration.
    void setConfig(const TileGridConfig& config);
    // Update viewport size (e.g., on window resize).
    void onResize(uint32_t newWidth, uint32_t newHeight);

    const std::vector<Tile>& getTiles() const { return m_tiles; }
    std::vector<Tile>& getTilesMutable() { return m_tiles; }
    const TileGridConfig& getConfig() const { return m_config; }

    // Helper to compute total number of tiles.
    uint32_t tileCount() const { return static_cast<uint32_t>(m_tiles.size()); }

    // Rebuild tile meshes based on terrain complexity.
    void rebuildTiles(float complexityThreshold);

    // Project scene objects, compute normalized complexity [0,1], apply TCS EMA, and assign quality.
    void updateComplexityAndQuality(const std::vector<ComplexityObjectInput>& objects,
                                    const glm::mat4& viewMatrix,
                                    const glm::mat4& projectionMatrix,
                                    bool tcsEnabled = true,
                                    bool fovealMode = false,
                                    TileQuality globalCap = TileQuality::High);

    bool isCameraMoving() const { return m_cameraMoving; }
    float getLastAlpha() const { return m_lastAlpha; }
    uint32_t getTotalQualityTransitions() const { return m_totalTransitions; }

    // Pure helpers for classification, EMA smoothing, and resolution scale
    static TileQuality classifyComplexity(float score);
    static float applyEMA(float current, float previous, float alpha);
    static float qualityToScale(TileQuality quality);

private:
    void generateTiles();
    TileGridConfig m_config{};
    std::vector<Tile> m_tiles;
    glm::mat4 m_prevViewMatrix{1.0f};
    bool m_hasPrevView{false};
    bool m_hasPrevSmoothed{false};
    bool m_cameraMoving{false};
    float m_lastAlpha{ALPHA_SLOW};
    uint32_t m_totalTransitions{0};
};

} // namespace Tiling
} // namespace TileWeaver
