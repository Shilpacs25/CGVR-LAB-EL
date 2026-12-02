#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include "graphics/Mesh.hpp"

namespace TileWeaver {
namespace Tiling {

enum class TileQuality : uint8_t {
    Low = 0,
    Medium = 1,
    High = 2,
    Ultra = 3
};

// Geometry‑based complexity classification (independent of render quality)
enum class ComplexityClass : uint8_t {
    Low = 0,
    Medium = 1,
    High = 2
};

struct Tile {
    uint32_t id{0};
    uint32_t x{0};
    uint32_t y{0};
    uint32_t width{0};
    uint32_t height{0};
    glm::vec2 center{0.0f, 0.0f}; // pixel center
    glm::vec4 normalized{0.0f, 0.0f, 0.0f, 0.0f}; // left, right, top, bottom in [0,1]
    TileQuality quality{TileQuality::High};
    float estimatedComplexity{0.0f};

    // Adaptive tiling fields
    float resolutionLevel{0.0f}; // 0.0, 0.5, or 1.0
    std::shared_ptr<Graphics::Mesh> mesh; // generated plane mesh

};

struct TileGridConfig {
    uint32_t columns{4};
    uint32_t rows{4};
    uint32_t viewportWidth{1280};
    uint32_t viewportHeight{720};
};

} // namespace Tiling
} // namespace TileWeaver
