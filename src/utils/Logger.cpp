#include "utils/Logger.hpp"
#include <glad/glad.h>
#include <ctime>

namespace TileWeaver {
namespace Utils {

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

Logger::Logger() = default;

Logger::~Logger() {
    if (m_fileStream.is_open()) {
        m_fileStream.close();
    }
}

void Logger::setLogLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_currentLevel = level;
}

void Logger::setLogFile(const std::string& filepath) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_fileStream.is_open()) {
        m_fileStream.close();
    }
    m_fileStream.open(filepath, std::ios::out | std::ios::app);
    m_fileLoggingEnabled = m_fileStream.is_open();
}

std::string Logger::getCurrentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    std::time_t in_time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

    std::tm timeInfo{};
#if defined(_WIN32)
    localtime_s(&timeInfo, &in_time_t);
#else
    localtime_r(&in_time_t, &timeInfo);
#endif

    std::ostringstream ss;
    ss << std::put_time(&timeInfo, "%Y-%m-%d %H:%M:%S")
       << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

const char* Logger::levelToString(LogLevel level) const {
    switch (level) {
        case LogLevel::Debug:   return "DEBUG";
        case LogLevel::Info:    return "INFO ";
        case LogLevel::Warning: return "WARN ";
        case LogLevel::Error:   return "ERROR";
        default:                return "UNKNOWN";
    }
}

const char* Logger::levelToColor(LogLevel level) const {
    switch (level) {
        case LogLevel::Debug:   return "\033[36m"; // Cyan
        case LogLevel::Info:    return "\033[32m"; // Green
        case LogLevel::Warning: return "\033[33m"; // Yellow
        case LogLevel::Error:   return "\033[31m"; // Red
        default:                return "\033[0m";  // Reset
    }
}

void Logger::log(LogLevel level, const std::string& message, const char* file, int line) {
    if (static_cast<int>(level) < static_cast<int>(m_currentLevel)) {
        return;
    }

    std::lock_guard<std::mutex> lock(m_mutex);
    std::string timestamp = getCurrentTimestamp();
    const char* strLevel = levelToString(level);
    const char* color = levelToColor(level);
    const char* resetColor = "\033[0m";

    // Extract basename of file for clean logging
    std::string filename;
    if (file) {
        std::string fullPath(file);
        auto pos = fullPath.find_last_of("/\\");
        filename = (pos == std::string::npos) ? fullPath : fullPath.substr(pos + 1);
    }

    std::ostringstream formattedMessage;
    formattedMessage << "[" << timestamp << "] [" << strLevel << "] ";
    if (!filename.empty() && line > 0) {
        formattedMessage << "(" << filename << ":" << line << ") ";
    }
    formattedMessage << message;

    // Output to console
    std::cout << color << formattedMessage.str() << resetColor << std::endl;

    // Output to file if enabled
    if (m_fileLoggingEnabled && m_fileStream.is_open()) {
        m_fileStream << formattedMessage.str() << std::endl;
        m_fileStream.flush();
    }
}

void Logger::checkOpenGLError(const char* file, int line) {
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        std::string error;
        switch (errorCode) {
            case GL_INVALID_ENUM:                  error = "GL_INVALID_ENUM"; break;
            case GL_INVALID_VALUE:                 error = "GL_INVALID_VALUE"; break;
            case GL_INVALID_OPERATION:             error = "GL_INVALID_OPERATION"; break;
            case GL_STACK_OVERFLOW:                error = "GL_STACK_OVERFLOW"; break;
            case GL_STACK_UNDERFLOW:               error = "GL_STACK_UNDERFLOW"; break;
            case GL_OUT_OF_MEMORY:                 error = "GL_OUT_OF_MEMORY"; break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error = "GL_INVALID_FRAMEBUFFER_OPERATION"; break;
            default:                               error = "UNKNOWN_GL_ERROR"; break;
        }

        std::ostringstream ss;
        ss << "OpenGL Error: " << error << " (0x" << std::hex << errorCode << std::dec << ")";
        getInstance().log(LogLevel::Error, ss.str(), file, line);
    }
}

} // namespace Utils
} // namespace TileWeaver
