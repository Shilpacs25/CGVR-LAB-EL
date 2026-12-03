#pragma once

#include <cstdint>
#include <vector>

namespace TileWeaver {
namespace Analysis {

struct QualityMetrics {
    double psnr{0.0};
    double ssim{0.0};
    double renderTimeMs{0.0};
    double gpuTimeMs{0.0};
    double uniformGpuTimeMs{0.0};
    double uniformCpuTimeMs{0.0};
    double adaptiveGpuTimeMs{0.0};
    double adaptiveCpuTimeMs{0.0};
    float pixelReductionPercent{0.0f};
    uint32_t activeTilesCount{0};
    uint32_t qualityDistribution[3]{0, 0, 0}; // Low, Medium, High
    bool hasComparison{false};
};

// Computes Peak Signal-to-Noise Ratio (dB) between two RGBA8 buffers of identical dimensions.
double computePSNR(const std::vector<uint8_t>& refRGBA,
                   const std::vector<uint8_t>& testRGBA,
                   int width, int height);

// Computes Mean Structural Similarity Index (SSIM) on luminance using 8x8 blocks.
double computeSSIM(const std::vector<uint8_t>& refRGBA,
                   const std::vector<uint8_t>& testRGBA,
                   int width, int height);

} // namespace Analysis
} // namespace TileWeaver

