#pragma once

#include <cstdint>

namespace TileWeaver {
namespace Analysis {

struct QualityMetrics {
    double psnr{0.0};
    double ssim{0.0};
    double renderTimeMs{0.0};
    uint32_t activeTilesCount{0};
    float qualityDistribution[4]{0.0f, 0.0f, 0.0f, 0.0f}; // Low, Medium, High, Ultra
};

} // namespace Analysis
} // namespace TileWeaver

