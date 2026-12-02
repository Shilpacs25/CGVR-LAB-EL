#pragma once

#include <memory>
#include <glm/glm.hpp>
#include <glm/vec2.hpp>

namespace TileWeaver {
namespace Graphics {

class GeometryGenerator {
public:
    // Creates a ground plane in the X-Z plane at Y = 0
    static std::unique_ptr<Mesh> createPlane(float width = 30.0f, float depth = 30.0f, int subdivisions = 20, const glm::vec2& worldOffset = {0.0f, 0.0f});

    // Creates a 3D unit cube centered at origin
    static std::unique_ptr<Mesh> createCube(float size = 1.0f);

    // Creates a 3D UV sphere with specified radius and subdivision complexity
    static std::unique_ptr<Mesh> createSphere(float radius = 1.0f, unsigned int rings = 24, unsigned int sectors = 32);
};

} // namespace Graphics
} // namespace TileWeaver

