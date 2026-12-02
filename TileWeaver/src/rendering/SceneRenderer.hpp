#pragma once

#include <vector>
#include <memory>
#include "rendering/Renderer.hpp"
#include "rendering/RenderObject.hpp"
#include "graphics/Shader.hpp"
#include "graphics/Camera.hpp"
#include "graphics/GeometryGenerator.hpp"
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

    void update(float deltaTime);
    void renderScene(const Graphics::Camera& camera, float aspectRatio);

    // Adaptive tiling & dynamic quality allocator interface
    void rebuildTiles();
    size_t getActiveTileCount() const;
    size_t getVisibleTileCount() const { return m_visibleTileCount; }
    size_t getTotalTileTriangles() const;
    float getEffectiveThreshold() const { return m_effectiveThreshold; }

    void setRenderMode(int mode) { m_renderMode = mode; }
    int getRenderMode() const { return m_renderMode; }
    void setComplexityThreshold(float threshold) { m_complexityThreshold = threshold; }
    float getComplexityThreshold() const { return m_complexityThreshold; }

    void setFrustumCullingEnabled(bool enabled) { m_frustumCullingEnabled = enabled; }
    bool isFrustumCullingEnabled() const { return m_frustumCullingEnabled; }

    void setDynamicBudgetEnabled(bool enabled) { m_dynamicBudgetEnabled = enabled; }
    bool isDynamicBudgetEnabled() const { return m_dynamicBudgetEnabled; }
    void setTriangleBudget(int budget) { m_triangleBudget = budget; }
    int getTriangleBudget() const { return m_triangleBudget; }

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

    std::shared_ptr<Graphics::Mesh> m_planeMesh;
    std::shared_ptr<Graphics::Mesh> m_cubeMesh;
    std::shared_ptr<Graphics::Mesh> m_sphereLowMesh;
    std::shared_ptr<Graphics::Mesh> m_sphereMidMesh;
    std::shared_ptr<Graphics::Mesh> m_sphereHighMesh;
    std::shared_ptr<Graphics::Mesh> m_sphereUltraMesh;

    TileWeaver::Tiling::TileManager m_tileManager;
    float m_complexityThreshold{0.5f};
    float m_effectiveThreshold{0.5f};
    int m_renderMode{0};
    bool m_frustumCullingEnabled{true};
    bool m_dynamicBudgetEnabled{false};
    int m_triangleBudget{6000};
    mutable size_t m_visibleTileCount{0};

    float m_lightOrbitAngle{0.0f};
    bool m_initialized{false};
};

} // namespace Rendering
} // namespace TileWeaver
