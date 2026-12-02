#include <glm/gtc/matrix_inverse.hpp>
#include "rendering/SceneRenderer.hpp"
#include "utils/Logger.hpp"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>


namespace TileWeaver {
namespace Rendering {

// Embedded fallback Phong shaders
static const char* fallbackPhongVert = R"(#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec3 aColor;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;
out vec3 VertexColor;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat3 uNormalMatrix;

void main()
{
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    FragPos = worldPos.xyz;
    Normal = normalize(uNormalMatrix * aNormal);
    TexCoords = aTexCoords;
    VertexColor = aColor;
    gl_Position = uProjection * uView * worldPos;
}
)";

static const char* fallbackPhongFrag = R"(#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec3 VertexColor;

out vec4 FragColor;

struct Light {
    vec3 position;
    vec3 color;
    float ambientIntensity;
    float diffuseIntensity;
    float specularIntensity;
};

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

uniform vec3 uViewPos;
uniform Light uLight;
uniform Material uMaterial;
uniform vec3 uObjectColor;
uniform bool uUseVertexColor;
uniform int uRenderMode;
uniform float uTileResolutionLevel;

void main()
{
        vec3 baseColor = uUseVertexColor ? (VertexColor * uObjectColor) : uObjectColor;
    if (uRenderMode == 1) {
        // Complexity Heatmap: 0.0 = Cool Blue (Low), 0.5 = Emerald Green (Med), 1.0 = Warm Red (High)
        vec3 lowCol  = vec3(0.15, 0.45, 0.95);
        vec3 midCol  = vec3(0.18, 0.85, 0.42);
        vec3 highCol = vec3(0.96, 0.25, 0.18);
        vec3 heat = (uTileResolutionLevel < 0.5)
            ? mix(lowCol, midCol, uTileResolutionLevel * 2.0)
            : mix(midCol, highCol, (uTileResolutionLevel - 0.5) * 2.0);
        baseColor = heat;
    }
    vec3 ambient = uLight.ambientIntensity * uLight.color * uMaterial.ambient * baseColor;

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(uLight.position - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * uLight.diffuseIntensity * uLight.color * uMaterial.diffuse * baseColor;

    vec3 viewDir = normalize(uViewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), uMaterial.shininess);
    vec3 specular = spec * uLight.specularIntensity * uLight.color * uMaterial.specular;

    vec3 result = ambient + diffuse + specular;
    FragColor = vec4(result, 1.0);
}
)";

SceneRenderer::SceneRenderer() = default;

bool SceneRenderer::initialize() {
    if (m_initialized) {
        return true;
    }

    TW_LOG_INFO("Initializing SceneRenderer and Phong lighting shaders...");

    bool shaderLoaded = m_phongShader.loadFromFile("shaders/phong.vert", "shaders/phong.frag");
    if (!shaderLoaded) {
        TW_LOG_WARN("Could not load Phong shaders from file path; compiling embedded fallback shaders...");
        shaderLoaded = m_phongShader.loadFromSource(fallbackPhongVert, fallbackPhongFrag);
    }

    if (!shaderLoaded) {
        TW_LOG_ERROR("Failed to compile and link Phong lighting shaders.");
        return false;
    }

    setupSceneGeometries();
    m_light.animate = false;
    rebuildTiles();

    m_initialized = true;
    TW_LOG_INFO("SceneRenderer initialized successfully with " << m_objects.size() << " 3D objects.");
    return true;
}

