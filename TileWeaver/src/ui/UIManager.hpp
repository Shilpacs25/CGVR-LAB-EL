#pragma once

#include <cstddef>
#include <glm/glm.hpp>

struct GLFWwindow;

namespace TileWeaver {

namespace Graphics {
    class Camera;
}

namespace Rendering {
    class SceneRenderer;
}

namespace UI {

struct UIData {
    float clearColor[4]{0.10f, 0.12f, 0.16f, 1.0f};
    bool showDemoWindow{false};
    bool showTileOverlay{true};
    bool showTileIds{false};
    bool showSceneGraph{true};
    bool showNavigationHelp{false};
    int renderMode{0}; // 0=Lit, 1=Heatmap, 2=Lit+Wireframe
    float complexityThreshold{0.5f};
    bool enableFrustumCulling{true};
    bool enableDynamicBudget{false};
    int triangleBudget{6000};

    // Flags for UI callbacks
    bool renderModeChanged{false};
    bool complexityThresholdChanged{false};
    bool frustumCullingChanged{false};
    bool dynamicBudgetChanged{false};
    bool resetCameraRequested{false};
    bool isometricCameraRequested{false};
    bool topDownCameraRequested{false};
    bool closeUpCameraRequested{false};

    // Telemetry fields
    float fps{0.0f};
    float frameTimeMs{0.0f};
    size_t activeTileCount{0};
    size_t visibleTileCount{0};
    size_t tileTriangleCount{0};

    int gridCols{4};
    int gridRows{4};
};

class UIManager {
public:
    UIManager();
    ~UIManager();

    bool initialize(GLFWwindow* window, const char* glslVersion = "#version 330");
    void shutdown();

    void beginFrame();
    void render(UIData& data,
                Graphics::Camera& camera,
                Rendering::SceneRenderer& sceneRenderer,
                int windowWidth,
                int windowHeight);
    void endFrame();

    bool wantCaptureMouse() const;
    bool wantCaptureKeyboard() const;

private:
    bool m_initialized{false};
};

} // namespace UI
} // namespace TileWeaver
