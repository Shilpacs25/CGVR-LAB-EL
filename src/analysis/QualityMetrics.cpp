#include "analysis/QualityMetrics.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace TileWeaver {
namespace Analysis {

double computePSNR(const std::vector<uint8_t>& refRGBA,
                   const std::vector<uint8_t>& testRGBA,
                   int width, int height) {
    if (width <= 0 || height <= 0) return 0.0;
    const size_t pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height);
    if (refRGBA.size() < pixelCount * 4 || testRGBA.size() < pixelCount * 4) return 0.0;

    double mse = 0.0;
    for (size_t i = 0; i < pixelCount; ++i) {
        const size_t idx = i * 4;
        for (int c = 0; c < 3; ++c) {
            double diff = static_cast<double>(refRGBA[idx + c]) - static_cast<double>(testRGBA[idx + c]);
            mse += diff * diff;
        }
    }
    mse /= static_cast<double>(pixelCount * 3);
    if (mse <= 1e-12) {
        return 100.0; // Effectively identical (capped for display)
    }
    return 10.0 * std::log10((255.0 * 255.0) / mse);
}

double computeSSIM(const std::vector<uint8_t>& refRGBA,
                   const std::vector<uint8_t>& testRGBA,
                   int width, int height) {
    if (width < 8 || height < 8) return 0.0;
    const size_t pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height);
    if (refRGBA.size() < pixelCount * 4 || testRGBA.size() < pixelCount * 4) return 0.0;

    // Convert RGBA8 to ITU-R BT.601 luminance [0, 255]
    std::vector<double> lumRef(pixelCount);
    std::vector<double> lumTest(pixelCount);
    for (size_t i = 0; i < pixelCount; ++i) {
        const size_t idx = i * 4;
        lumRef[i]  = 0.299 * refRGBA[idx]  + 0.587 * refRGBA[idx + 1]  + 0.114 * refRGBA[idx + 2];
        lumTest[i] = 0.299 * testRGBA[idx] + 0.587 * testRGBA[idx + 1] + 0.114 * testRGBA[idx + 2];
    }

    constexpr double C1 = (0.01 * 255.0) * (0.01 * 255.0);
    constexpr double C2 = (0.03 * 255.0) * (0.03 * 255.0);
    constexpr int BLOCK = 8;

    double ssimSum = 0.0;
    int blockCount = 0;

    for (int y = 0; y + BLOCK <= height; y += BLOCK) {
        for (int x = 0; x + BLOCK <= width; x += BLOCK) {
            double meanX = 0.0, meanY = 0.0;
            for (int dy = 0; dy < BLOCK; ++dy) {
                for (int dx = 0; dx < BLOCK; ++dx) {
                    size_t idx = static_cast<size_t>(y + dy) * width + (x + dx);
                    meanX += lumRef[idx];
                    meanY += lumTest[idx];
                }
            }
            constexpr double invN = 1.0 / (BLOCK * BLOCK);
            meanX *= invN;
            meanY *= invN;

            double varX = 0.0, varY = 0.0, covXY = 0.0;
            for (int dy = 0; dy < BLOCK; ++dy) {
                for (int dx = 0; dx < BLOCK; ++dx) {
                    size_t idx = static_cast<size_t>(y + dy) * width + (x + dx);
                    double dxVal = lumRef[idx] - meanX;
                    double dyVal = lumTest[idx] - meanY;
                    varX += dxVal * dxVal;
                    varY += dyVal * dyVal;
                    covXY += dxVal * dyVal;
                }
            }
            varX *= invN;
            varY *= invN;
            covXY *= invN;

            double num = (2.0 * meanX * meanY + C1) * (2.0 * covXY + C2);
            double den = (meanX * meanX + meanY * meanY + C1) * (varX + varY + C2);
            ssimSum += num / den;
            blockCount++;
        }
    }

    return (blockCount > 0) ? (ssimSum / static_cast<double>(blockCount)) : 0.0;
}

} // namespace Analysis
} // namespace TileWeaver