void SceneRenderer::setupSceneGeometries() {
    // 1. Generate shared mesh primitives
    m_planeMesh = Graphics::GeometryGenerator::createPlane(36.0f, 36.0f, 24);
    m_cubeMesh = Graphics::GeometryGenerator::createCube(1.0f);

    // Spheres with 4 tiers of geometric complexity:
    // Low: 8 rings, 10 sectors (~90 verts, 160 tris)
    m_sphereLowMesh = Graphics::GeometryGenerator::createSphere(1.0f, 8, 10);
    // Mid: 18 rings, 24 sectors (~475 verts, 864 tris)
    m_sphereMidMesh = Graphics::GeometryGenerator::createSphere(1.0f, 18, 24);
    // High: 36 rings, 48 sectors (~1770 verts, 3456 tris)
    m_sphereHighMesh = Graphics::GeometryGenerator::createSphere(1.0f, 36, 48);
    // Ultra: 64 rings, 80 sectors (~5265 verts, 10240 tris)
    m_sphereUltraMesh = Graphics::GeometryGenerator::createSphere(1.0f, 64, 80);

    m_objects.clear();

    // 2. Ground Plane
    {
        RenderObject ground;
        ground.name = "Ground Plane";
        ground.type = "Plane";
        ground.mesh = m_planeMesh;
        ground.position = glm::vec3(0.0f, 0.0f, 0.0f);
        ground.scale = glm::vec3(1.0f);
        ground.color = glm::vec3(1.0f);
        ground.material.ambient = glm::vec3(0.8f);
        ground.material.diffuse = glm::vec3(0.7f);
        ground.material.specular = glm::vec3(0.2f);
        ground.material.shininess = 8.0f;
        ground.useVertexColor = true;
        ground.complexity = MeshComplexity::Medium;
        m_objects.push_back(ground);
    }

    // 3. Spheres with different geometric complexities and depths
    {
        // Low-Poly Sphere (Faceted, Red)
        RenderObject sLow;
        sLow.name = "Sphere (Low-Poly)";
        sLow.type = "Sphere";
        sLow.mesh = m_sphereLowMesh;
        sLow.position = glm::vec3(-5.0f, 1.2f, -3.0f);
        sLow.scale = glm::vec3(1.2f);
        sLow.color = glm::vec3(0.95f, 0.30f, 0.25f);
        sLow.material.specular = glm::vec3(0.5f);
        sLow.material.shininess = 16.0f;
        sLow.complexity = MeshComplexity::Low;
        m_objects.push_back(sLow);

        // Medium-Poly Sphere (Green)
        RenderObject sMid;
        sMid.name = "Sphere (Mid-Poly)";
        sMid.type = "Sphere";
        sMid.mesh = m_sphereMidMesh;
        sMid.position = glm::vec3(-1.8f, 1.0f, 1.5f);
        sMid.scale = glm::vec3(1.0f);
        sMid.color = glm::vec3(0.25f, 0.85f, 0.45f);
        sMid.material.specular = glm::vec3(0.7f);
        sMid.material.shininess = 32.0f;
        sMid.complexity = MeshComplexity::Medium;
        m_objects.push_back(sMid);

        // High-Poly Sphere (Smooth Blue)
        RenderObject sHigh;
        sHigh.name = "Sphere (High-Poly)";
        sHigh.type = "Sphere";
        sHigh.mesh = m_sphereHighMesh;
        sHigh.position = glm::vec3(2.5f, 1.5f, -4.5f);
        sHigh.scale = glm::vec3(1.5f);
        sHigh.color = glm::vec3(0.25f, 0.55f, 0.95f);
        sHigh.material.specular = glm::vec3(0.9f);
        sHigh.material.shininess = 64.0f;
        sHigh.complexity = MeshComplexity::High;
        m_objects.push_back(sHigh);

        // Ultra-Poly Sphere (Dense Gold)
        RenderObject sUltra;
        sUltra.name = "Sphere (Ultra-Poly)";
        sUltra.type = "Sphere";
        sUltra.mesh = m_sphereUltraMesh;
        sUltra.position = glm::vec3(5.5f, 1.2f, 0.5f);
        sUltra.scale = glm::vec3(1.2f);
        sUltra.color = glm::vec3(0.95f, 0.80f, 0.22f);
        sUltra.material.specular = glm::vec3(1.0f);
        sUltra.material.shininess = 128.0f;
        sUltra.complexity = MeshComplexity::Ultra;
        m_objects.push_back(sUltra);
    }

    // 4. Cubes arranged at different positions, heights, and depths
    {
        // Central Pedestal Cube
        RenderObject c1;
        c1.name = "Center Pedestal Cube";
        c1.type = "Cube";
        c1.mesh = m_cubeMesh;
        c1.position = glm::vec3(0.0f, 0.75f, -1.0f);
        c1.scale = glm::vec3(1.5f, 1.5f, 1.5f);
        c1.color = glm::vec3(1.0f);
        c1.useVertexColor = true;
        c1.complexity = MeshComplexity::Low;
        m_objects.push_back(c1);

        // Floating Spinning Cube
        RenderObject c2;
        c2.name = "Floating Spinning Cube";
        c2.type = "Cube";
        c2.mesh = m_cubeMesh;
        c2.position = glm::vec3(-3.2f, 3.5f, -1.5f);
        c2.scale = glm::vec3(1.2f);
        c2.color = glm::vec3(0.95f, 0.45f, 0.85f);
        c2.autoRotate = false;
        c2.rotationSpeed = 45.0f;
        c2.complexity = MeshComplexity::Low;
        m_objects.push_back(c2);

        // Tall Deep Pillar Cube
        RenderObject c3;
        c3.name = "Distant Monolith Cube";
        c3.type = "Cube";
        c3.mesh = m_cubeMesh;
        c3.position = glm::vec3(4.0f, 3.0f, -8.5f);
        c3.scale = glm::vec3(1.5f, 6.0f, 1.5f);
        c3.color = glm::vec3(0.35f, 0.40f, 0.50f);
        c3.material.shininess = 16.0f;
        c3.complexity = MeshComplexity::Low;
        m_objects.push_back(c3);

        // Foreground Small Cube
        RenderObject c4;
        c4.name = "Foreground Companion Cube";
        c4.type = "Cube";
        c4.mesh = m_cubeMesh;
        c4.position = glm::vec3(0.5f, 0.45f, 3.2f);
        c4.scale = glm::vec3(0.9f);
        c4.rotation = glm::vec3(0.0f, 25.0f, 0.0f);
        c4.color = glm::vec3(0.85f, 0.50f, 0.20f);
        c4.complexity = MeshComplexity::Low;
        m_objects.push_back(c4);

        // Far Left Deep Cube
        RenderObject c5;
        c5.name = "Far Left Block";
        c5.type = "Cube";
        c5.mesh = m_cubeMesh;
        c5.position = glm::vec3(-7.5f, 1.0f, -7.0f);
        c5.scale = glm::vec3(2.0f);
        c5.color = glm::vec3(0.30f, 0.75f, 0.70f);
        c5.complexity = MeshComplexity::Low;
        m_objects.push_back(c5);
    }
}

