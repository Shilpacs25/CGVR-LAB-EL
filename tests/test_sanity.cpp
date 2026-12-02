#include <iostream>
#include <cassert>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "tiling/Tile.hpp"
#include "graphics/Camera.hpp"
#include "rendering/RenderObject.hpp"
#include "utils/Logger.hpp"

int main() {
    std::cout << "[TileWeaver Tests] Running Sanity and Environment Verification...\n";

    // 1. Test C++17 structured bindings
    auto [cols, rows] = std::pair<int, int>{4, 4};
    assert(cols == 4 && rows == 4);

    // 2. Test GLM Math
    glm::vec3 testVec(1.0f, 2.0f, 3.0f);
    glm::mat4 id(1.0f);
    glm::vec4 transformed = id * glm::vec4(testVec, 1.0f);
    assert(std::abs(transformed.x - 1.0f) < 1e-5f);
    assert(std::abs(transformed.y - 2.0f) < 1e-5f);
    assert(std::abs(transformed.z - 3.0f) < 1e-5f);

    // 3. Test Camera view and projection matrices
    TileWeaver::Graphics::Camera camera(glm::vec3(0.0f, 2.0f, 5.0f));
    glm::mat4 view = camera.getViewMatrix();
    glm::mat4 proj = camera.getProjectionMatrix(16.0f / 9.0f);
    assert(view[3][2] < 0.0f); // Camera looks down -Z
    assert(proj[3][2] != 0.0f); // Perspective projection is non-zero

    // Test camera keyboard movement
    glm::vec3 initialPos = camera.getPosition();
    camera.processKeyboard(TileWeaver::Graphics::CameraMovement::Forward, 0.1f);
    assert(camera.getPosition() != initialPos);

    // 4. Test RenderObject model matrix
    TileWeaver::Rendering::RenderObject obj;
    obj.position = glm::vec3(2.0f, 3.0f, -4.0f);
    obj.scale = glm::vec3(2.0f);
    glm::mat4 model = obj.getModelMatrix();
    assert(model[3][0] == 2.0f && model[3][1] == 3.0f && model[3][2] == -4.0f);

    // 5. Test Tile data structure
    TileWeaver::Tiling::Tile tile;
    tile.id = 1;
    tile.x = 0;
    tile.y = 0;
    tile.width = 320;
    tile.height = 180;
    tile.quality = TileWeaver::Tiling::TileQuality::High;
    tile.estimatedComplexity = 0.75f;

    assert(tile.id == 1);
    assert(tile.width == 320);
    assert(tile.quality == TileWeaver::Tiling::TileQuality::High);

    std::cout << "[TileWeaver Tests] All sanity checks passed successfully!\n";
    return 0;
}

