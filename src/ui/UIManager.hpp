#pragma once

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
  float fps{0.0f};
  float frameTimeMs{0.0f};
  int activeTileCount{0};
  int tileTriangleCount{0};
  int renderMode{0};
  float complexityThreshold{0.5f};
  bool fpsChanged{false};
  bool renderModeRequested{false};
  bool complexityThresholdRequested{false};
  bool activeTileCountChanged{false};
  bool tileTriangleCountChanged{false};
  int gridCols{4};
  int gridRows{4};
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
