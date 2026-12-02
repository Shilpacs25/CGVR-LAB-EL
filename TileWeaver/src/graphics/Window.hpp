#pragma once

#include <string>
#include <functional>

struct GLFWwindow;

namespace TileWeaver {
namespace Graphics {

struct WindowConfig {
    int width{1280};
    int height{720};
    std::string title{"TileWeaver - Adaptive Tile-Based 3D Rendering"};
    bool vsync{true};
    int glMajorVersion{3};
    int glMinorVersion{3};
};

class Window {
public:
    explicit Window(const WindowConfig& config = WindowConfig());
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool initialize();
    void shutdown();

    bool shouldClose() const;
    void pollEvents() const;
    void swapBuffers() const;

    GLFWwindow* getNativeWindow() const { return m_window; }
    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }
    int getFramebufferWidth() const { return m_framebufferWidth; }
    int getFramebufferHeight() const { return m_framebufferHeight; }

    using ResizeCallback = std::function<void(int width, int height)>;
    void setResizeCallback(ResizeCallback callback) { m_userResizeCallback = callback; }

private:
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void glfwErrorCallback(int error, const char* description);

    WindowConfig m_config;
    GLFWwindow* m_window{nullptr};
    int m_width{0};
    int m_height{0};
    int m_framebufferWidth{0};
    int m_framebufferHeight{0};
    bool m_initialized{false};
    ResizeCallback m_userResizeCallback;
};

} // namespace Graphics
} // namespace TileWeaver

