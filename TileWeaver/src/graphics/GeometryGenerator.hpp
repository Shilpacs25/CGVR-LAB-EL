#pragma once

#include <memory>
#include "graphics/Mesh.hpp"

namespace TileWeaver {
namespace Graphics {

class GeometryGenerator {
public:
    // Shared procedural terrain elevation function (world XZ -> height Y)
    static float sampleTerrainHeight(float worldX, float worldZ);

    // Creates a ground plane in the X-Z plane at Y = 0
    static std::unique_ptr<Mesh> createPlane(float width = 30.0f, float depth = 30.0f, int subdivisions = 20);

    // Creates an adaptive terrain tile with watertight edge stitching against coarser neighbors
    static std::unique_ptr<Mesh> createAdaptiveTile(
        float worldCenterX,
        float worldCenterZ,
        float width,
        float depth,
        int subdivisions,
        int northSubdivs,
        int southSubdivs,
        int eastSubdivs,
        int westSubdivs);

    // Creates a 3D unit cube centered at origin
    static std::unique_ptr<Mesh> createCube(float size = 1.0f);

    // Creates a 3D UV sphere with specified radius and subdivision complexity
    static std::unique_ptr<Mesh> createSphere(float radius = 1.0f, unsigned int rings = 24, unsigned int sectors = 32);
};

} // namespace Graphics
} // namespace TileWeaver
