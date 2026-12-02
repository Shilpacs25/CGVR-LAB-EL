#include "ui/UIManager.hpp"
#include "utils/Logger.hpp"
#include "graphics/Camera.hpp"
#include "rendering/SceneRenderer.hpp"

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

namespace TileWeaver {
namespace UI {

UIManager::UIManager() = default;

UIManager::~UIManager() {
    shutdown();
}

bool UIManager::initialize(GLFWwindow* window, const char* glslVersion) {
    if (m_initialized) {
        return true;
    }

    TW_LOG_INFO("Initializing Dear ImGui...");
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) {
        TW_LOG_ERROR("Failed to initialize ImGui GLFW backend.");
        return false;
    }

    if (!ImGui_ImplOpenGL3_Init(glslVersion)) {
        TW_LOG_ERROR("Failed to initialize ImGui OpenGL3 backend.");
        ImGui_ImplGlfw_Shutdown();
        return false;
    }

    TW_LOG_INFO("Dear ImGui initialized successfully with GLSL version: " << glslVersion);
    m_initialized = true;
    return true;
}

void UIManager::shutdown() {
    if (m_initialized) {
        TW_LOG_INFO("Shutting down Dear ImGui...");
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        m_initialized = false;
    }
}

void UIManager::beginFrame() {
    if (!m_initialized) return;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UIManager::render(UIData& data,
                      Graphics::Camera& camera,
                      Rendering::SceneRenderer& sceneRenderer,
                      int windowWidth,
                      int windowHeight) {
    if (!m_initialized) return;

    if (data.showDemoWindow) {
        ImGui::ShowDemoWindow(&data.showDemoWindow);
    }

    // Navigation Instructions Banner (top-right overlay)
    if (data.showNavigationHelp) {
        ImGui::SetNextWindowPos(ImVec2(windowWidth - 440.0f, 16.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(420.0f, 100.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowBgAlpha(0.75f);
        if (ImGui::Begin("Navigation Controls", &data.showNavigationHelp, ImGuiWindowFlags_NoCollapse)) {
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "[Right Mouse Drag] : Rotate / Look");
            ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "[W, A, S, D]        : Fly Forward/Left/Back/Right");
            ImGui::TextColored(ImVec4(1.0f, 0.9f, 0.4f, 1.0f), "[Q, E]              : Move Down / Up");
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.8f, 1.0f), "[Mouse Scroll]      : Zoom (FOV)");
        }
        ImGui::End();
    }

    // Main TileWeaver Control Center & Dashboard
    ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(440.0f, 660.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("TileWeaver Control Center", nullptr)) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f), "TileWeaver 3D Engine");
        ImGui::TextWrapped("Adaptive Tile-Based 3D Rendering & Visual Quality Optimization");
        ImGui::Separator();

        if (ImGui::BeginTabBar("TileWeaverTabs")) {
            // Tab 1: Performance & Hardware
            if (ImGui::BeginTabItem("Telemetry")) {
                ImGuiIO& io = ImGui::GetIO();
                ImGui::Text("Performance:");
                ImGui::BulletText("FPS: %.1f", io.Framerate);
                ImGui::BulletText("Frame Time: %.3f ms", 1000.0f / (io.Framerate > 0.0f ? io.Framerate : 1.0f));
                ImGui::BulletText("Viewport: %d x %d px", windowWidth, windowHeight);
                // Tile statistics (adaptive tiling)
                size_t activeTiles = sceneRenderer.getActiveTileCount();
                size_t tileTriangles = sceneRenderer.getTotalTileTriangles();
                ImGui::BulletText("Visible / Active Tiles: %zu / %zu", sceneRenderer.getVisibleTileCount(), activeTiles);
                ImGui::BulletText("Tile Triangles: %zu", tileTriangles);
                ImGui::Separator();
                ImGui::Text("OpenGL Context & Hardware:");
                const GLubyte* renderer = glGetString(GL_RENDERER);
                const GLubyte* version = glGetString(GL_VERSION);
                ImGui::BulletText("Renderer: %s", renderer ? reinterpret_cast<const char*>(renderer) : "Unknown");
                ImGui::BulletText("OpenGL: %s", version ? reinterpret_cast<const char*>(version) : "Unknown");
                ImGui::Separator();
                ImGui::Text("Background:");
                ImGui::ColorEdit3("Clear Color", data.clearColor);
                ImGui::Separator();
                ImGui::Text("Tile Partitioning Architecture:");
                ImGui::TextDisabled("Future Adaptive Modules:");
                ImGui::BulletText("Complexity Estimator: Ready");
                ImGui::BulletText("Dynamic Quality Allocator: %s", data.enableDynamicBudget ? "Active (Budget)" : "Manual Threshold");
                ImGui::BulletText("Tile Compositor: Ready");
                ImGui::Separator();
                ImGui::Checkbox("Show Navigation Help", &data.showNavigationHelp);
                ImGui::Checkbox("Show ImGui Demo Window", &data.showDemoWindow);


                ImGui::EndTabItem();
            }

            // Tab 2: Camera Controls
            if (ImGui::BeginTabItem("Camera")) {
                // Existing camera controls
                glm::vec3 camPos = camera.getPosition();
                float posArr[3] = {camPos.x, camPos.y, camPos.z};
                if (ImGui::DragFloat3("Position (XYZ)", posArr, 0.1f)) {
                    camera.setPosition(glm::vec3(posArr[0], posArr[1], posArr[2]));
                }

                ImGui::Text("Orientation:");
                ImGui::BulletText("Yaw:   %.1f deg", camera.getYaw());
                ImGui::BulletText("Pitch: %.1f deg", camera.getPitch());

                float fov = camera.getZoom();
                if (ImGui::SliderFloat("Field of View (FOV)", &fov, 10.0f, 90.0f, "%.1f deg")) {
                    camera.setZoom(fov);
                }

                float speed = camera.getMovementSpeed();
                if (ImGui::SliderFloat("Move Speed", &speed, 1.0f, 25.0f, "%.1f")) {
                    camera.setMovementSpeed(speed);
                }

                float sens = camera.getMouseSensitivity();
                if (ImGui::SliderFloat("Mouse Sensitivity", &sens, 0.01f, 0.5f, "%.3f")) {
                    camera.setMouseSensitivity(sens);
                }

                // Camera preset buttons
                if (ImGui::Button("Reset Camera")) {
                    data.resetCameraRequested = true; // flag for external handling
                }
                ImGui::SameLine();
                if (ImGui::Button("Isometric")) {
                    data.isometricCameraRequested = true;
                }
                ImGui::SameLine();
                if (ImGui::Button("Top-Down")) {
                    data.topDownCameraRequested = true;
                }
                ImGui::SameLine();
                if (ImGui::Button("Close-Up")) {
                    data.closeUpCameraRequested = true;
                }

                ImGui::EndTabItem();
            }

                            // Tab 3: Rendering Settings
                if (ImGui::BeginTabItem("Rendering")) {
                    // Render Mode selector
                    const char* renderModes[] = { "Lit Surface", "Complexity Heatmap", "Lit + Wireframe Overlay" };
                    if (ImGui::Combo("Render Mode", &data.renderMode, renderModes, IM_ARRAYSIZE(renderModes))) {
                        data.renderModeChanged = true;
                    }
                    // Complexity Threshold slider
                    if (ImGui::SliderFloat("Complexity Threshold", &data.complexityThreshold, 0.0f, 1.0f)) {
                        data.complexityThresholdChanged = true;
                    }
                    ImGui::Separator();
                    if (ImGui::Checkbox("Frustum Culling", &data.enableFrustumCulling)) {
                        data.frustumCullingChanged = true;
                    }
                    if (ImGui::Checkbox("Dynamic Triangle Budget", &data.enableDynamicBudget)) {
                        data.dynamicBudgetChanged = true;
                    }
                    if (data.enableDynamicBudget) {
                        if (ImGui::SliderInt("Triangle Budget", &data.triangleBudget, 500, 18500)) {
                            data.dynamicBudgetChanged = true;
                        }
                        ImGui::TextDisabled("Effective Threshold: %.3f", sceneRenderer.getEffectiveThreshold());
                    }
                    ImGui::EndTabItem();
                }
                // Tab 4: Lighting
            if (ImGui::BeginTabItem("Lighting")) {
                auto& light = sceneRenderer.getLight();

                ImGui::Text("Light Source (Phong Model):");
                ImGui::Checkbox("Orbit Light Around Scene", &light.animate);
                if (light.animate) {
                    ImGui::SliderFloat("Orbit Speed", &light.orbitSpeed, 0.1f, 3.0f, "%.2f rad/s");
                }

                float lightPos[3] = {light.position.x, light.position.y, light.position.z};
                if (ImGui::DragFloat3("Light Position", lightPos, 0.2f)) {
                    light.position = glm::vec3(lightPos[0], lightPos[1], lightPos[2]);
                }

                float lightCol[3] = {light.color.r, light.color.g, light.color.b};
                if (ImGui::ColorEdit3("Light Color", lightCol)) {
                    light.color = glm::vec3(lightCol[0], lightCol[1], lightCol[2]);
                }

                ImGui::SliderFloat("Ambient Intensity", &light.ambientIntensity, 0.0f, 1.0f, "%.2f");
                ImGui::SliderFloat("Diffuse Intensity", &light.diffuseIntensity, 0.0f, 2.0f, "%.2f");
                ImGui::SliderFloat("Specular Intensity", &light.specularIntensity, 0.0f, 3.0f, "%.2f");

                ImGui::EndTabItem();
            }

            // Tab 4: 3D Scene & Geometry Complexity
            if (ImGui::BeginTabItem("Scene Objects")) {
                auto stats = sceneRenderer.getStatistics();

                ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "Scene Geometry Statistics:");
                ImGui::BulletText("Total 3D Objects: %zu", stats.totalObjects);
                ImGui::BulletText("Total Vertices:   %zu", stats.totalVertices);
                ImGui::BulletText("Total Triangles:  %zu", stats.totalTriangles);

                ImGui::Separator();
                ImGui::Text("Geometric Complexity Tiers:");
                ImGui::BulletText("Low-Poly Objects:    %zu", stats.lowPolyObjects);
                ImGui::BulletText("Medium-Poly Objects: %zu", stats.midPolyObjects);
                ImGui::BulletText("High-Poly Objects:   %zu", stats.highPolyObjects);
                ImGui::BulletText("Ultra-Poly Objects:  %zu", stats.ultraPolyObjects);

                ImGui::Separator();
                ImGui::Text("Scene Hierarchy:");
                if (ImGui::BeginTable("SceneObjectsTable", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0, 200))) {
                    ImGui::TableSetupColumn("Name");
                    ImGui::TableSetupColumn("Type");
                    ImGui::TableSetupColumn("Triangles");
                    ImGui::TableSetupColumn("Complexity");
                    ImGui::TableHeadersRow();

                    for (const auto& obj : sceneRenderer.getObjects()) {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::Text("%s", obj.name.c_str());

                        ImGui::TableSetColumnIndex(1);
                        ImGui::Text("%s", obj.type.c_str());

                        ImGui::TableSetColumnIndex(2);
                        if (obj.mesh) {
                            ImGui::Text("%zu", obj.mesh->getTriangleCount());
                        } else {
                            ImGui::Text("-");
                        }

                        ImGui::TableSetColumnIndex(3);
                        const char* compStr = Rendering::complexityToString(obj.complexity);
                        if (obj.complexity == Rendering::MeshComplexity::Ultra) {
                            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", compStr);
                        } else if (obj.complexity == Rendering::MeshComplexity::High) {
                            ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "%s", compStr);
                        } else if (obj.complexity == Rendering::MeshComplexity::Medium) {
                            ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "%s", compStr);
                        } else {
                            ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "%s", compStr);
                        }
                    }
                ImGui::Separator();
                if (ImGui::Checkbox("Frustum Culling", &data.enableFrustumCulling)) {
                    data.frustumCullingChanged = true;
                }
                if (ImGui::Checkbox("Dynamic Triangle Budget", &data.enableDynamicBudget)) {
                    data.dynamicBudgetChanged = true;
                }
                if (data.enableDynamicBudget) {
                    if (ImGui::SliderInt("Triangle Budget", &data.triangleBudget, 500, 18500)) {
                        data.dynamicBudgetChanged = true;
                    }
                    ImGui::TextDisabled("Effective Threshold: %.3f", sceneRenderer.getEffectiveThreshold());
                }
                    ImGui::EndTable();
                }

                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }
    }
    ImGui::End();
}

void UIManager::endFrame() {
    if (!m_initialized) return;

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

} // namespace UI
} // namespace TileWeaver

