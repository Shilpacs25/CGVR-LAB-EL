#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <chrono>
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

static void saveFramebufferBMP(const std::string& path, int width, int height) {
    std::vector<uint8_t> rgba(static_cast<size_t>(width) * height * 4);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());

    const uint32_t rowStride = ((width * 3 + 3) / 4) * 4;
    const uint32_t imageSize = rowStride * static_cast<uint32_t>(height);
    const uint32_t fileSize = 54 + imageSize;

    uint8_t header[54]{};
    header[0] = 'B'; header[1] = 'M';
    std::memcpy(&header[2], &fileSize, 4);
    uint32_t dataOffset = 54;
    std::memcpy(&header[10], &dataOffset, 4);
    uint32_t infoSize = 40;
    std::memcpy(&header[14], &infoSize, 4);
    std::memcpy(&header[18], &width, 4);
    std::memcpy(&header[22], &height, 4);
    uint16_t planes = 1;
    std::memcpy(&header[26], &planes, 2);
    uint16_t bpp = 24;
    std::memcpy(&header[28], &bpp, 2);
    std::memcpy(&header[34], &imageSize, 4);

    std::ofstream out(path, std::ios::binary);
    if (!out.is_open()) return;
    out.write(reinterpret_cast<const char*>(header), 54);

    std::vector<uint8_t> row(rowStride, 0);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            size_t src = (static_cast<size_t>(y) * width + x) * 4;
            row[x * 3 + 0] = rgba[src + 2]; // B
            row[x * 3 + 1] = rgba[src + 1]; // G
            row[x * 3 + 2] = rgba[src + 0]; // R
        }
        out.write(reinterpret_cast<const char*>(row.data()), rowStride);
    }
}

