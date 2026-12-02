#include "rendering/SceneRenderer.hpp"
#include "utils/Logger.hpp"

#include <cmath>
#include <glm/gtc/matrix_inverse.hpp>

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

void main()
{
    vec3 baseColor = uUseVertexColor ? (VertexColor * uObjectColor) : uObjectColor;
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
        c2.autoRotate = true;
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

    // New visual polish uniforms (hard‑coded defaults)
    m_phongShader.setVec3("uSkyColor", glm::vec3(0.6f, 0.8f, 1.0f));        // warm sky
    m_phongShader.setVec3("uGroundColor", glm::vec3(0.25f, 0.25f, 0.30f)); // cool ground bounce
    m_phongShader.setVec3("uRimColor", glm::vec3(0.9f, 0.7f, 0.5f));       // subtle warm rim
    m_phongShader.setFloat("uRimPower", 2.5f);
    m_phongShader.setVec3("uFogColor", glm::vec3(0.9f, 0.95f, 1.0f));
    m_phongShader.setFloat("uFogDensity", 0.02f);

    // Draw all objects
    for (const auto& obj : m_objects) {
        if (!obj.mesh) continue;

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

        // Adaptive tile rendering
        m_phongShader.setInt("uRenderMode", m_renderMode);
        for (const auto &tile : m_tileManager.getTiles()) {
            m_phongShader.setFloat("uTileResolutionLevel", tile.resolutionLevel);
            // Model matrix for tile plane
            glm::mat4 tileModel = glm::mat4(1.0f);
            tileModel = glm::translate(tileModel, glm::vec3(tile.center.x, 0.0f, tile.center.y));
            tileModel = glm::scale(tileModel, glm::vec3(static_cast<float>(tile.width), 1.0f, static_cast<float>(tile.height)));
            glm::mat3 tileNormal = glm::inverseTranspose(glm::mat3(tileModel));
            m_phongShader.setMat4("uModel", tileModel);
            m_phongShader.setMat3("uNormalMatrix", tileNormal);
            // Simple material for tiles
            m_phongShader.setVec3("uMaterial.ambient", glm::vec3(0.5f));
            m_phongShader.setVec3("uMaterial.diffuse", glm::vec3(0.5f));
            m_phongShader.setVec3("uMaterial.specular", glm::vec3(0.2f));
            m_phongShader.setFloat("uMaterial.shininess", 8.0f);
            m_phongShader.setVec3("uObjectColor", glm::vec3(1.0f));
            m_phongShader.setBool("uUseVertexColor", false);
            if (m_planeMesh) {
                m_planeMesh->draw();
            }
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

// New methods for adaptive tiles

void SceneRenderer::rebuildTiles() {
    // Forward the rebuild to the tile manager using the current complexity threshold
    m_tileManager.rebuildTiles(m_complexityThreshold);
}

size_t SceneRenderer::getActiveTileCount() const {
    return static_cast<size_t>(m_tileManager.tileCount());
}

size_t SceneRenderer::getTotalTileTriangles() const {
    size_t total = 0;
    for (const auto &tile : m_tileManager.getTiles()) {
        int subdivisions = 2;
        if (tile.resolutionLevel < 0.33f) {
            subdivisions = 2;
        } else if (tile.resolutionLevel < 0.66f) {
            subdivisions = 8;
        } else {
            subdivisions = 24;
        }
        total += static_cast<size_t>(subdivisions * subdivisions * 2);
    }
    return total;
}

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
