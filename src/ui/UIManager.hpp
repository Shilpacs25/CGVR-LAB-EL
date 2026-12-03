#pragma once

#include <glm/glm.hpp>
#include "analysis/QualityMetrics.hpp"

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
  bool showNavigationHelp{true};
  bool showTileOverlay{false};
  bool showTileIds{true};
  bool showSceneGraph{true};
  float fps{0.0f};
  float cpuTimeMs{0.0f};
  float gpuTimeMs{0.0f};
  int activeTileCount{0};
  int tileTriangleCount{0};
  int renderMode{0};
  bool adaptiveEnabled{true};
  bool tcsEnabled{true};
  bool fovealMode{false};
  bool lightingEnabled{true};
  int globalQualityCap{2}; // 0=Low, 1=Medium, 2=High
  float complexityThreshold{0.5f};
  bool benchmarkRequested{false};
  int gridCols{4};
  int gridRows{4};
  Analysis::QualityMetrics metrics{};
};

class UIManager {
public:
  UIManager();
  ~UIManager();

  UIManager(const UIManager &) = delete;
  UIManager &operator=(const UIManager &) = delete;

  bool initialize(GLFWwindow *window, const char *glslVersion = "#version 330");
  void shutdown();

  void beginFrame();
  void render(UIData &data, Graphics::Camera &camera,
              Rendering::SceneRenderer &sceneRenderer, int windowWidth,
              int windowHeight);
  void endFrame();

private:
  bool m_initialized{false};
};

} // namespace UI
} // namespace TileWeaver