int main(int argc, char* argv[]) {
    using namespace TileWeaver;

    // 1. Initialize Logger
    Utils::Logger::getInstance().setLogLevel(Utils::LogLevel::Debug);
    Utils::Logger::getInstance().setLogFile("tileweaver.log");

    TW_LOG_INFO("===================================================================");
    TW_LOG_INFO(" TileWeaver - Adaptive Tile-Based 3D Rendering System");
    TW_LOG_INFO(" OpenGL 3.3 Core | Lakeside Village | TCS | Foveal Priority");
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

    // 4. Initialize Camera (framing Lakeside Village: lake left, fountain center, houses right, forest back)
    Graphics::Camera camera(glm::vec3(0.0f, 10.5f, 22.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -20.0f);
    g_activeCamera = &camera;

    // Chain scroll callback with ImGui
    g_previousScrollCallback = glfwSetScrollCallback(nativeWindow, scrollCallback);

    // 5. Initialize 3D Scene Renderer (Lakeside Village procedural scene)
    Rendering::SceneRenderer sceneRenderer;
    if (!sceneRenderer.initialize()) {
        TW_LOG_ERROR("Fatal: Failed to initialize SceneRenderer.");
        return -1;
    }
    sceneRenderer.onViewportResize(static_cast<uint32_t>(window.getFramebufferWidth()),
                                   static_cast<uint32_t>(window.getFramebufferHeight()));
    window.setResizeCallback([&sceneRenderer](int w, int h) {
        if (w > 0 && h > 0) {
            sceneRenderer.onViewportResize(static_cast<uint32_t>(w), static_cast<uint32_t>(h));
        }
    });

    // Ensure OpenGL 3.3 Depth Testing is active
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // 6. UI Data State
    UI::UIData uiData;

    // 7. GPU Timer Queries (double-buffered GL_TIME_ELAPSED) & Input State
    GLuint gpuQueries[2]{0, 0};
    glGenQueries(2, gpuQueries);
    int queryWriteIdx = 0;
    bool queryReady = false;

    // Optional automated runtime audit mode (--audit <output_dir>)
    if (argc >= 3 && std::string(argv[1]) == "--audit") {
        std::string outDir = argv[2];
        int fbW = window.getFramebufferWidth();
        int fbH = window.getFramebufferHeight();
        float aspect = (fbH > 0) ? static_cast<float>(fbW) / fbH : 1.0f;

        auto renderAndCapture = [&](const std::string& name, bool withUI) {
            glViewport(0, 0, fbW, fbH);
            glClearColor(uiData.clearColor[0], uiData.clearColor[1], uiData.clearColor[2], uiData.clearColor[3]);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            sceneRenderer.renderScene(camera, aspect);
            if (withUI) {
                uiManager.beginFrame();
                uiManager.render(uiData, camera, sceneRenderer, window.getWidth(), window.getHeight());
                uiManager.endFrame();
            }
            glFinish();
            saveFramebufferBMP(outDir + "/" + name, fbW, fbH);
            window.swapBuffers();
        };

        // Warm-up frames so TCS & GL pipeline settle
        for (int i = 0; i < 20; ++i) {
            window.pollEvents();
            sceneRenderer.update(0.016f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            sceneRenderer.renderScene(camera, aspect);
            window.swapBuffers();
        }

        // Capture major modes
        sceneRenderer.setRenderMode(0);
        sceneRenderer.setAdaptiveEnabled(false);
        renderAndCapture("01_uniform_high.bmp", false);

        sceneRenderer.setAdaptiveEnabled(true);
        uiData.adaptiveEnabled = true;
        renderAndCapture("02_adaptive_lit.bmp", true);

        sceneRenderer.setRenderMode(1);
        uiData.renderMode = 1;
        uiData.showTileOverlay = true;
        renderAndCapture("03_complexity_heatmap.bmp", true);

        sceneRenderer.setRenderMode(2);
        uiData.renderMode = 2;
        uiData.showTileOverlay = false;
        renderAndCapture("04_wireframe.bmp", false);

        sceneRenderer.setRenderMode(0);
        uiData.renderMode = 0;
        sceneRenderer.setFovealMode(true);
        uiData.fovealMode = true;
        uiData.showTileOverlay = true;
        renderAndCapture("05_foveal_mode.bmp", true);

        // Benchmark Uniform High vs Adaptive (default camera) over 30 frames each
        sceneRenderer.setFovealMode(false);
        uiData.fovealMode = false;
        uiData.showTileOverlay = false;

        auto measureMode = [&](bool adaptive, double& avgGpuMs, double& avgCpuMs) {
            sceneRenderer.setAdaptiveEnabled(adaptive);
            double sumGpu = 0.0, sumCpu = 0.0;
            GLuint q = 0;
            glGenQueries(1, &q);
            for (int f = 0; f < 30; ++f) {
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                auto c0 = std::chrono::steady_clock::now();
                glBeginQuery(GL_TIME_ELAPSED, q);
                sceneRenderer.renderScene(camera, aspect);
                glEndQuery(GL_TIME_ELAPSED);
                glFinish();
                auto c1 = std::chrono::steady_clock::now();
                GLuint64 ns = 0;
                glGetQueryObjectui64v(q, GL_QUERY_RESULT, &ns);
                sumGpu += static_cast<double>(ns) / 1e6;
                sumCpu += std::chrono::duration<double, std::milli>(c1 - c0).count();
            }
            glDeleteQueries(1, &q);
            avgGpuMs = sumGpu / 30.0;
            avgCpuMs = sumCpu / 30.0;
        };

        double uGpu = 0.0, uCpu = 0.0, aGpu = 0.0, aCpu = 0.0;
        measureMode(false, uGpu, uCpu);
        std::vector<uint8_t> refBuf(static_cast<size_t>(fbW) * fbH * 4);
        glReadPixels(0, 0, fbW, fbH, GL_RGBA, GL_UNSIGNED_BYTE, refBuf.data());

        measureMode(true, aGpu, aCpu);
        std::vector<uint8_t> adaptBuf(static_cast<size_t>(fbW) * fbH * 4);
        glReadPixels(0, 0, fbW, fbH, GL_RGBA, GL_UNSIGNED_BYTE, adaptBuf.data());

        double psnr = Analysis::computePSNR(refBuf, adaptBuf, fbW, fbH);
        double ssim = Analysis::computeSSIM(refBuf, adaptBuf, fbW, fbH);
        float redPct = sceneRenderer.getPixelReductionPercent();

        // Also test fountain closeup
        camera.setPosition(glm::vec3(0.0f, 3.2f, 6.8f));
        for (int i = 0; i < 15; ++i) {
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            sceneRenderer.renderScene(camera, aspect);
        }
        renderAndCapture("06_fountain_closeup.bmp", true);

        std::ofstream rep(outDir + "/audit_results.txt");
        rep << "Viewport: " << fbW << "x" << fbH << "\n";
        rep << "Objects: " << sceneRenderer.getStatistics().totalObjects
            << " | Triangles: " << sceneRenderer.getStatistics().totalTriangles << "\n";
        rep << "Uniform High (30-frame avg): GPU=" << uGpu << " ms, CPU=" << uCpu << " ms\n";
        rep << "Adaptive (30-frame avg):     GPU=" << aGpu << " ms, CPU=" << aCpu << " ms\n";
        rep << "Pixel Reduction: " << redPct << "% (" << sceneRenderer.getRenderedPixels()
            << " / " << sceneRenderer.getNativePixels() << ")\n";
        rep << "PSNR: " << psnr << " dB\n";
        rep << "SSIM: " << ssim << "\n";
        rep << "TCS Transitions: " << sceneRenderer.getTileManager().getTotalQualityTransitions() << "\n";
        for (const auto& t : sceneRenderer.getTileManager().getTiles()) {
            rep << "Tile " << t.id << " (" << t.col << "," << t.row << "): raw="
                << t.estimatedComplexity << " smoothed=" << t.smoothedComplexity
                << " scale=" << t.resolutionScale << "x transitions=" << t.qualityTransitions << "\n";
        }
        rep.close();

        glDeleteQueries(2, gpuQueries);
        g_activeCamera = nullptr;
        sceneRenderer.shutdown();
        uiManager.shutdown();
        window.shutdown();
        return 0;
    }

    bool firstMouse = true;
    bool isRightDragging = false;
    bool prevFKeyPressed = false;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;

    TW_LOG_INFO("Entering main render loop...");
    double lastFrameTime = glfwGetTime();

    while (!window.shouldClose()) {
        auto cpuStart = std::chrono::steady_clock::now();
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

            bool fKeyPressed = (glfwGetKey(nativeWindow, GLFW_KEY_F) == GLFW_PRESS);
            if (fKeyPressed && !prevFKeyPressed) {
                uiData.fovealMode = !uiData.fovealMode;
                sceneRenderer.setFovealMode(uiData.fovealMode);
            }
            prevFKeyPressed = fKeyPressed;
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

        // Run Uniform vs Adaptive PSNR/SSIM & timing comparison if requested
        if (uiData.benchmarkRequested && fbWidth > 0 && fbHeight > 0) {
            uiData.benchmarkRequested = false;
            bool prevAdaptive = sceneRenderer.isAdaptiveEnabled();
            int prevRenderMode = sceneRenderer.getRenderMode();
            sceneRenderer.setRenderMode(0); // Always compare Lit Surface fidelity
            glPixelStorei(GL_PACK_ALIGNMENT, 1);

            std::vector<uint8_t> refPixels(static_cast<size_t>(fbWidth) * fbHeight * 4);
            std::vector<uint8_t> testPixels(static_cast<size_t>(fbWidth) * fbHeight * 4);

            GLuint benchQuery = 0;
            glGenQueries(1, &benchQuery);

            // 1. Uniform High-Resolution Reference Pass
            sceneRenderer.setAdaptiveEnabled(false);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            auto uCpuStart = std::chrono::steady_clock::now();
            glBeginQuery(GL_TIME_ELAPSED, benchQuery);
            sceneRenderer.renderScene(camera, aspectRatio);
            glEndQuery(GL_TIME_ELAPSED);
            glFinish();
            auto uCpuEnd = std::chrono::steady_clock::now();
            GLuint64 uGpuNs = 0;
            glGetQueryObjectui64v(benchQuery, GL_QUERY_RESULT, &uGpuNs);
            glReadPixels(0, 0, fbWidth, fbHeight, GL_RGBA, GL_UNSIGNED_BYTE, refPixels.data());

            // 2. Adaptive Multi-Resolution Pass (identical camera & scene state)
            sceneRenderer.setAdaptiveEnabled(true);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            auto aCpuStart = std::chrono::steady_clock::now();
            glBeginQuery(GL_TIME_ELAPSED, benchQuery);
            sceneRenderer.renderScene(camera, aspectRatio);
            glEndQuery(GL_TIME_ELAPSED);
            glFinish();
            auto aCpuEnd = std::chrono::steady_clock::now();
            GLuint64 aGpuNs = 0;
            glGetQueryObjectui64v(benchQuery, GL_QUERY_RESULT, &aGpuNs);
            glReadPixels(0, 0, fbWidth, fbHeight, GL_RGBA, GL_UNSIGNED_BYTE, testPixels.data());

            glDeleteQueries(1, &benchQuery);

            uiData.metrics.psnr = Analysis::computePSNR(refPixels, testPixels, fbWidth, fbHeight);
            uiData.metrics.ssim = Analysis::computeSSIM(refPixels, testPixels, fbWidth, fbHeight);
            uiData.metrics.pixelReductionPercent = sceneRenderer.getPixelReductionPercent();
            uiData.metrics.uniformGpuTimeMs = static_cast<double>(uGpuNs) / 1e6;
            uiData.metrics.uniformCpuTimeMs = std::chrono::duration<double, std::milli>(uCpuEnd - uCpuStart).count();
            uiData.metrics.adaptiveGpuTimeMs = static_cast<double>(aGpuNs) / 1e6;
            uiData.metrics.adaptiveCpuTimeMs = std::chrono::duration<double, std::milli>(aCpuEnd - aCpuStart).count();
            uiData.metrics.hasComparison = true;

            sceneRenderer.setAdaptiveEnabled(prevAdaptive);
            sceneRenderer.setRenderMode(prevRenderMode);
            TW_LOG_INFO("Benchmark Comparison: PSNR=" << uiData.metrics.psnr
                        << " dB, SSIM=" << uiData.metrics.ssim
                        << ", PixelReduction=" << uiData.metrics.pixelReductionPercent << "%");
        }

        // Measure 3D Scene GPU time using double-buffered GL_TIME_ELAPSED
        glBeginQuery(GL_TIME_ELAPSED, gpuQueries[queryWriteIdx]);
        sceneRenderer.renderScene(camera, aspectRatio);
        glEndQuery(GL_TIME_ELAPSED);

        if (queryReady) {
            int readIdx = 1 - queryWriteIdx;
            GLuint64 elapsedNs = 0;
            glGetQueryObjectui64v(gpuQueries[readIdx], GL_QUERY_RESULT, &elapsedNs);
            uiData.gpuTimeMs = static_cast<float>(static_cast<double>(elapsedNs) / 1e6);
        }
        queryWriteIdx = 1 - queryWriteIdx;
        if (queryWriteIdx == 0) queryReady = true;

        uiData.fps = ImGui::GetIO().Framerate;

        // Render Dear ImGui Dashboard
        uiManager.beginFrame();
        uiManager.render(uiData, camera, sceneRenderer, window.getWidth(), window.getHeight());
        uiManager.endFrame();

        // Swap front and back buffers
        window.swapBuffers();

        auto cpuEnd = std::chrono::steady_clock::now();
        uiData.cpuTimeMs = std::chrono::duration<float, std::milli>(cpuEnd - cpuStart).count();
    }

    TW_LOG_INFO("Exiting main render loop...");

    // 8. Clean up resources
    glDeleteQueries(2, gpuQueries);
    g_activeCamera = nullptr;
    sceneRenderer.shutdown();
    uiManager.shutdown();
    window.shutdown();

    TW_LOG_INFO("TileWeaver Phase 1 terminated cleanly.");
    return 0;
}
