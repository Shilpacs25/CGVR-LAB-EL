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
uniform float uTime;
uniform bool uIsWater;

void main()
{
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vec3 localNormal = aNormal;
    if (uIsWater) {
        float wave1 = sin(worldPos.x * 0.8 + uTime * 2.2) * 0.04;
        float wave2 = cos(worldPos.z * 0.9 - uTime * 1.7) * 0.035;
        worldPos.y += wave1 + wave2;
        float dwdx = cos(worldPos.x * 0.8 + uTime * 2.2) * 0.8 * 0.04;
        float dwdz = -sin(worldPos.z * 0.9 - uTime * 1.7) * 0.9 * 0.035;
        localNormal = normalize(vec3(-dwdx, 1.0, -dwdz));
    }
    FragPos = worldPos.xyz;
    Normal = normalize(uIsWater ? localNormal : (uNormalMatrix * localNormal));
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
uniform bool uIsSky;
uniform bool uIsWater;

void main()
{
    vec3 baseColor = uUseVertexColor ? (VertexColor * uObjectColor) : uObjectColor;
    if (uRenderMode == 1) {
        vec3 low  = vec3(0.0, 1.0, 0.0);
        vec3 mid  = vec3(1.0, 1.0, 0.0);
        vec3 high = vec3(1.0, 0.0, 0.0);
        float t = clamp(uTileResolutionLevel, 0.0, 1.0);
        baseColor = (t < 0.5) ? mix(low, mid, t * 2.0) : mix(mid, high, (t - 0.5) * 2.0);
    }
    if (uIsSky) {
        FragColor = vec4(baseColor, 1.0);
        return;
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
    FragColor = vec4(result, uIsWater ? 0.88 : 1.0);
}
)";

static const char* compositeVert = R"(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

void main()
{
    TexCoord = aTexCoord;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

static const char* compositeFrag = R"(#version 330 core
in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D uTileTexture;

void main()
{
    FragColor = texture(uTileTexture, TexCoord);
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

    if (!m_compositeShader.loadFromSource(compositeVert, compositeFrag)) {
        TW_LOG_ERROR("Failed to compile and link tile composite shader.");
        return false;
    }
    initCompositeQuad();

    setupSceneGeometries();

    m_initialized = true;
    TW_LOG_INFO("SceneRenderer initialized successfully with " << m_objects.size() << " 3D objects.");
    return true;
}

void SceneRenderer::setupSceneGeometries() {
    // 1. Generate shared procedural mesh primitives for Lakeside Village
    m_skyDomeMesh   = Graphics::GeometryGenerator::createSkyDome(95.0f, 16, 24);
    m_terrainMesh   = Graphics::GeometryGenerator::createTerrain(120.0f, 120.0f, 96);
    m_lakeMesh      = Graphics::GeometryGenerator::createFlatPlane(26.0f, 32.0f, 32, glm::vec3(0.14f, 0.46f, 0.74f));
    m_cloudMesh     = Graphics::GeometryGenerator::createSphere(1.0f, 6, 8);
    m_cubeMesh      = Graphics::GeometryGenerator::createCube(1.0f);
    m_trunkMesh     = Graphics::GeometryGenerator::createCylinder(0.22f, 0.14f, 1.6f, 10, 1, glm::vec3(0.42f, 0.27f, 0.14f));
    m_pineConeMesh  = Graphics::GeometryGenerator::createCone(1.0f, 1.8f, 14, glm::vec3(0.14f, 0.44f, 0.18f));
    m_roofMesh      = Graphics::GeometryGenerator::createCone(1.0f, 1.0f, 4, glm::vec3(0.65f, 0.24f, 0.18f));
    m_cobbleMesh    = Graphics::GeometryGenerator::createCylinder(0.42f, 0.40f, 0.08f, 8, 1, glm::vec3(0.55f, 0.54f, 0.52f));
    m_rockMesh      = Graphics::GeometryGenerator::createSphere(1.0f, 7, 9);
    m_bushMesh      = Graphics::GeometryGenerator::createSphere(1.0f, 10, 12);

    // Ultra-high complexity central stone fountain meshes
    m_fountainBaseMesh      = Graphics::GeometryGenerator::createCylinder(2.6f, 2.5f, 0.45f, 48, 2, glm::vec3(0.70f, 0.69f, 0.66f));
    m_fountainRimTorusMesh  = Graphics::GeometryGenerator::createTorus(2.45f, 0.22f, 64, 32, glm::vec3(0.76f, 0.75f, 0.72f));
    m_fountainPoolMesh      = Graphics::GeometryGenerator::createCylinder(2.25f, 2.25f, 0.08f, 48, 1, glm::vec3(0.20f, 0.58f, 0.85f));
    m_fountainColumnMesh    = Graphics::GeometryGenerator::createCylinder(0.58f, 0.42f, 1.45f, 40, 2, glm::vec3(0.72f, 0.71f, 0.68f));
    m_fountainBowlTorusMesh = Graphics::GeometryGenerator::createTorus(1.15f, 0.16f, 64, 28, glm::vec3(0.78f, 0.77f, 0.74f));
    m_fountainSpireMesh     = Graphics::GeometryGenerator::createCone(0.42f, 1.15f, 36, glm::vec3(0.74f, 0.73f, 0.70f));
    m_fountainFinialMesh    = Graphics::GeometryGenerator::createSphere(0.30f, 48, 64);
    m_waterDropMesh         = Graphics::GeometryGenerator::createSphere(0.10f, 14, 18);

    m_objects.clear();

    // 2. Sky Dome (Very Low Complexity)
    {
        RenderObject sky;
        sky.name = "Sky Dome";
        sky.type = "Sky";
        sky.mesh = m_skyDomeMesh;
        sky.position = glm::vec3(0.0f, 0.0f, 0.0f);
        sky.useVertexColor = true;
        sky.isSky = true;
        sky.complexity = MeshComplexity::Low;
        m_objects.push_back(sky);
    }

    // 3. Distant Clouds (Very Low Complexity)
    {
        const glm::vec3 cloudPositions[] = {
            {-24.0f, 22.0f, -42.0f}, {-10.0f, 25.0f, -48.0f}, {6.0f, 23.0f, -45.0f},
            {22.0f, 26.0f, -40.0f},  {-32.0f, 20.0f, -30.0f}, {30.0f, 21.0f, -32.0f}
        };
        for (int i = 0; i < 6; ++i) {
            RenderObject cloud;
            cloud.name = "Cloud " + std::to_string(i + 1);
            cloud.type = "Cloud";
            cloud.mesh = m_cloudMesh;
            cloud.position = cloudPositions[i];
            cloud.scale = glm::vec3(4.5f + (i % 3) * 1.2f, 1.3f, 2.5f);
            cloud.color = glm::vec3(0.96f, 0.97f, 0.99f);
            cloud.material.ambient = glm::vec3(1.0f);
            cloud.material.diffuse = glm::vec3(0.8f);
            cloud.material.specular = glm::vec3(0.0f);
            cloud.isSky = true;
            cloud.complexity = MeshComplexity::Low;
            m_objects.push_back(cloud);
        }
    }

    // 4. Lakeside Terrain & Distant Hills (Low Complexity)
    {
        RenderObject terrain;
        terrain.name = "Village Terrain & Hills";
        terrain.type = "Terrain";
        terrain.mesh = m_terrainMesh;
        terrain.position = glm::vec3(0.0f, 0.0f, 0.0f);
        terrain.useVertexColor = true;
        terrain.material.ambient = glm::vec3(0.85f);
        terrain.material.diffuse = glm::vec3(0.80f);
        terrain.material.specular = glm::vec3(0.08f);
        terrain.material.shininess = 8.0f;
        terrain.complexity = MeshComplexity::Low;
        m_objects.push_back(terrain);
    }

    // 5. Animated Lake Surface (Low Complexity)
    {
        RenderObject lake;
        lake.name = "Animated Lake";
        lake.type = "Water";
        lake.mesh = m_lakeMesh;
        lake.position = glm::vec3(-17.0f, -0.18f, 2.0f);
        lake.useVertexColor = true;
        lake.isWater = true;
        lake.material.ambient = glm::vec3(0.6f);
        lake.material.diffuse = glm::vec3(0.75f);
        lake.material.specular = glm::vec3(0.95f);
        lake.material.shininess = 96.0f;
        lake.complexity = MeshComplexity::Low;
        m_objects.push_back(lake);
    }

    // 6. Central Stone Fountain (Ultra-High Complexity) at Plaza (0, 0, 0)
    {
        RenderObject base;
        base.name = "Fountain Base";
        base.type = "Fountain";
        base.mesh = m_fountainBaseMesh;
        base.position = glm::vec3(0.0f, 0.22f, 0.0f);
        base.useVertexColor = true;
        base.material.specular = glm::vec3(0.35f);
        base.material.shininess = 24.0f;
        base.complexity = MeshComplexity::High;
        m_objects.push_back(base);

        RenderObject rim;
        rim.name = "Fountain Ornate Rim";
        rim.type = "Fountain";
        rim.mesh = m_fountainRimTorusMesh;
        rim.position = glm::vec3(0.0f, 0.45f, 0.0f);
        rim.useVertexColor = true;
        rim.material.specular = glm::vec3(0.45f);
        rim.material.shininess = 32.0f;
        rim.complexity = MeshComplexity::Ultra;
        m_objects.push_back(rim);

        RenderObject pool;
        pool.name = "Fountain Water Pool";
        pool.type = "Water";
        pool.mesh = m_fountainPoolMesh;
        pool.position = glm::vec3(0.0f, 0.40f, 0.0f);
        pool.useVertexColor = true;
        pool.isWater = true;
        pool.material.specular = glm::vec3(0.9f);
        pool.material.shininess = 96.0f;
        pool.complexity = MeshComplexity::Medium;
        m_objects.push_back(pool);

        RenderObject col;
        col.name = "Fountain Pedestal";
        col.type = "Fountain";
        col.mesh = m_fountainColumnMesh;
        col.position = glm::vec3(0.0f, 0.95f, 0.0f);
        col.useVertexColor = true;
        col.complexity = MeshComplexity::High;
        m_objects.push_back(col);

        RenderObject bowl;
        bowl.name = "Fountain Upper Bowl";
        bowl.type = "Fountain";
        bowl.mesh = m_fountainBowlTorusMesh;
        bowl.position = glm::vec3(0.0f, 1.55f, 0.0f);
        bowl.useVertexColor = true;
        bowl.complexity = MeshComplexity::Ultra;
        m_objects.push_back(bowl);

        RenderObject spire;
        spire.name = "Fountain Spire";
        spire.type = "Fountain";
        spire.mesh = m_fountainSpireMesh;
        spire.position = glm::vec3(0.0f, 2.25f, 0.0f);
        spire.useVertexColor = true;
        spire.complexity = MeshComplexity::High;
        m_objects.push_back(spire);

        RenderObject finial;
        finial.name = "Fountain Finial";
        finial.type = "Fountain";
        finial.mesh = m_fountainFinialMesh;
        finial.position = glm::vec3(0.0f, 2.95f, 0.0f);
        finial.color = glm::vec3(0.85f, 0.78f, 0.55f);
        finial.material.specular = glm::vec3(0.9f);
        finial.material.shininess = 64.0f;
        finial.complexity = MeshComplexity::Ultra;
        m_objects.push_back(finial);

        // 8 water jet droplets
        for (int i = 0; i < 8; ++i) {
            float ang = i * (6.2831853f / 8.0f);
            RenderObject drop;
            drop.name = "Fountain Jet " + std::to_string(i + 1);
            drop.type = "Water";
            drop.mesh = m_waterDropMesh;
            drop.position = glm::vec3(std::cos(ang) * 0.95f, 1.85f, std::sin(ang) * 0.95f);
            drop.color = glm::vec3(0.45f, 0.80f, 0.98f);
            drop.isWater = true;
            drop.complexity = MeshComplexity::High;
            m_objects.push_back(drop);
        }
    }

    // 7. Four Village Houses with Roofs (Medium Complexity)
    {
        struct HouseSpec { glm::vec3 pos; float rotY; glm::vec3 wallCol; glm::vec3 roofCol; };
        const HouseSpec houses[4] = {
            {{ 8.5f, 0.0f, -5.0f},  -15.0f, {0.90f, 0.84f, 0.72f}, {0.68f, 0.25f, 0.18f}},
            {{13.5f, 0.0f,  2.0f},  -35.0f, {0.86f, 0.80f, 0.68f}, {0.58f, 0.30f, 0.20f}},
            {{ 7.2f, 0.0f,  8.0f},   18.0f, {0.92f, 0.88f, 0.78f}, {0.72f, 0.28f, 0.20f}},
            {{-5.5f, 0.0f, -8.5f},   22.0f, {0.85f, 0.78f, 0.66f}, {0.50f, 0.32f, 0.22f}}
        };

        for (int i = 0; i < 4; ++i) {
            const auto& h = houses[i];
            float rad = glm::radians(h.rotY);

            // Cottage walls
            RenderObject body;
            body.name = "House " + std::to_string(i + 1) + " Walls";
            body.type = "House";
            body.mesh = m_cubeMesh;
            body.position = h.pos + glm::vec3(0.0f, 1.1f, 0.0f);
            body.rotation = glm::vec3(0.0f, h.rotY, 0.0f);
            body.scale = glm::vec3(3.2f, 2.2f, 2.6f);
            body.color = h.wallCol;
            body.material.specular = glm::vec3(0.15f);
            body.complexity = MeshComplexity::Medium;
            m_objects.push_back(body);

            // Pyramid roof (4-sided cone rotated 45 deg)
            RenderObject roof;
            roof.name = "House " + std::to_string(i + 1) + " Roof";
            roof.type = "Roof";
            roof.mesh = m_roofMesh;
            roof.position = h.pos + glm::vec3(0.0f, 2.95f, 0.0f);
            roof.rotation = glm::vec3(0.0f, h.rotY + 45.0f, 0.0f);
            roof.scale = glm::vec3(2.65f, 1.55f, 2.65f);
            roof.color = h.roofCol;
            roof.material.specular = glm::vec3(0.15f);
            roof.complexity = MeshComplexity::Medium;
            m_objects.push_back(roof);

            // Chimney
            RenderObject chimney;
            chimney.name = "House " + std::to_string(i + 1) + " Chimney";
            chimney.type = "House";
            chimney.mesh = m_cubeMesh;
            chimney.position = h.pos + glm::vec3(std::cos(rad) * 0.8f, 3.2f, -std::sin(rad) * 0.8f);
            chimney.rotation = glm::vec3(0.0f, h.rotY, 0.0f);
            chimney.scale = glm::vec3(0.45f, 1.2f, 0.45f);
            chimney.color = glm::vec3(0.50f, 0.30f, 0.25f);
            chimney.complexity = MeshComplexity::Low;
            m_objects.push_back(chimney);

            // Door
            RenderObject door;
            door.name = "House " + std::to_string(i + 1) + " Door";
            door.type = "House";
            door.mesh = m_cubeMesh;
            door.position = h.pos + glm::vec3(std::sin(rad) * 1.32f, 0.7f, std::cos(rad) * 1.32f);
            door.rotation = glm::vec3(0.0f, h.rotY, 0.0f);
            door.scale = glm::vec3(0.7f, 1.4f, 0.12f);
            door.color = glm::vec3(0.38f, 0.22f, 0.12f);
            door.complexity = MeshComplexity::Low;
            m_objects.push_back(door);
        }
    }

    // 8. Cobblestone Pathway & Wooden Fences (Medium Complexity)
    {
        for (int i = 0; i < 18; ++i) {
            float t = static_cast<float>(i) / 17.0f;
            float px = glm::mix(-4.5f, 10.0f, t);
            float pz = 3.2f + std::sin(t * 3.14159f) * 1.8f;
            RenderObject stone;
            stone.name = "Cobblestone " + std::to_string(i + 1);
            stone.type = "Path";
            stone.mesh = m_cobbleMesh;
            stone.position = glm::vec3(px, 0.03f, pz);
            stone.scale = glm::vec3(1.0f + (i % 3) * 0.12f, 1.0f, 0.85f);
            stone.useVertexColor = true;
            stone.complexity = MeshComplexity::Low;
            m_objects.push_back(stone);
        }

        // Wooden fence along the meadow & lakeside edge
        for (int i = 0; i < 12; ++i) {
            float fx = -4.0f + i * 1.6f;
            float fz = 11.0f;
            RenderObject post;
            post.name = "Fence Post " + std::to_string(i + 1);
            post.type = "Fence";
            post.mesh = m_cubeMesh;
            post.position = glm::vec3(fx, 0.45f, fz);
            post.scale = glm::vec3(0.16f, 0.9f, 0.16f);
            post.color = glm::vec3(0.45f, 0.30f, 0.16f);
            post.complexity = MeshComplexity::Low;
            m_objects.push_back(post);

            if (i < 11) {
                RenderObject rail;
                rail.name = "Fence Rail " + std::to_string(i + 1);
                rail.type = "Fence";
                rail.mesh = m_cubeMesh;
                rail.position = glm::vec3(fx + 0.8f, 0.62f, fz);
                rail.scale = glm::vec3(1.6f, 0.10f, 0.08f);
                rail.color = glm::vec3(0.50f, 0.34f, 0.18f);
                rail.complexity = MeshComplexity::Low;
                m_objects.push_back(rail);
            }
        }
    }

    // 9. Dense Forest (>= 60 procedurally generated trees, High Complexity)
    {
        auto hashFloat = [](int seed) -> float {
            int n = (seed * 73856093) ^ (seed * 19349663);
            n = (n << 13) ^ n;
            return 0.5f + 0.5f * static_cast<float>((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 2147483647.0f;
        };

        int treeCount = 0;
        // Zone A: Northern forest belt (48 trees)
        for (int i = 0; i < 48; ++i) {
            float rx = -26.0f + hashFloat(i * 3 + 1) * 54.0f;
            float rz = -12.0f - hashFloat(i * 3 + 2) * 20.0f;
            float s = 0.85f + hashFloat(i * 3 + 3) * 0.65f;
            float baseHeight = (rz < -20.0f) ? 1.2f : 0.15f;

            RenderObject trunk;
            trunk.name = "Tree " + std::to_string(++treeCount) + " Trunk";
            trunk.type = "Tree";
            trunk.mesh = m_trunkMesh;
            trunk.position = glm::vec3(rx, baseHeight + 0.8f * s, rz);
            trunk.scale = glm::vec3(s);
            trunk.useVertexColor = true;
            trunk.complexity = MeshComplexity::Medium;
            m_objects.push_back(trunk);

            // Lower & upper pine foliage cones
            for (int tier = 0; tier < 2; ++tier) {
                RenderObject foliage;
                foliage.name = "Tree " + std::to_string(treeCount) + " Canopy " + std::to_string(tier + 1);
                foliage.type = "Tree";
                foliage.mesh = m_pineConeMesh;
                foliage.position = glm::vec3(rx, baseHeight + (1.7f + tier * 0.95f) * s, rz);
                float tierScale = s * (1.25f - tier * 0.30f);
                foliage.scale = glm::vec3(tierScale, s * (1.15f - tier * 0.15f), tierScale);
                foliage.color = glm::vec3(0.14f + 0.04f * (i % 3), 0.42f + 0.06f * (i % 4), 0.18f);
                foliage.complexity = MeshComplexity::High;
                m_objects.push_back(foliage);
            }
        }

        // Zone B: Eastern forest grove (20 trees -> total 68 trees!)
        for (int i = 0; i < 20; ++i) {
            float rx = 18.0f + hashFloat(200 + i * 3 + 1) * 16.0f;
            float rz = -11.0f + hashFloat(200 + i * 3 + 2) * 24.0f;
            float s = 0.90f + hashFloat(200 + i * 3 + 3) * 0.55f;

            RenderObject trunk;
            trunk.name = "Tree " + std::to_string(++treeCount) + " Trunk";
            trunk.type = "Tree";
            trunk.mesh = m_trunkMesh;
            trunk.position = glm::vec3(rx, 0.8f * s, rz);
            trunk.scale = glm::vec3(s);
            trunk.useVertexColor = true;
            trunk.complexity = MeshComplexity::Medium;
            m_objects.push_back(trunk);

            for (int tier = 0; tier < 2; ++tier) {
                RenderObject foliage;
                foliage.name = "Tree " + std::to_string(treeCount) + " Canopy " + std::to_string(tier + 1);
                foliage.type = "Tree";
                foliage.mesh = m_pineConeMesh;
                foliage.position = glm::vec3(rx, (1.7f + tier * 0.95f) * s, rz);
                float tierScale = s * (1.20f - tier * 0.28f);
                foliage.scale = glm::vec3(tierScale, s * 1.1f, tierScale);
                foliage.color = glm::vec3(0.16f, 0.46f + 0.05f * (i % 3), 0.20f);
                foliage.complexity = MeshComplexity::High;
                m_objects.push_back(foliage);
            }
        }

        // 10. Forest Ground Details (Rocks & Bushes)
        for (int i = 0; i < 16; ++i) {
            float rx = -14.0f + hashFloat(400 + i * 2) * 38.0f;
            float rz = -11.0f - hashFloat(400 + i * 2 + 1) * 14.0f;
            RenderObject rock;
            rock.name = "Forest Rock " + std::to_string(i + 1);
            rock.type = "Rock";
            rock.mesh = m_rockMesh;
            rock.position = glm::vec3(rx, 0.25f, rz);
            rock.scale = glm::vec3(0.55f + 0.25f * (i % 3), 0.35f, 0.45f + 0.2f * (i % 2));
            rock.color = glm::vec3(0.48f, 0.49f, 0.50f);
            rock.complexity = MeshComplexity::Low;
            m_objects.push_back(rock);
        }

        for (int i = 0; i < 14; ++i) {
            float bx = -8.0f + hashFloat(500 + i * 2) * 28.0f;
            float bz = -9.5f - hashFloat(500 + i * 2 + 1) * 10.0f;
            RenderObject bush;
            bush.name = "Forest Bush " + std::to_string(i + 1);
            bush.type = "Bush";
            bush.mesh = m_bushMesh;
            bush.position = glm::vec3(bx, 0.35f, bz);
            bush.scale = glm::vec3(0.7f, 0.5f, 0.7f);
            bush.color = glm::vec3(0.20f, 0.52f, 0.22f);
            bush.complexity = MeshComplexity::Medium;
            m_objects.push_back(bush);
        }
    }
}

void SceneRenderer::update(float deltaTime) {
    m_elapsedTime += deltaTime;

    // 1. Orbit light source if animation enabled
    if (m_light.animate) {
        m_lightOrbitAngle += m_light.orbitSpeed * deltaTime;
        if (m_lightOrbitAngle > 6.2831853f) {
            m_lightOrbitAngle -= 6.2831853f;
        }
        float radius = 22.0f;
        m_light.position.x = std::cos(m_lightOrbitAngle) * radius;
        m_light.position.z = std::sin(m_lightOrbitAngle) * radius;
        m_light.position.y = 18.0f + std::sin(m_lightOrbitAngle * 2.0f) * 2.5f;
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

glm::mat4 SceneRenderer::computeTileCropMatrix(const Tiling::Tile& tile) {
    float ndcLeft   = 2.0f * tile.normalized.x - 1.0f;
    float ndcRight  = 2.0f * tile.normalized.y - 1.0f;
    float ndcBottom = 2.0f * tile.normalized.z - 1.0f;
    float ndcTop    = 2.0f * tile.normalized.w - 1.0f;

    float w = std::max(1e-5f, ndcRight - ndcLeft);
    float h = std::max(1e-5f, ndcTop - ndcBottom);

    glm::mat4 crop(1.0f);
    crop[0][0] = 2.0f / w;
    crop[1][1] = 2.0f / h;
    crop[3][0] = -(ndcRight + ndcLeft) / w;
    crop[3][1] = -(ndcTop + ndcBottom) / h;
    return crop;
}

void SceneRenderer::initCompositeQuad() {
    if (m_quadVao != 0) return;
    const float quadVerts[] = {
        // pos      // uv
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f
    };
    glGenVertexArrays(1, &m_quadVao);
    glGenBuffers(1, &m_quadVbo);
    glBindVertexArray(m_quadVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    glBindVertexArray(0);
}

void SceneRenderer::destroyCompositeQuad() {
    if (m_quadVbo != 0) {
        glDeleteBuffers(1, &m_quadVbo);
        m_quadVbo = 0;
    }
    if (m_quadVao != 0) {
        glDeleteVertexArrays(1, &m_quadVao);
        m_quadVao = 0;
    }
}

void SceneRenderer::ensureTileRenderTargets() {
    const auto& tiles = m_tileManager.getTiles();
    if (m_tileTargets.size() != tiles.size()) {
        destroyTileRenderTargets();
        m_tileTargets.resize(tiles.size());
    }

    for (size_t i = 0; i < tiles.size(); ++i) {
        const auto& tile = tiles[i];
        uint32_t targetW = std::max(1u, static_cast<uint32_t>(std::lround(tile.width * tile.resolutionScale)));
        uint32_t targetH = std::max(1u, static_cast<uint32_t>(std::lround(tile.height * tile.resolutionScale)));

        TileRenderTarget& rt = m_tileTargets[i];
        if (rt.fbo != 0 && rt.width == targetW && rt.height == targetH) {
            continue;
        }

        if (rt.fbo == 0) {
            glGenFramebuffers(1, &rt.fbo);
            glGenTextures(1, &rt.colorTex);
            glGenRenderbuffers(1, &rt.depthRbo);
        }

        rt.width = targetW;
        rt.height = targetH;

        glBindTexture(GL_TEXTURE_2D, rt.colorTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(targetW), static_cast<GLsizei>(targetH),
                     0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glBindRenderbuffer(GL_RENDERBUFFER, rt.depthRbo);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8,
                              static_cast<GLsizei>(targetW), static_cast<GLsizei>(targetH));

        glBindFramebuffer(GL_FRAMEBUFFER, rt.fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt.colorTex, 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rt.depthRbo);

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            TW_LOG_ERROR("Tile FBO " << i << " is incomplete!");
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
}

void SceneRenderer::destroyTileRenderTargets() {
    for (auto& rt : m_tileTargets) {
        if (rt.depthRbo != 0) glDeleteRenderbuffers(1, &rt.depthRbo);
        if (rt.colorTex != 0) glDeleteTextures(1, &rt.colorTex);
        if (rt.fbo != 0) glDeleteFramebuffers(1, &rt.fbo);
        rt = TileRenderTarget{};
    }
    m_tileTargets.clear();
}

void SceneRenderer::drawSceneObjects(const glm::mat4& view, const glm::mat4& projection,
                                     float tileResolutionLevel,
                                     const std::vector<glm::vec4>* objectScreenBounds,
                                     const glm::vec4* tileNormBounds) {
    m_phongShader.setMat4("uView", view);
    m_phongShader.setMat4("uProjection", projection);
    m_phongShader.setFloat("uTileResolutionLevel", tileResolutionLevel);
    m_phongShader.setBool("uWireframePass", false);

    auto drawAll = [&](bool wireframeOnly) {
        m_phongShader.setBool("uWireframePass", wireframeOnly);
        for (size_t idx = 0; idx < m_objects.size(); ++idx) {
            const auto& obj = m_objects[idx];
            if (!obj.mesh) continue;
            if (wireframeOnly && obj.isSky) continue;

            if (objectScreenBounds && tileNormBounds) {
                const glm::vec4& b = (*objectScreenBounds)[idx]; // minU, maxU, minV, maxV
                if (b.y < 0.0f) continue; // Frustum-culled
                if (b.y < tileNormBounds->x || b.x > tileNormBounds->y ||
                    b.w < tileNormBounds->z || b.z > tileNormBounds->w) {
                    continue; // Does not overlap this tile
                }
            }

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
            m_phongShader.setBool("uIsSky", obj.isSky);
            m_phongShader.setBool("uIsWater", obj.isWater);

            obj.mesh->draw();
        }
    };

    drawAll(false);

    if (m_renderMode == 2) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(-1.0f, -1.0f);
        drawAll(true);
        glDisable(GL_POLYGON_OFFSET_LINE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

void SceneRenderer::renderScene(const Graphics::Camera& camera, float aspectRatio) {
    if (!m_initialized) return;

    // Set View and Projection matrices
    glm::mat4 view = camera.getViewMatrix();
    glm::mat4 projection = camera.getProjectionMatrix(aspectRatio);

    // Update per-tile complexity scoring and Temporal Complexity Smoothing (TCS)
    std::vector<Tiling::ComplexityObjectInput> complexityInputs;
    complexityInputs.reserve(m_objects.size());
    for (const auto& obj : m_objects) {
        if (!obj.mesh) continue;
        Tiling::ComplexityObjectInput inp;
        inp.model = obj.getModelMatrix();
        inp.boundsMin = obj.mesh->getBoundsMin();
        inp.boundsMax = obj.mesh->getBoundsMax();
        inp.triangleCount = obj.mesh->getTriangleCount();
        inp.isSky = obj.isSky;
        if (obj.type == "Terrain" || obj.type == "Water") {
            inp.complexityWeight = 0.15f;
        } else if (obj.type == "Fountain") {
            inp.complexityWeight = 1.50f;
        } else {
            inp.complexityWeight = 1.0f;
        }
        complexityInputs.push_back(inp);
    }
    m_tileManager.updateComplexityAndQuality(complexityInputs, view, projection,
                                             m_tcsEnabled, m_fovealMode, m_globalQualityCap);

    const auto& gridCfg = m_tileManager.getConfig();
    m_nativePixels = static_cast<size_t>(gridCfg.viewportWidth) * static_cast<size_t>(gridCfg.viewportHeight);

    m_phongShader.use();
    m_phongShader.setVec3("uViewPos", camera.getPosition());
    m_phongShader.setVec3("uLight.position", m_light.position);
    m_phongShader.setVec3("uLight.color", m_light.color);
    m_phongShader.setFloat("uLight.ambientIntensity", m_lightingEnabled ? m_light.ambientIntensity : 1.0f);
    m_phongShader.setFloat("uLight.diffuseIntensity", m_lightingEnabled ? m_light.diffuseIntensity : 0.0f);
    m_phongShader.setFloat("uLight.specularIntensity", m_lightingEnabled ? m_light.specularIntensity : 0.0f);

    m_phongShader.setVec3("uSkyColor", glm::vec3(0.70f, 0.85f, 1.0f));
    m_phongShader.setVec3("uGroundColor", glm::vec3(0.28f, 0.32f, 0.25f));
    m_phongShader.setVec3("uRimColor", glm::vec3(0.95f, 0.85f, 0.65f));
    m_phongShader.setFloat("uRimPower", 3.0f);
    m_phongShader.setVec3("uFogColor", glm::vec3(0.76f, 0.86f, 0.96f));
    m_phongShader.setFloat("uFogDensity", 0.012f);
    m_phongShader.setInt("uRenderMode", m_renderMode);
    m_phongShader.setFloat("uTime", m_elapsedTime);

    const auto& tiles = m_tileManager.getTiles();
    if (!m_adaptiveEnabled || tiles.empty()) {
        // Uniform High-Resolution single-pass rendering
        drawSceneObjects(view, projection, 1.0f);
        m_renderedPixels = m_nativePixels;
        m_phongShader.unbind();
        return;
    }

    // Adaptive Multi-Resolution Per-Tile FBO Rendering
    ensureTileRenderTargets();

    // Precompute screen-space AABB [minU, maxU, minV, maxV] per object for per-tile culling
    const glm::mat4 vp = projection * view;
    std::vector<glm::vec4> objScreenBounds(m_objects.size(), glm::vec4(0.0f, 1.0f, 0.0f, 1.0f));
    for (size_t oi = 0; oi < m_objects.size(); ++oi) {
        const auto& obj = m_objects[oi];
        if (!obj.mesh || obj.isSky) continue;

        const glm::vec3& bMin = obj.mesh->getBoundsMin();
        const glm::vec3& bMax = obj.mesh->getBoundsMax();
        const glm::vec3 corners[8] = {
            {bMin.x, bMin.y, bMin.z}, {bMax.x, bMin.y, bMin.z},
            {bMin.x, bMax.y, bMin.z}, {bMax.x, bMax.y, bMin.z},
            {bMin.x, bMin.y, bMax.z}, {bMax.x, bMin.y, bMax.z},
            {bMin.x, bMax.y, bMax.z}, {bMax.x, bMax.y, bMax.z}
        };
        const glm::mat4 mvp = vp * obj.getModelMatrix();
        int behind = 0, outL = 0, outR = 0, outB = 0, outT = 0, outF = 0;
        float minU = 1.0f, maxU = 0.0f, minV = 1.0f, maxV = 0.0f;
        for (int c = 0; c < 8; ++c) {
            glm::vec4 clip = mvp * glm::vec4(corners[c], 1.0f);
            if (clip.w <= 0.001f) { behind++; continue; }
            if (clip.x < -clip.w) outL++;
            if (clip.x >  clip.w) outR++;
            if (clip.y < -clip.w) outB++;
            if (clip.y >  clip.w) outT++;
            if (clip.z >  clip.w) outF++;
            float u = (glm::clamp(clip.x / clip.w, -1.0f, 1.0f) + 1.0f) * 0.5f;
            float v = (glm::clamp(clip.y / clip.w, -1.0f, 1.0f) + 1.0f) * 0.5f;
            minU = std::min(minU, u); maxU = std::max(maxU, u);
            minV = std::min(minV, v); maxV = std::max(maxV, v);
        }
        if (behind == 8 || outL == 8 || outR == 8 || outB == 8 || outT == 8 || outF == 8) {
            objScreenBounds[oi] = glm::vec4(-1.0f, -1.0f, -1.0f, -1.0f); // Culled
        } else if (behind > 0) {
            objScreenBounds[oi] = glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);
        } else {
            objScreenBounds[oi] = glm::vec4(minU, maxU, minV, maxV);
        }
    }

    size_t totalRendered = 0;
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_SCISSOR_TEST);

    for (size_t i = 0; i < tiles.size(); ++i) {
        const auto& tile = tiles[i];
        const auto& rt = m_tileTargets[i];

        glBindFramebuffer(GL_FRAMEBUFFER, rt.fbo);
        glViewport(0, 0, static_cast<GLsizei>(rt.width), static_cast<GLsizei>(rt.height));
        glScissor(0, 0, static_cast<GLsizei>(rt.width), static_cast<GLsizei>(rt.height));
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 tileProj = computeTileCropMatrix(tile) * projection;
        drawSceneObjects(view, tileProj, tile.smoothedComplexity, &objScreenBounds, &tile.normalized);

        totalRendered += static_cast<size_t>(rt.width) * static_cast<size_t>(rt.height);
    }

    glDisable(GL_SCISSOR_TEST);
    m_phongShader.unbind();
    m_renderedPixels = totalRendered;

    // Final Compositing Pass to Default Framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, static_cast<GLsizei>(gridCfg.viewportWidth), static_cast<GLsizei>(gridCfg.viewportHeight));
    glClear(GL_COLOR_BUFFER_BIT);

    m_compositeShader.use();
    m_compositeShader.setInt("uTileTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(m_quadVao);

    for (size_t i = 0; i < tiles.size(); ++i) {
        const auto& tile = tiles[i];
        const auto& rt = m_tileTargets[i];
        glViewport(static_cast<GLint>(tile.x), static_cast<GLint>(tile.y),
                   static_cast<GLsizei>(tile.width), static_cast<GLsizei>(tile.height));
        glBindTexture(GL_TEXTURE_2D, rt.colorTex);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    m_compositeShader.unbind();

    // Restore full viewport and depth testing for ImGui / next frame
    glViewport(0, 0, static_cast<GLsizei>(gridCfg.viewportWidth), static_cast<GLsizei>(gridCfg.viewportHeight));
    glEnable(GL_DEPTH_TEST);
}

float SceneRenderer::getPixelReductionPercent() const {
    if (m_nativePixels == 0) return 0.0f;
    return 100.0f * (1.0f - static_cast<float>(m_renderedPixels) / static_cast<float>(m_nativePixels));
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

void SceneRenderer::setRenderMode(int mode) {
    m_renderMode = mode;
}

int SceneRenderer::getRenderMode() const {
    return m_renderMode;
}

void SceneRenderer::setComplexityThreshold(float threshold) {
    m_complexityThreshold = threshold;
}

float SceneRenderer::getComplexityThreshold() const {
    return m_complexityThreshold;
}

void SceneRenderer::onViewportResize(uint32_t width, uint32_t height) {
    m_tileManager.onResize(width, height);
}

void SceneRenderer::setGridDimensions(uint32_t cols, uint32_t rows) {
    auto cfg = m_tileManager.getConfig();
    if (cfg.columns != cols || cfg.rows != rows) {
        cfg.columns = cols;
        cfg.rows = rows;
        m_tileManager.setConfig(cfg);
    }
}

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

void SceneRenderer::shutdown() {
    destroyTileRenderTargets();
    destroyCompositeQuad();
    m_objects.clear();
    m_skyDomeMesh.reset();
    m_terrainMesh.reset();
    m_lakeMesh.reset();
    m_cloudMesh.reset();
    m_cubeMesh.reset();
    m_trunkMesh.reset();
    m_pineConeMesh.reset();
    m_roofMesh.reset();
    m_cobbleMesh.reset();
    m_rockMesh.reset();
    m_bushMesh.reset();
    m_fountainBaseMesh.reset();
    m_fountainRimTorusMesh.reset();
    m_fountainPoolMesh.reset();
    m_fountainColumnMesh.reset();
    m_fountainBowlTorusMesh.reset();
    m_fountainSpireMesh.reset();
    m_fountainFinialMesh.reset();
    m_waterDropMesh.reset();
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
