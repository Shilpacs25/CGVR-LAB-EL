#pragma once

#include <vector>
#include <memory>
#include "rendering/Renderer.hpp"
#include "rendering/RenderObject.hpp"
#include "graphics/Shader.hpp"
#include "graphics/Camera.hpp"
#include "tiling/TileManager.hpp"

namespace TileWeaver {
namespace Rendering {

struct SceneStatistics {
    size_t totalObjects{0};
    size_t totalVertices{0};
    size_t totalTriangles{0};
    size_t lowPolyObjects{0};
    size_t midPolyObjects{0};
    size_t highPolyObjects{0};
    size_t ultraPolyObjects{0};
};

class SceneRenderer : public Renderer {
public:
    SceneRenderer();
    ~SceneRenderer() override = default;

    bool initialize() override;
    void beginFrame() override;
    void render() override;
    void endFrame() override;
    void shutdown() override;

    // Phase 1 rendering with camera & perspective
    void update(float deltaTime);
    // Render mode (0 = Lit Surface, 1 = Complexity Heatmap, 2 = Lit + Wireframe Overlay)
    void setRenderMode(int mode);
    int getRenderMode() const;
    // Complexity threshold for adaptive resolution (0.0 – 1.0)
    void setComplexityThreshold(float threshold);
    float getComplexityThreshold() const;
    // Re‑generate tiles/meshes after a threshold change (optional)
    void rebuildTiles();
    // Get tile statistics
    size_t getActiveTileCount() const;
    size_t getTotalTileTriangles() const;



    LightSource& getLight() { return m_light; }
    const LightSource& getLight() const { return m_light; }

    std::vector<RenderObject>& getObjects() { return m_objects; }
    const std::vector<RenderObject>& getObjects() const { return m_objects; }

    SceneStatistics getStatistics() const;

private:
    void setupSceneGeometries();

    Graphics::Shader m_phongShader;
    LightSource m_light;
    std::vector<RenderObject> m_objects;

    // Shared mesh cache to optimize GPU memory
    std::shared_ptr<Graphics::Mesh> m_planeMesh;
    std::shared_ptr<Graphics::Mesh> m_cubeMesh;
    std::shared_ptr<Graphics::Mesh> m_sphereLowMesh;
    std::shared_ptr<Graphics::Mesh> m_sphereMidMesh;
    std::shared_ptr<Graphics::Mesh> m_sphereHighMesh;
    std::shared_ptr<Graphics::Mesh> m_sphereUltraMesh;

    float m_lightOrbitAngle{0.0f};
    int m_renderMode{0};
    float m_complexityThreshold{0.5f};
    TileWeaver::Tiling::TileManager m_tileManager;

};

} // namespace Rendering
} // namespace TileWeaver

