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

    // Phase 1 rendering with camera & perspective
    void update(float deltaTime);
    void renderScene(const Graphics::Camera& camera, float aspectRatio);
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

    void setLightingEnabled(bool enabled) { m_lightingEnabled = enabled; }
    bool isLightingEnabled() const { return m_lightingEnabled; }

    void setAdaptiveEnabled(bool enabled) { m_adaptiveEnabled = enabled; }
    bool isAdaptiveEnabled() const { return m_adaptiveEnabled; }

    void setTCSEnabled(bool enabled) { m_tcsEnabled = enabled; }
    bool isTCSEnabled() const { return m_tcsEnabled; }

    void setFovealMode(bool enabled) { m_fovealMode = enabled; }
    bool isFovealMode() const { return m_fovealMode; }

    void setGlobalQualityCap(Tiling::TileQuality cap) { m_globalQualityCap = cap; }
    Tiling::TileQuality getGlobalQualityCap() const { return m_globalQualityCap; }

    void onViewportResize(uint32_t width, uint32_t height);
    void setGridDimensions(uint32_t cols, uint32_t rows);

    size_t getRenderedPixels() const { return m_renderedPixels; }
    size_t getNativePixels() const { return m_nativePixels; }
    float getPixelReductionPercent() const;

    const Tiling::TileManager& getTileManager() const { return m_tileManager; }

    std::vector<RenderObject>& getObjects() { return m_objects; }
    const std::vector<RenderObject>& getObjects() const { return m_objects; }

    SceneStatistics getStatistics() const;

private:
    struct TileRenderTarget {
        GLuint fbo{0};
        GLuint colorTex{0};
        GLuint depthRbo{0};
        uint32_t width{0};
        uint32_t height{0};
    };

    void setupSceneGeometries();
    void ensureTileRenderTargets();
    void destroyTileRenderTargets();
    void initCompositeQuad();
    void destroyCompositeQuad();
    void drawSceneObjects(const glm::mat4& view, const glm::mat4& projection,
                          float tileResolutionLevel,
                          const std::vector<glm::vec4>* objectScreenBounds = nullptr,
                          const glm::vec4* tileNormBounds = nullptr);
    static glm::mat4 computeTileCropMatrix(const Tiling::Tile& tile);

    Graphics::Shader m_phongShader;
    Graphics::Shader m_compositeShader;
    GLuint m_quadVao{0};
    GLuint m_quadVbo{0};
    std::vector<TileRenderTarget> m_tileTargets;
    LightSource m_light;
    std::vector<RenderObject> m_objects;

    // Shared mesh cache to optimize GPU memory
    std::shared_ptr<Graphics::Mesh> m_skyDomeMesh;
    std::shared_ptr<Graphics::Mesh> m_terrainMesh;
    std::shared_ptr<Graphics::Mesh> m_lakeMesh;
    std::shared_ptr<Graphics::Mesh> m_cloudMesh;
    std::shared_ptr<Graphics::Mesh> m_cubeMesh;
    std::shared_ptr<Graphics::Mesh> m_trunkMesh;
    std::shared_ptr<Graphics::Mesh> m_pineConeMesh;
    std::shared_ptr<Graphics::Mesh> m_roofMesh;
    std::shared_ptr<Graphics::Mesh> m_cobbleMesh;
    std::shared_ptr<Graphics::Mesh> m_rockMesh;
    std::shared_ptr<Graphics::Mesh> m_bushMesh;
    std::shared_ptr<Graphics::Mesh> m_fountainBaseMesh;
    std::shared_ptr<Graphics::Mesh> m_fountainRimTorusMesh;
    std::shared_ptr<Graphics::Mesh> m_fountainPoolMesh;
    std::shared_ptr<Graphics::Mesh> m_fountainColumnMesh;
    std::shared_ptr<Graphics::Mesh> m_fountainBowlTorusMesh;
    std::shared_ptr<Graphics::Mesh> m_fountainSpireMesh;
    std::shared_ptr<Graphics::Mesh> m_fountainFinialMesh;
    std::shared_ptr<Graphics::Mesh> m_waterDropMesh;

    float m_lightOrbitAngle{0.0f};
    float m_elapsedTime{0.0f};
    int m_renderMode{0};
    float m_complexityThreshold{0.5f};
    bool m_lightingEnabled{true};
    bool m_adaptiveEnabled{true};
    bool m_tcsEnabled{true};
    bool m_fovealMode{false};
    Tiling::TileQuality m_globalQualityCap{Tiling::TileQuality::High};
    TileWeaver::Tiling::TileManager m_tileManager;
    size_t m_renderedPixels{0};
    size_t m_nativePixels{0};
    bool m_initialized{false};

};

} // namespace Rendering
} // namespace TileWeaver

