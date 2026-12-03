#pragma once

#include <cstdint>
#include <memory>
#include <glm/glm.hpp>

namespace TileWeaver {
namespace Graphics {
class Mesh;
}
} // namespace TileWeaver

namespace TileWeaver {
namespace Tiling {

enum class TileQuality : uint8_t { Low = 0, Medium = 1, High = 2, Ultra = 3 };

// New enum for the geometry‑based complexity classification (independent of
// render quality)
enum class ComplexityClass : uint8_t { Low = 0, Medium = 1, High = 2 };

struct Tile {
  uint32_t id{0};
  uint32_t col{0};
  uint32_t row{0};
  uint32_t x{0};
  uint32_t y{0};
  uint32_t width{0};
  uint32_t height{0};
  glm::vec2 center{0.0f, 0.0f}; // pixel center
  glm::vec4 normalized{0.0f, 0.0f, 0.0f,
                       0.0f}; // left, right, bottom, top in [0,1] (OpenGL bottom-left origin)
  TileQuality quality{TileQuality::High};
  float estimatedComplexity{0.0f};   // current frame raw normalized complexity [0,1]
  float smoothedComplexity{0.0f};    // EMA-smoothed complexity [0,1]
  float resolutionLevel{1.0f};       // normalized [0,1] for heatmap visualization
  float resolutionScale{1.0f};       // 0.50 (Low), 0.75 (Medium), 1.00 (High)
  uint32_t qualityTransitions{0};    // number of times quality tier changed
  float estimatedTriangles{0.0f};    // estimated triangles overlapping this tile
  std::shared_ptr<TileWeaver::Graphics::Mesh> mesh;
};

struct TileGridConfig {
  uint32_t columns{4};
  uint32_t rows{4};
  uint32_t viewportWidth{1280};
  uint32_t viewportHeight{720};
};

} // namespace Tiling
} // namespace TileWeaver