void SceneRenderer::update(float deltaTime) {
    // 1. Orbit light source if animation enabled
    if (m_light.animate) {
        m_lightOrbitAngle += m_light.orbitSpeed * deltaTime;
        if (m_lightOrbitAngle > 6.2831853f) {
            m_lightOrbitAngle -= 6.2831853f;
        }
        float radius = 9.0f;
        m_light.position.x = std::cos(m_lightOrbitAngle) * radius;
        m_light.position.z = std::sin(m_lightOrbitAngle) * radius;
        m_light.position.y = 7.5f + std::sin(m_lightOrbitAngle * 2.0f) * 1.5f;
    }

    // 2. Animate objects configured with autoRotate
    for (auto& obj : m_objects) {
        if (obj.autoRotate) {
            obj.rotation.y += obj.rotationSpeed * deltaTime;
            obj.rotation.x += obj.rotationSpeed * 0.5f * deltaTime;
            if (obj.rotation.y > 360.0f) obj.rotation.y -= 360.0f;
            if (obj.rotation.x > 360.0f) obj.rotation.x -= 360.0f;
        }
    }
}

// Adaptive tiling methods

void SceneRenderer::rebuildTiles() {
    if (!m_dynamicBudgetEnabled) {
        m_effectiveThreshold = m_complexityThreshold;
        m_tileManager.rebuildTiles(m_effectiveThreshold);
        return;
    }

    // Binary search for lowest threshold whose total triangles fit within m_triangleBudget
    float low = 0.05f;
    float high = 1.60f;
    float bestThreshold = high;
    for (int iter = 0; iter < 10; ++iter) {
        float mid = 0.5f * (low + high);
        m_tileManager.rebuildTiles(mid);
        if (getTotalTileTriangles() <= static_cast<size_t>(m_triangleBudget)) {
            bestThreshold = mid;
            high = mid; // try higher detail (lower threshold)
        } else {
            low = mid;  // reduce detail (raise threshold)
        }
    }
    m_effectiveThreshold = bestThreshold;
    m_tileManager.rebuildTiles(m_effectiveThreshold);
}

