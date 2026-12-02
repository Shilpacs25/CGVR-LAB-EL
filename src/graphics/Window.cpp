#include "graphics/Window.hpp"
#include "utils/Logger.hpp"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

namespace TileWeaver {
namespace Graphics {

void Window::glfwErrorCallback(int error, const char* description) {
    TW_LOG_ERROR("GLFW Error (" << error << "): " << description);
}

void Window::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self) {
        self->m_framebufferWidth = width;
        self->m_framebufferHeight = height;
        if (self->m_userResizeCallback) {
            self->m_userResizeCallback(width, height);
        }
    }
}

Window::Window(const WindowConfig& config)
    : m_config(config),
      m_width(config.width),
      m_height(config.height),
      m_framebufferWidth(config.width),
      m_framebufferHeight(config.height) {
}

Window::~Window() {
    shutdown();
}

bool Window::initialize() {
    if (m_initialized) {
        return true;
    }

    TW_LOG_INFO("Initializing GLFW...");
    glfwSetErrorCallback(glfwErrorCallback);

    if (!glfwInit()) {
        TW_LOG_ERROR("Failed to initialize GLFW.");
        return false;
    }

    // Configure OpenGL context: 3.3 Core Profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, m_config.glMajorVersion);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, m_config.glMinorVersion);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    TW_LOG_INFO("Creating OpenGL Window (" << m_width << "x" << m_height << ") Core Profile "
                << m_config.glMajorVersion << "." << m_config.glMinorVersion << "...");

    m_window = glfwCreateWindow(m_width, m_height, m_config.title.c_str(), nullptr, nullptr);
    if (!m_window) {
        TW_LOG_ERROR("Failed to create GLFW window.");
        glfwTerminate();
        return false;
    }

    glfwSetWindowUserPointer(m_window, this);
    glfwMakeContextCurrent(m_window);
    glfwSetFramebufferSizeCallback(m_window, framebufferSizeCallback);

    // Initialize GLAD
    TW_LOG_INFO("Initializing GLAD OpenGL loader...");
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        TW_LOG_ERROR("Failed to initialize GLAD.");
        glfwDestroyWindow(m_window);
        m_window = nullptr;
        glfwTerminate();
        return false;
    }

    // Enable / Disable VSync
    glfwSwapInterval(m_config.vsync ? 1 : 0);

    // Query framebuffer size
    glfwGetFramebufferSize(m_window, &m_framebufferWidth, &m_framebufferHeight);
    glViewport(0, 0, m_framebufferWidth, m_framebufferHeight);

    // Log OpenGL Hardware and Driver Specifications
    const GLubyte* vendor = glGetString(GL_VENDOR);
    const GLubyte* renderer = glGetString(GL_RENDERER);
    const GLubyte* version = glGetString(GL_VERSION);
    const GLubyte* glslVersion = glGetString(GL_SHADING_LANGUAGE_VERSION);

    TW_LOG_INFO("OpenGL Context Initialized Successfully:");
    TW_LOG_INFO("  Vendor:   " << (vendor ? reinterpret_cast<const char*>(vendor) : "Unknown"));
    TW_LOG_INFO("  Renderer: " << (renderer ? reinterpret_cast<const char*>(renderer) : "Unknown"));
    TW_LOG_INFO("  Version:  " << (version ? reinterpret_cast<const char*>(version) : "Unknown"));
    TW_LOG_INFO("  GLSL:     " << (glslVersion ? reinterpret_cast<const char*>(glslVersion) : "Unknown"));

    // Enable Depth Testing by default
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    TW_CHECK_GL_ERROR();

    m_initialized = true;
    return true;
}

void Window::shutdown() {
    if (m_window) {
        TW_LOG_INFO("Destroying GLFW window...");
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    if (m_initialized) {
        TW_LOG_INFO("Terminating GLFW...");
        glfwTerminate();
        m_initialized = false;
    }
}

bool Window::shouldClose() const {
    return m_window ? glfwWindowShouldClose(m_window) : true;
}

void Window::pollEvents() const {
    glfwPollEvents();
}

void Window::swapBuffers() const {
    if (m_window) {
        glfwSwapBuffers(m_window);
    }
}

} // namespace Graphics
} // namespace TileWeaver

