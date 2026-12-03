#pragma once

#include <memory>
#include <glm/glm.hpp>
#include <glm/vec2.hpp>
#include "graphics/Mesh.hpp"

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

    // Creates a flat subdivided plane in the X-Z plane at Y = 0
    static std::unique_ptr<Mesh> createFlatPlane(float width, float depth, int subdivisions, const glm::vec3& color = glm::vec3(1.0f));

    // Creates the procedural Lakeside Village terrain (meadow, lake basin, distant hills)
    static std::unique_ptr<Mesh> createTerrain(float width = 120.0f, float depth = 120.0f, int subdivisions = 96);

    // Creates a sky dome with vertical gradient vertex colors
    static std::unique_ptr<Mesh> createSkyDome(float radius = 95.0f, unsigned int rings = 16, unsigned int sectors = 24);

    // Creates a cylinder/frustum centered vertically around Y = 0 (from -height/2 to +height/2)
    static std::unique_ptr<Mesh> createCylinder(float bottomRadius, float topRadius, float height, unsigned int radialSegments, unsigned int heightSegments = 1, const glm::vec3& color = glm::vec3(1.0f));

    // Creates a cone centered vertically around Y = 0 (base at -height/2, apex at +height/2)
    static std::unique_ptr<Mesh> createCone(float radius, float height, unsigned int radialSegments, const glm::vec3& color = glm::vec3(1.0f));

    // Creates a torus in the X-Z plane centered at origin
    static std::unique_ptr<Mesh> createTorus(float majorRadius, float minorRadius, unsigned int majorSegments, unsigned int minorSegments, const glm::vec3& color = glm::vec3(1.0f));
};

} // namespace Graphics
} // namespace TileWeaver