size_t SceneRenderer::getActiveTileCount() const {
    // Count tiles that have a valid mesh (i.e., were generated)
    size_t count = 0;
    for (const auto& tile : m_tileManager.getTiles()) {
        if (tile.mesh) ++count;
    }
    return count;
}

size_t SceneRenderer::getTotalTileTriangles() const {
    size_t total = 0;
    for (const auto& tile : m_tileManager.getTiles()) {
        if (tile.mesh) {
            total += tile.mesh->getTriangleCount();
        }
    }
    return total;
}

// Existing renderScene implementation extended to draw adaptive tiles
void SceneRenderer::renderScene(const Graphics::Camera& camera, float aspectRatio) {
    if (!m_initialized) return;


    m_phongShader.use();

    // Set View and Projection matrices
    glm::mat4 view = camera.getViewMatrix();
    glm::mat4 projection = camera.getProjectionMatrix(aspectRatio);
    m_phongShader.setMat4("uView", view);
    m_phongShader.setMat4("uProjection", projection);
    m_phongShader.setVec3("uViewPos", camera.getPosition());

    // Set Light properties
    m_phongShader.setVec3("uLight.position", m_light.position);
    m_phongShader.setVec3("uLight.color", m_light.color);
    m_phongShader.setFloat("uLight.ambientIntensity", m_light.ambientIntensity);
    m_phongShader.setFloat("uLight.diffuseIntensity", m_light.diffuseIntensity);
    m_phongShader.setFloat("uLight.specularIntensity", m_light.specularIntensity);

    // Reset adaptive uniforms for static scene objects (skip base Ground Plane when adaptive tiles are active)
    m_phongShader.setInt("uRenderMode", 0);
    m_phongShader.setFloat("uTileResolutionLevel", 0.0f);

    const bool hasAdaptiveTiles = !m_tileManager.getTiles().empty();
    for (const auto& obj : m_objects) {
        if (!obj.mesh) continue;
        if (hasAdaptiveTiles && obj.type == "Plane") continue;

        glm::mat4 model = obj.getModelMatrix();
        glm::mat3 normalMatrix = glm::inverseTranspose(glm::mat3(model));
        m_phongShader.setMat4("uModel", model);
        m_phongShader.setMat3("uNormalMatrix", normalMatrix);
        m_phongShader.setVec3("uMaterial.ambient", obj.material.ambient);
        m_phongShader.setVec3("uMaterial.diffuse", obj.material.diffuse);
        m_phongShader.setVec3("uMaterial.specular", obj.material.specular);
        m_phongShader.setFloat("uMaterial.shininess", obj.material.shininess);
        m_phongShader.setVec3("uObjectColor", obj.color);
        m_phongShader.setBool("uUseVertexColor", obj.useVertexColor);
        obj.mesh->draw();
    }

    // Draw adaptive tiles on the XZ terrain plane ([-18, +18] x [-18, +18])
        const float worldSpan = 36.0f;
    const glm::mat4 viewProj = projection * view;
    m_visibleTileCount = 0;

    auto isTileInFrustum = [&](float cx, float cz, float halfW, float halfD) -> bool {
        // Test 8 corners of the tile's 3D world AABB against the clip frustum
        const float minY = -2.5f;
        const float maxY = 2.5f;
        int outLeft = 0, outRight = 0, outBottom = 0, outTop = 0, outNear = 0, outFar = 0;
        for (int iy = 0; iy < 2; ++iy) {
            float py = (iy == 0) ? minY : maxY;
            for (int iz = -1; iz <= 1; iz += 2) {
                float pz = cz + iz * halfD;
                for (int ix = -1; ix <= 1; ix += 2) {
                    float px = cx + ix * halfW;
                    glm::vec4 clip = viewProj * glm::vec4(px, py, pz, 1.0f);
                    if (clip.x < -clip.w) outLeft++;
                    if (clip.x >  clip.w) outRight++;
                    if (clip.y < -clip.w) outBottom++;
                    if (clip.y >  clip.w) outTop++;
                    if (clip.z < -clip.w) outNear++;
                    if (clip.z >  clip.w) outFar++;
                }
            }
        }
        return !(outLeft == 8 || outRight == 8 || outBottom == 8 || outTop == 8 || outNear == 8 || outFar == 8);
    };

    for (const auto& tile : m_tileManager.getTiles()) {
        if (!tile.mesh) continue;
        float worldX = (0.5f * (tile.normalized.x + tile.normalized.y) - 0.5f) * worldSpan;
                float worldZ = (0.5f * (tile.normalized.z + tile.normalized.w) - 0.5f) * worldSpan;
        float halfW = 0.5f * (tile.normalized.y - tile.normalized.x) * worldSpan;
        float halfD = 0.5f * (tile.normalized.w - tile.normalized.z) * worldSpan;

        if (m_frustumCullingEnabled && !isTileInFrustum(worldX, worldZ, halfW, halfD)) {
            continue;
        }
        ++m_visibleTileCount;

        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(worldX, 0.0f, worldZ));
        glm::mat3 normalMatrix = glm::inverseTranspose(glm::mat3(model));
        m_phongShader.setMat4("uModel", model);
        m_phongShader.setMat3("uNormalMatrix", normalMatrix);
        m_phongShader.setInt("uRenderMode", m_renderMode);
        m_phongShader.setFloat("uTileResolutionLevel", tile.resolutionLevel);
        m_phongShader.setVec3("uMaterial.ambient", glm::vec3(0.65f));
        m_phongShader.setVec3("uMaterial.diffuse", glm::vec3(0.75f));
        m_phongShader.setVec3("uMaterial.specular", glm::vec3(0.15f));
        m_phongShader.setFloat("uMaterial.shininess", 8.0f);
        m_phongShader.setVec3("uObjectColor", glm::vec3(0.78f, 0.80f, 0.84f));
        m_phongShader.setBool("uUseVertexColor", true);
        tile.mesh->draw();

        // If Render Mode == 2 (Lit + Wireframe Overlay), draw crisp wireframe edges on top
        if (m_renderMode == 2) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            glEnable(GL_POLYGON_OFFSET_LINE);
            glPolygonOffset(-1.0f, -1.0f);
            m_phongShader.setInt("uRenderMode", 0);
            m_phongShader.setVec3("uObjectColor", glm::vec3(0.08f, 0.12f, 0.18f));
            tile.mesh->draw();
            glDisable(GL_POLYGON_OFFSET_LINE);
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }
    }
    m_phongShader.unbind();
}



