#pragma once

#include <string>
#include <unordered_map>
#include <glad/glad.h>
#include <glm/glm.hpp>

namespace TileWeaver {
namespace Graphics {

class Shader {
public:
    Shader();
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    bool loadFromSource(const std::string& vertexSource, const std::string& fragmentSource);
    bool loadFromFile(const std::string& vertexPath, const std::string& fragmentPath);

    void use() const;
    void unbind() const;

    GLuint getProgramId() const { return m_programId; }

    void setMat4(const std::string& name, const glm::mat4& matrix) const;
    void setMat3(const std::string& name, const glm::mat3& matrix) const;
    void setVec4(const std::string& name, const glm::vec4& vector) const;
    void setVec3(const std::string& name, const glm::vec3& vector) const;
    void setFloat(const std::string& name, float value) const;
    void setInt(const std::string& name, int value) const;
    void setBool(const std::string& name, bool value) const;

private:
    bool compileShader(GLuint shader, const std::string& source, const std::string& typeName);
    bool linkProgram(GLuint program);
    GLint getUniformLocation(const std::string& name) const;

    GLuint m_programId{0};
    bool m_linked{false};
    mutable std::unordered_map<std::string, GLint> m_uniformCache;
};

} // namespace Graphics
} // namespace TileWeaver

