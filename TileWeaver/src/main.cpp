#include <iostream>
#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <imgui.h>

#include "utils/Logger.hpp"
#include "graphics/Window.hpp"
#include "graphics/Shader.hpp"
#include "graphics/Camera.hpp"
#include "rendering/SceneRenderer.hpp"
#include "ui/UIManager.hpp"

// Global camera pointer and scroll callback chaining
static TileWeaver::Graphics::Camera* g_activeCamera = nullptr;
static GLFWscrollfun g_previousScrollCallback = nullptr;

static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    if (g_previousScrollCallback) {
        g_previousScrollCallback(window, xoffset, yoffset);
    }
    // Only zoom camera if Dear ImGui is not actively capturing the mouse
    if (!ImGui::GetIO().WantCaptureMouse && g_activeCamera) {
        g_activeCamera->processMouseScroll(static_cast<float>(yoffset));
    }
}

int main(int argc, char* argv[]) {
    using namespace TileWeaver;

    // 1. Initialize Logger
    Utils::Logger::getInstance().setLogLevel(Utils::LogLevel::Debug);
    Utils::Logger::getInstance().setLogFile("tileweaver.log");

    TW_LOG_INFO("===================================================================");
    TW_LOG_INFO(" TileWeaver - Adaptive Tile-Based 3D Rendering System");
    TW_LOG_INFO(" Phase 1: Basic 3D Rendering System Initialized");
    TW_LOG_INFO("===================================================================");

    // 2. Initialize Window and OpenGL Context
    Graphics::WindowConfig winConfig;
    winConfig.width = 1280;
    winConfig.height = 720;
    winConfig.title = "TileWeaver - Adaptive Tile-Based 3D Rendering (OpenGL 3.3 Core)";
    winConfig.vsync = true;
    winConfig.glMajorVersion = 3;
    winConfig.glMinorVersion = 3;

    Graphics::Window window(winConfig);
    if (!window.initialize()) {
        TW_LOG_ERROR("Fatal: Failed to initialize application window.");
        return -1;
    }

    GLFWwindow* nativeWindow = window.getNativeWindow();

    // 3. Initialize Dear ImGui UI Manager
    UI::UIManager uiManager;
    if (!uiManager.initialize(nativeWindow, "#version 330")) {
        TW_LOG_ERROR("Fatal: Failed to initialize UI Manager.");
        return -1;
    }

    // 4. Initialize Camera
    Graphics::Camera camera(glm::vec3(0.0f, 4.0f, 10.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -15.0f);
    g_activeCamera = &camera;

    // Chain scroll callback with ImGui
    g_previousScrollCallback = glfwSetScrollCallback(nativeWindow, scrollCallback);

    // 5. Initialize 3D Scene Renderer (Plane, multiple Cubes & Spheres of varied complexities, Phong lighting)
    Rendering::SceneRenderer sceneRenderer;
    if (!sceneRenderer.initialize()) {
        TW_LOG_ERROR("Fatal: Failed to initialize SceneRenderer.");
        return -1;
    }

    // Ensure OpenGL 3.3 Depth Testing is active
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // 6. UI Data State
    UI::UIData uiData;

    // 7. Input State Tracking
    bool firstMouse = true;
    bool isRightDragging = false;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;

    TW_LOG_INFO("Entering main render loop...");
    double lastFrameTime = glfwGetTime();

    while (!window.shouldClose()) {
        double currentFrameTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentFrameTime - lastFrameTime);
        lastFrameTime = currentFrameTime;

        // Poll window and input events
        window.pollEvents();

        ImGuiIO& io = ImGui::GetIO();

        // Keyboard navigation (WASD + Q/E fly controls)
        if (!io.WantCaptureKeyboard) {
            if (glfwGetKey(nativeWindow, GLFW_KEY_W) == GLFW_PRESS) {
                camera.processKeyboard(Graphics::CameraMovement::Forward, deltaTime);
            }
            if (glfwGetKey(nativeWindow, GLFW_KEY_S) == GLFW_PRESS) {
                camera.processKeyboard(Graphics::CameraMovement::Backward, deltaTime);
            }
            if (glfwGetKey(nativeWindow, GLFW_KEY_A) == GLFW_PRESS) {
                camera.processKeyboard(Graphics::CameraMovement::Left, deltaTime);
            }
            if (glfwGetKey(nativeWindow, GLFW_KEY_D) == GLFW_PRESS) {
                camera.processKeyboard(Graphics::CameraMovement::Right, deltaTime);
            }
            if (glfwGetKey(nativeWindow, GLFW_KEY_E) == GLFW_PRESS) {
                camera.processKeyboard(Graphics::CameraMovement::Up, deltaTime);
            }
            if (glfwGetKey(nativeWindow, GLFW_KEY_Q) == GLFW_PRESS) {
                camera.processKeyboard(Graphics::CameraMovement::Down, deltaTime);
            }
        }

        // Mouse rotation (Hold Right Mouse Button to drag/rotate view)
        int rightMouseState = glfwGetMouseButton(nativeWindow, GLFW_MOUSE_BUTTON_RIGHT);
        if (rightMouseState == GLFW_PRESS && !io.WantCaptureMouse) {
            double currentMouseX, currentMouseY;
            glfwGetCursorPos(nativeWindow, &currentMouseX, &currentMouseY);

            if (!isRightDragging) {
                isRightDragging = true;
                firstMouse = true;
            }

            if (firstMouse) {
                lastMouseX = currentMouseX;
                lastMouseY = currentMouseY;
                firstMouse = false;
            }

            float xoffset = static_cast<float>(currentMouseX - lastMouseX);
            float yoffset = static_cast<float>(lastMouseY - currentMouseY); // Reversed: Y ranges bottom to top
            lastMouseX = currentMouseX;
            lastMouseY = currentMouseY;

            camera.processMouseMovement(xoffset, yoffset);
        } else {
            isRightDragging = false;
            firstMouse = true;
        }

        // Update scene physics/animations
        sceneRenderer.update(deltaTime);

        // Viewport and projection aspect ratio
        int fbWidth = window.getFramebufferWidth();
        int fbHeight = window.getFramebufferHeight();
        glViewport(0, 0, fbWidth, fbHeight);
        float aspectRatio = (fbHeight > 0) ? static_cast<float>(fbWidth) / static_cast<float>(fbHeight) : 1.0f;

        // Clear color and depth buffers
        glClearColor(uiData.clearColor[0], uiData.clearColor[1], uiData.clearColor[2], uiData.clearColor[3]);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Render 3D Scene with Phong lighting & camera
        sceneRenderer.renderScene(camera, aspectRatio);

                // Update telemetry data for UI
        uiData.fps = io.Framerate;
        uiData.frameTimeMs = 1000.0f / (io.Framerate > 0.0f ? io.Framerate : 1.0f);
        uiData.activeTileCount = sceneRenderer.getActiveTileCount();
        uiData.tileTriangleCount = sceneRenderer.getTotalTileTriangles();

        // Render Dear ImGui Dashboard
        uiManager.beginFrame();
        uiManager.render(uiData, camera, sceneRenderer, window.getWidth(), window.getHeight());
        uiManager.endFrame();

        // Process UI‑driven state changes
        if (uiData.renderModeChanged) {
            sceneRenderer.setRenderMode(uiData.renderMode);
            uiData.renderModeChanged = false;
        }
        if (uiData.complexityThresholdChanged) {
            sceneRenderer.setComplexityThreshold(uiData.complexityThreshold);
            sceneRenderer.rebuildTiles();
            uiData.complexityThresholdChanged = false;
        }
        if (uiData.frustumCullingChanged) {
            sceneRenderer.setFrustumCullingEnabled(uiData.enableFrustumCulling);
            uiData.frustumCullingChanged = false;
        }
        if (uiData.dynamicBudgetChanged) {
            sceneRenderer.setDynamicBudgetEnabled(uiData.enableDynamicBudget);
            sceneRenderer.setTriangleBudget(uiData.triangleBudget);
            sceneRenderer.rebuildTiles();
            uiData.dynamicBudgetChanged = false;
        }
        if (uiData.resetCameraRequested) {
            camera.reset();
            uiData.resetCameraRequested = false;
        }
        if (uiData.isometricCameraRequested) {
            camera.setPosition(glm::vec3(10.0f, 10.0f, 10.0f));
            uiData.isometricCameraRequested = false;
        }
        if (uiData.topDownCameraRequested) {
            camera.setPosition(glm::vec3(0.0f, 20.0f, 0.0f));
            uiData.topDownCameraRequested = false;
        }
        if (uiData.closeUpCameraRequested) {
            camera.setPosition(glm::vec3(0.0f, 2.0f, 5.0f));
            uiData.closeUpCameraRequested = false;
        }

        // Swap front and back buffers
        window.swapBuffers();
    }

    TW_LOG_INFO("Exiting main render loop...");

    // 8. Clean up resources
    g_activeCamera = nullptr;
    sceneRenderer.shutdown();
    uiManager.shutdown();
    window.shutdown();

    TW_LOG_INFO("TileWeaver Phase 1 terminated cleanly.");
    return 0;
}

