#include "graphics/Shader.hpp"
#include "utils/Logger.hpp"

#include <fstream>
#include <sstream>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

namespace TileWeaver {
namespace Graphics {

Shader::Shader() = default;

Shader::~Shader() {
    if (m_programId != 0) {
        glDeleteProgram(m_programId);
        m_programId = 0;
    }
}

bool Shader::compileShader(GLuint shader, const std::string& source, const std::string& typeName) {
    const char* srcPtr = source.c_str();
    glShaderSource(shader, 1, &srcPtr, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> infoLog(logLength > 0 ? logLength : 512);
        glGetShaderInfoLog(shader, static_cast<GLsizei>(infoLog.size()), nullptr, infoLog.data());
        TW_LOG_ERROR("Failed to compile " << typeName << " shader: " << infoLog.data());
        return false;
    }
    return true;
}

bool Shader::linkProgram(GLuint program) {
    glLinkProgram(program);
    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> infoLog(logLength > 0 ? logLength : 512);
        glGetProgramInfoLog(program, static_cast<GLsizei>(infoLog.size()), nullptr, infoLog.data());
        TW_LOG_ERROR("Failed to link shader program: " << infoLog.data());
        return false;
    }
    return true;
}

bool Shader::loadFromSource(const std::string& vertexSource, const std::string& fragmentSource) {
    GLuint vertShader = glCreateShader(GL_VERTEX_SHADER);
    if (!compileShader(vertShader, vertexSource, "VERTEX")) {
        glDeleteShader(vertShader);
        return false;
    }

    GLuint fragShader = glCreateShader(GL_FRAGMENT_SHADER);
    if (!compileShader(fragShader, fragmentSource, "FRAGMENT")) {
        glDeleteShader(vertShader);
        glDeleteShader(fragShader);
        return false;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertShader);
    glAttachShader(program, fragShader);

    bool linked = linkProgram(program);

    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    if (!linked) {
        glDeleteProgram(program);
        return false;
    }

    if (m_programId != 0) {
        glDeleteProgram(m_programId);
    }
    m_programId = program;
    m_linked = true;
    m_uniformCache.clear();
    return true;
}

bool Shader::loadFromFile(const std::string& vertexPath, const std::string& fragmentPath) {
    std::ifstream vFile(vertexPath);
    if (!vFile.is_open()) {
        TW_LOG_ERROR("Could not open vertex shader file: " << vertexPath);
        return false;
    }
    std::stringstream vStream;
    vStream << vFile.rdbuf();

    std::ifstream fFile(fragmentPath);
    if (!fFile.is_open()) {
        TW_LOG_ERROR("Could not open fragment shader file: " << fragmentPath);
        return false;
    }
    std::stringstream fStream;
    fStream << fFile.rdbuf();

    return loadFromSource(vStream.str(), fStream.str());
}

void Shader::use() const {
    if (m_programId != 0) {
        glUseProgram(m_programId);
    }
}

void Shader::unbind() const {
    glUseProgram(0);
}

GLint Shader::getUniformLocation(const std::string& name) const {
    auto it = m_uniformCache.find(name);
    if (it != m_uniformCache.end()) {
        return it->second;
    }
    GLint loc = glGetUniformLocation(m_programId, name.c_str());
    m_uniformCache.emplace(name, loc);
    return loc;
}

void Shader::setMat4(const std::string& name, const glm::mat4& matrix) const {
    GLint loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(matrix));
    }
}

void Shader::setMat3(const std::string& name, const glm::mat3& matrix) const {
    GLint loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniformMatrix3fv(loc, 1, GL_FALSE, glm::value_ptr(matrix));
    }
}

void Shader::setVec4(const std::string& name, const glm::vec4& vector) const {
    GLint loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniform4fv(loc, 1, glm::value_ptr(vector));
    }
}

void Shader::setVec3(const std::string& name, const glm::vec3& vector) const {
    GLint loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniform3fv(loc, 1, glm::value_ptr(vector));
    }
}

void Shader::setFloat(const std::string& name, float value) const {
    GLint loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniform1f(loc, value);
    }
}

void Shader::setInt(const std::string& name, int value) const {
    GLint loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniform1i(loc, value);
    }
}

void Shader::setBool(const std::string& name, bool value) const {
    GLint loc = getUniformLocation(name);
    if (loc >= 0) {
        glUniform1i(loc, value ? 1 : 0);
    }
}

} // namespace Graphics
} // namespace TileWeaver

