#include <iostream>
#include <cassert>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "tiling/Tile.hpp"
#include "tiling/TileManager.hpp"
#include "analysis/QualityMetrics.hpp"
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

    // 6. Test Tile Partitioning (divisible and non-divisible resolutions)
    {
        using namespace TileWeaver::Tiling;
        TileManager tm({4, 4, 1280, 720});
        assert(tm.tileCount() == 16);
        uint32_t totalPixels = 0;
        for (const auto& t : tm.getTiles()) {
            totalPixels += t.width * t.height;
        }
        assert(totalPixels == 1280u * 720u);

        // Non-divisible resolution 1023x767
        tm.onResize(1023, 767);
        uint32_t oddPixels = 0;
        for (const auto& t : tm.getTiles()) {
            oddPixels += t.width * t.height;
        }
        assert(oddPixels == 1023u * 767u);
    }

    // 7. Test Complexity Classification & Scale Mapping
    {
        using namespace TileWeaver::Tiling;
        assert(TileManager::classifyComplexity(0.0f) == TileQuality::Low);
        assert(TileManager::classifyComplexity(0.32f) == TileQuality::Low);
        assert(TileManager::classifyComplexity(0.33f) == TileQuality::Medium);
        assert(TileManager::classifyComplexity(0.65f) == TileQuality::Medium);
        assert(TileManager::classifyComplexity(0.66f) == TileQuality::High);
        assert(TileManager::classifyComplexity(1.0f) == TileQuality::High);

        assert(std::abs(TileManager::qualityToScale(TileQuality::Low) - 0.50f) < 1e-5f);
        assert(std::abs(TileManager::qualityToScale(TileQuality::Medium) - 0.75f) < 1e-5f);
        assert(std::abs(TileManager::qualityToScale(TileQuality::High) - 1.00f) < 1e-5f);
    }

    // 8. Test Temporal Complexity Smoothing (EMA) & Hysteresis Stability
    {
        using namespace TileWeaver::Tiling;
        float emaSlow = TileManager::applyEMA(0.40f, 0.30f, TileManager::ALPHA_SLOW);
        assert(std::abs(emaSlow - (0.15f * 0.40f + 0.85f * 0.30f)) < 1e-5f);
        // Single spike from 0.30 to 0.40 stays below 0.33 threshold with ALPHA_SLOW
        assert(TileManager::classifyComplexity(emaSlow) == TileQuality::Low);

        float emaFast = TileManager::applyEMA(0.80f, 0.20f, TileManager::ALPHA_FAST);
        assert(std::abs(emaFast - (0.60f * 0.80f + 0.40f * 0.20f)) < 1e-5f);
    }

    // 9. Test Complexity Scoring, Foveal Mode & Global Quality Cap
    {
        using namespace TileWeaver::Tiling;
        TileManager tm({4, 4, 1280, 720});
        ComplexityObjectInput obj;
        obj.model = glm::mat4(1.0f);
        obj.boundsMin = glm::vec3(-1.0f);
        obj.boundsMax = glm::vec3(1.0f);
        obj.triangleCount = 5000;
        obj.complexityWeight = 1.0f;

        glm::mat4 view = camera.getViewMatrix();
        glm::mat4 proj = camera.getProjectionMatrix(16.0f / 9.0f);
        tm.updateComplexityAndQuality({obj}, view, proj, true, true, TileQuality::Medium);

        // Center tile (col 2, row 2) should be capped at Medium due to globalCap
        bool foundCenter = false;
        for (const auto& t : tm.getTiles()) {
            assert(t.quality <= TileQuality::Medium);
            if (t.col == 2 && t.row == 2) {
                assert(t.quality == TileQuality::Medium);
                foundCenter = true;
            }
        }
        assert(foundCenter);
    }

    // 10. Test PSNR and SSIM Quality Metrics
    {
        using namespace TileWeaver::Analysis;
        std::vector<uint8_t> imgA(16 * 16 * 4, 128);
        std::vector<uint8_t> imgB = imgA;
        double psnrSame = computePSNR(imgA, imgB, 16, 16);
        double ssimSame = computeSSIM(imgA, imgB, 16, 16);
        assert(psnrSame >= 99.0);
        assert(std::abs(ssimSame - 1.0) < 1e-5);

        imgB[0] = 140;
        imgB[1] = 110;
        double psnrDiff = computePSNR(imgA, imgB, 16, 16);
        double ssimDiff = computeSSIM(imgA, imgB, 16, 16);
        assert(psnrDiff > 20.0 && psnrDiff < 90.0);
        assert(ssimDiff > 0.5 && ssimDiff <= 1.0);
    }

    std::cout << "[TileWeaver Tests] All sanity, tiling, TCS, and quality metric checks passed!\n";
    return 0;
}

