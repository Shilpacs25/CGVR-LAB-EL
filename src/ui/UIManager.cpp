#include "ui/UIManager.hpp"
#include "utils/Logger.hpp"
#include "graphics/Camera.hpp"
#include "rendering/SceneRenderer.hpp"

#include <cstdio>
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
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.8f, 1.0f), "[F] Foveal Mode     | [Mouse Scroll] : Zoom (FOV)");
        }
        ImGui::End();
    }

    // Optional Viewport Tile Overlay (drawn behind UI windows)
    if (data.showTileOverlay) {
        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        const auto& tiles = sceneRenderer.getTileManager().getTiles();
        const auto& cfg = sceneRenderer.getTileManager().getConfig();
        float scaleX = (cfg.viewportWidth > 0) ? (static_cast<float>(windowWidth) / cfg.viewportWidth) : 1.0f;
        float scaleY = (cfg.viewportHeight > 0) ? (static_cast<float>(windowHeight) / cfg.viewportHeight) : 1.0f;

        for (const auto& t : tiles) {
            float x0 = t.x * scaleX;
            float x1 = (t.x + t.width) * scaleX;
            // Convert OpenGL bottom-left Y to ImGui top-left Y
            float y0 = static_cast<float>(windowHeight) - (t.y + t.height) * scaleY;
            float y1 = static_cast<float>(windowHeight) - t.y * scaleY;

            ImU32 borderCol = IM_COL32(80, 220, 120, 180);
            const char* qLabel = "LOW (0.5x)";
            if (t.quality == Tiling::TileQuality::Medium) {
                borderCol = IM_COL32(255, 210, 60, 200);
                qLabel = "MED (0.75x)";
            } else if (t.quality >= Tiling::TileQuality::High) {
                borderCol = IM_COL32(255, 90, 90, 210);
                qLabel = "HIGH (1.0x)";
            }
            bg->AddRect(ImVec2(x0, y0), ImVec2(x1, y1), borderCol, 0.0f, 0, 1.5f);

            if (data.showTileIds) {
                char buf[64];
                std::snprintf(buf, sizeof(buf), "T%u %s\nRaw:%.2f Sm:%.2f",
                              t.id, qLabel, t.estimatedComplexity, t.smoothedComplexity);
                bg->AddText(ImVec2(x0 + 6.0f, y0 + 6.0f), IM_COL32(255, 255, 255, 220), buf);
            }
        }
    }

    // Main TileWeaver Control Center & Dashboard
    ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(440.0f, 660.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("TileWeaver Control Center", nullptr)) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f), "TileWeaver 3D Engine");
        ImGui::TextWrapped("Adaptive Tile-Based 3D Rendering & Visual Quality Optimization");
        ImGui::Separator();

        if (ImGui::BeginTabBar("TileWeaverTabs")) {
            // Tab 1: Performance & Adaptive Rendering Controls
            if (ImGui::BeginTabItem("Telemetry")) {
                const auto& tm = sceneRenderer.getTileManager();
                const auto& cfg = tm.getConfig();
                auto sceneStats = sceneRenderer.getStatistics();

                ImGui::Text("Performance (Real-Time):");
                ImGui::BulletText("FPS: %.1f", data.fps);
                ImGui::BulletText("CPU Frame Time: %.3f ms", data.cpuTimeMs);
                ImGui::BulletText("GPU Frame Time (GL_TIME_ELAPSED): %.3f ms", data.gpuTimeMs);
                ImGui::BulletText("Viewport: %d x %d px | Grid: %u x %u (%u tiles)",
                                  windowWidth, windowHeight, cfg.columns, cfg.rows, tm.tileCount());
                ImGui::BulletText("Scene Triangles: %zu", sceneStats.totalTriangles);

                ImGui::Separator();
                ImGui::Text("Adaptive Rendering Controls:");
                if (ImGui::Checkbox("Adaptive Multi-Resolution", &data.adaptiveEnabled)) {
                    sceneRenderer.setAdaptiveEnabled(data.adaptiveEnabled);
                }

                const char* renderModes[] = { "Lit Surface", "Complexity Heatmap", "Lit + Wireframe" };
                if (ImGui::Combo("Render Mode", &data.renderMode, renderModes, 3)) {
                    sceneRenderer.setRenderMode(data.renderMode);
                }

                if (ImGui::Checkbox("Blinn-Phong Lighting", &data.lightingEnabled)) {
                    sceneRenderer.setLightingEnabled(data.lightingEnabled);
                }

                const char* capNames[] = { "Low (0.50x)", "Medium (0.75x)", "High (1.00x)" };
                if (ImGui::Combo("Global Quality Cap", &data.globalQualityCap, capNames, 3)) {
                    sceneRenderer.setGlobalQualityCap(static_cast<Tiling::TileQuality>(data.globalQualityCap));
                }

                bool gridChanged = false;
                gridChanged |= ImGui::SliderInt("Grid Columns", &data.gridCols, 2, 8);
                gridChanged |= ImGui::SliderInt("Grid Rows", &data.gridRows, 2, 8);
                if (gridChanged) {
                    sceneRenderer.setGridDimensions(static_cast<uint32_t>(data.gridCols),
                                                    static_cast<uint32_t>(data.gridRows));
                }

                ImGui::Checkbox("Show Tile Overlay", &data.showTileOverlay);
                ImGui::SameLine();
                ImGui::Checkbox("Show Tile Labels", &data.showTileIds);

                ImGui::Separator();
                ImGui::Text("Pixel Savings & Novelty Features:");
                ImGui::BulletText("Mode: %s", sceneRenderer.isAdaptiveEnabled() ? "Adaptive Multi-Res" : "Uniform High-Res");
                ImGui::BulletText("Rendered Pixels: %zu / %zu (%.2f%% saved)",
                                  sceneRenderer.getRenderedPixels(),
                                  sceneRenderer.getNativePixels(),
                                  sceneRenderer.getPixelReductionPercent());

                if (ImGui::Checkbox("Temporal Complexity Smoothing (TCS)", &data.tcsEnabled)) {
                    sceneRenderer.setTCSEnabled(data.tcsEnabled);
                }
                ImGui::BulletText("TCS Status: %s | Camera: %s | alpha=%.2f | Transitions: %u",
                                  sceneRenderer.isTCSEnabled() ? "ACTIVE" : "OFF",
                                  tm.isCameraMoving() ? "Moving (Fast)" : "Stable (Slow)",
                                  tm.getLastAlpha(),
                                  tm.getTotalQualityTransitions());

                if (ImGui::Checkbox("Foveal Priority Mode [F]", &data.fovealMode)) {
                    sceneRenderer.setFovealMode(data.fovealMode);
                }

                ImGui::Separator();
                if (ImGui::Button("Compare Uniform High vs Adaptive (PSNR/SSIM)")) {
                    data.benchmarkRequested = true;
                }
                if (data.metrics.hasComparison) {
                    ImGui::BulletText("PSNR: %.2f dB | SSIM: %.4f", data.metrics.psnr, data.metrics.ssim);
                    ImGui::BulletText("Pixel Reduction: %.2f%%", data.metrics.pixelReductionPercent);
                    ImGui::BulletText("Uniform High -> GPU: %.3f ms | CPU: %.3f ms",
                                      data.metrics.uniformGpuTimeMs, data.metrics.uniformCpuTimeMs);
                    ImGui::BulletText("Adaptive     -> GPU: %.3f ms | CPU: %.3f ms",
                                      data.metrics.adaptiveGpuTimeMs, data.metrics.adaptiveCpuTimeMs);
                } else {
                    ImGui::TextDisabled("Click Compare to capture & measure PSNR/SSIM.");
                }

                ImGui::Separator();
                const GLubyte* renderer = glGetString(GL_RENDERER);
                ImGui::TextDisabled("GPU: %s", renderer ? reinterpret_cast<const char*>(renderer) : "Unknown");
                ImGui::Checkbox("Show Navigation Help", &data.showNavigationHelp);
                ImGui::SameLine();
                ImGui::Checkbox("ImGui Demo", &data.showDemoWindow);

                ImGui::EndTabItem();
            }

            // Tab 2: Per-Tile Complexity & TCS Telemetry
            if (ImGui::BeginTabItem("Tiles & TCS")) {
                const auto& tm = sceneRenderer.getTileManager();
                const auto& tiles = tm.getTiles();

                ImGui::TextColored(ImVec4(0.3f, 0.9f, 1.0f, 1.0f), "Temporal Complexity Smoothing (EMA)");
                ImGui::TextWrapped("smoothed[i] = alpha * current[i] + (1 - alpha) * previous[i]");
                ImGui::BulletText("ALPHA_SLOW = 0.15 (Stable) | ALPHA_FAST = 0.60 (Moving)");
                ImGui::BulletText("Current State: %s (alpha = %.2f)",
                                  tm.isCameraMoving() ? "Camera Moving" : "Scene Stable",
                                  tm.getLastAlpha());
                ImGui::BulletText("Total Quality Transitions: %u", tm.getTotalQualityTransitions());

                ImGui::Separator();
                if (ImGui::BeginTable("TileTable", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0, 320))) {
                    ImGui::TableSetupColumn("Tile");
                    ImGui::TableSetupColumn("Raw");
                    ImGui::TableSetupColumn("Smoothed");
                    ImGui::TableSetupColumn("Quality");
                    ImGui::TableSetupColumn("Scale");
                    ImGui::TableSetupColumn("Switches");
                    ImGui::TableHeadersRow();

                    for (const auto& t : tiles) {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::Text("T%u (%u,%u)", t.id, t.col, t.row);

                        ImGui::TableSetColumnIndex(1);
                        ImGui::Text("%.3f", t.estimatedComplexity);

                        ImGui::TableSetColumnIndex(2);
                        ImGui::Text("%.3f", t.smoothedComplexity);

                        ImGui::TableSetColumnIndex(3);
                        if (t.quality == Tiling::TileQuality::Low) {
                            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.5f, 1.0f), "Low");
                        } else if (t.quality == Tiling::TileQuality::Medium) {
                            ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "Medium");
                        } else {
                            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "High");
                        }

                        ImGui::TableSetColumnIndex(4);
                        ImGui::Text("%.2fx", t.resolutionScale);

                        ImGui::TableSetColumnIndex(5);
                        ImGui::Text("%u", t.qualityTransitions);
                    }
                    ImGui::EndTable();
                }

                ImGui::EndTabItem();
            }

            // Tab 2: Camera Controls
            if (ImGui::BeginTabItem("Camera")) {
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

                if (ImGui::Button("Reset Camera to Default")) {
                    camera.reset();
                }

                ImGui::EndTabItem();
            }

            // Tab 3: Lighting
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
