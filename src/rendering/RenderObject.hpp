#pragma once

#include <string>
#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "graphics/Mesh.hpp"

namespace TileWeaver {
namespace Rendering {

enum class MeshComplexity {
    Low,
    Medium,
    High,
    Ultra
};

inline const char* complexityToString(MeshComplexity c) {
    switch (c) {
        case MeshComplexity::Low:    return "Low-Poly";
        case MeshComplexity::Medium: return "Medium-Poly";
        case MeshComplexity::High:   return "High-Poly";
        case MeshComplexity::Ultra:  return "Ultra-Poly";
        default:                     return "Custom";
    }
}

struct Material {
    glm::vec3 ambient{1.0f, 1.0f, 1.0f};
    glm::vec3 diffuse{1.0f, 1.0f, 1.0f};
    glm::vec3 specular{0.6f, 0.6f, 0.6f};
    float shininess{32.0f};
};

struct LightSource {
    glm::vec3 position{4.0f, 8.0f, 4.0f};
    glm::vec3 color{1.0f, 0.98f, 0.92f};
    float ambientIntensity{0.25f};
    float diffuseIntensity{0.85f};
    float specularIntensity{1.0f};
    bool animate{true};
    float orbitSpeed{0.5f};
};

struct RenderObject {
    std::string name;
    std::string type; // "Ground Plane", "Cube", "Sphere"
    std::shared_ptr<Graphics::Mesh> mesh;
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f}; // Euler angles in degrees
    glm::vec3 scale{1.0f};
    glm::vec3 color{1.0f};
    Material material;
    MeshComplexity complexity{MeshComplexity::Medium};
    bool useVertexColor{false};
    bool autoRotate{false};
    float rotationSpeed{30.0f};
    bool isSky{false};
    bool isWater{false};

    glm::mat4 getModelMatrix() const;
};

} // namespace Rendering
} // namespace TileWeaver