void SceneRenderer::beginFrame() {
    // Handled in main loop
}

void SceneRenderer::render() {
    // Handled via renderScene with camera
}

void SceneRenderer::endFrame() {
    // Handled in main loop
}

void SceneRenderer::shutdown() {
    m_objects.clear();
    m_planeMesh.reset();
    m_cubeMesh.reset();
    m_sphereLowMesh.reset();
    m_sphereMidMesh.reset();
    m_sphereHighMesh.reset();
    m_sphereUltraMesh.reset();
    m_initialized = false;
}

SceneStatistics SceneRenderer::getStatistics() const {
    SceneStatistics stats{};
    stats.totalObjects = m_objects.size();

    for (const auto& obj : m_objects) {
        if (!obj.mesh) continue;

        stats.totalVertices += obj.mesh->getVertexCount();
        stats.totalTriangles += obj.mesh->getTriangleCount();

        switch (obj.complexity) {
            case MeshComplexity::Low:    stats.lowPolyObjects++; break;
            case MeshComplexity::Medium: stats.midPolyObjects++; break;
            case MeshComplexity::High:   stats.highPolyObjects++; break;
            case MeshComplexity::Ultra:  stats.ultraPolyObjects++; break;
        }
    }
    return stats;
}

} // namespace Rendering
} // namespace TileWeaver



