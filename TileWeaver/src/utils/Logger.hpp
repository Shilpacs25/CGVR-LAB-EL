#pragma once

#include <string>
#include <sstream>
#include <iostream>
#include <fstream>
#include <mutex>
#include <chrono>
#include <iomanip>

namespace TileWeaver {
namespace Utils {

enum class LogLevel {
    Debug = 0,
    Info,
    Warning,
    Error
};

class Logger {
public:
    static Logger& getInstance();

    void setLogLevel(LogLevel level);
    void setLogFile(const std::string& filepath);

    void log(LogLevel level, const std::string& message, const char* file = nullptr, int line = 0);

    // OpenGL error checking utility
    static void checkOpenGLError(const char* file, int line);

private:
    Logger();
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::string getCurrentTimestamp() const;
    const char* levelToString(LogLevel level) const;
    const char* levelToColor(LogLevel level) const;

    LogLevel m_currentLevel{LogLevel::Debug};
    std::ofstream m_fileStream;
    std::mutex m_mutex;
    bool m_fileLoggingEnabled{false};
};

} // namespace Utils
} // namespace TileWeaver

#define TW_LOG_DEBUG(msg) do { \
    std::ostringstream _tw_oss; _tw_oss << msg; \
    ::TileWeaver::Utils::Logger::getInstance().log(::TileWeaver::Utils::LogLevel::Debug, _tw_oss.str(), __FILE__, __LINE__); \
} while(0)

#define TW_LOG_INFO(msg) do { \
    std::ostringstream _tw_oss; _tw_oss << msg; \
    ::TileWeaver::Utils::Logger::getInstance().log(::TileWeaver::Utils::LogLevel::Info, _tw_oss.str(), __FILE__, __LINE__); \
} while(0)

#define TW_LOG_WARN(msg) do { \
    std::ostringstream _tw_oss; _tw_oss << msg; \
    ::TileWeaver::Utils::Logger::getInstance().log(::TileWeaver::Utils::LogLevel::Warning, _tw_oss.str(), __FILE__, __LINE__); \
} while(0)

#define TW_LOG_ERROR(msg) do { \
    std::ostringstream _tw_oss; _tw_oss << msg; \
    ::TileWeaver::Utils::Logger::getInstance().log(::TileWeaver::Utils::LogLevel::Error, _tw_oss.str(), __FILE__, __LINE__); \
} while(0)

#define TW_CHECK_GL_ERROR() ::TileWeaver::Utils::Logger::checkOpenGLError(__FILE__, __LINE__)

