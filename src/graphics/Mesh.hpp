#pragma once

#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>

namespace TileWeaver {
namespace Graphics {

struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 texCoords{0.0f};
    glm::vec3 color{1.0f};
};

class Mesh {
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices);
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void draw() const;

    size_t getVertexCount() const { return m_vertexCount; }
    size_t getIndexCount() const { return m_indicesCount; }
    size_t getTriangleCount() const { return m_indicesCount / 3; }

    const glm::vec3& getBoundsMin() const { return m_boundsMin; }
    const glm::vec3& getBoundsMax() const { return m_boundsMax; }

private:
    void setupMesh(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices);

    GLuint m_vao{0};
    GLuint m_vbo{0};
    GLuint m_ebo{0};
    size_t m_vertexCount{0};
    size_t m_indicesCount{0};
    glm::vec3 m_boundsMin{0.0f};
    glm::vec3 m_boundsMax{0.0f};
};

} // namespace Graphics
} // namespace TileWeaver

