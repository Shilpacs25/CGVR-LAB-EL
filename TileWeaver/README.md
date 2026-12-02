# TileWeaver

**An Adaptive Tile-Based 3D Rendering System for Resource-Constrained Devices**

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B17)
[![OpenGL](https://img.shields.io/badge/OpenGL-3.3%20Core-green.svg)](https://www.khronos.org/opengl/)
[![Build](https://img.shields.io/badge/Build-CMake%20%7C%20Ninja-orange.svg)](https://cmake.org/)
[![License](https://img.shields.io/badge/License-Academic%20Project-lightgrey.svg)]()

---

## 📌 Executive Summary

Traditional real-time rasterization pipelines process the entire viewport at a single uniform resolution (e.g., 1080p or 720p). On resource-constrained devices—such as mobile chipsets, embedded GPUs, and integrated laptops—this monolithic model wastes substantial fragment shading and memory bandwidth on empty background space and simple surfaces.

**TileWeaver** is an adaptive, tile-partitioned 3D rendering engine built in C++17 and modern OpenGL 3.3 Core Profile. It mathematically subdivides the viewport into a configurable 2D grid of rectangular tiles, analyzes visible geometric complexity, and dynamically allocates rendering fidelity. High-complexity regions with dense silhouette details receive full native resolution, while simple background regions are scaled down, reducing rasterization fragment workloads while preserving perceptual visual quality.

---

## 🛠 Technology Stack

- **Language:** C++17
- **Graphics API:** OpenGL 3.3 Core Profile (Zero deprecated fixed-function calls)
- **Windowing & Input:** GLFW 3.4 (Automated via CMake `FetchContent`)
- **Function Loader:** GLAD (Khronos OpenGL 3.3 Core Specification)
- **Mathematics:** GLM 1.0.1 (Column-major matrices, quaternions, vectors)
- **Shading Language:** GLSL 330 core (Blinn-Phong illumination model)
- **Diagnostic UI:** Dear ImGui v1.91.8 (Immediate-mode telemetry dashboard)
- **Quality Evaluation:** OpenCV (Optional; supported for PSNR/SSIM evaluation)
- **Build System:** CMake $\ge 3.20$ + Ninja / MinGW-w64 GCC / MSVC

---

## 📁 Repository Structure

```
TileWeaver/
├── CMakeLists.txt                # CMake build configuration & FetchContent rules
├── README.md                     # High-level project summary and quickstart
├── tileweaver.log                # Subsystem execution log file
├── docs/                         # Comprehensive Technical Documentation
│   ├── PROJECT_OVERVIEW.md       # Problem statement, motivation, and contributions
│   ├── WORKING_AND_EXECUTION_FLOW.md # Step-by-step trace from main() to buffer swap
│   ├── TECHNICAL_IMPLEMENTATION.md   # Math, crop matrix, tiling algorithms, and shaders
│   ├── FILE_AND_FOLDER_GUIDE.md  # Detailed breakdown of every source file
│   ├── BUILD_AND_RUN_GUIDE.md    # Step-by-step Windows build & troubleshooting guide
│   ├── PROJECT_PRESENTATION_GUIDE.md # 30s, 2m, 5m speeches & live demo script
│   ├── VIVA_QUESTIONS.md         # 42 in-depth viva/faculty questions & answers
│   └── EXPERIMENTAL_RESULTS.md   # Pixel reduction math, PSNR, SSIM, and benchmarking
├── shaders/                      # GLSL 330 Core Shader Programs
│   ├── basic.vert / .frag        # Unlit fallback shaders
│   └── phong.vert / .frag        # Dynamic Blinn-Phong lighting shaders
├── src/                          # Primary C++17 Source Code
│   ├── main.cpp                  # Application entry point, event loop, input handling
│   ├── analysis/                 # Image and complexity metrics (QualityMetrics.hpp)
│   ├── graphics/                 # Window, Camera, Shader, Mesh, GeometryGenerator
│   ├── rendering/                # SceneRenderer, RenderObject, Renderer
│   ├── tiling/                   # Tile.hpp, TileManager (Grid math & remainder handling)
│   ├── ui/                       # UIManager (Dear ImGui 4-tab control center)
│   └── utils/                    # Thread-safe Logger (Console & file sink)
└── tests/                        # Automated Unit Testing Suite
    └── test_sanity.cpp           # C++17, GLM, Camera, Transform, and Tile unit tests
```

---

## 🎮 Interactive Controls

| Input Key / Mouse Action | Primary Action | Technical Detail |
| :--- | :--- | :--- |
| **Right Mouse Button + Drag** | Look / Rotate Camera | Adjusts Yaw & Pitch; clamped at $\pm 89^\circ$ to prevent gimbal lock. |
| **W / S** | Move Forward / Backward | Translates camera along local $\vec{F}$ (Front) vector. |
| **A / D** | Strafe Left / Right | Translates camera along local $\vec{R}$ (Right) vector. |
| **E / Q** | Elevate Up / Down | Translates camera along world $\vec{U}$ (Up) vector. |
| **Mouse Scroll Wheel** | Zoom (Field of View) | Adjusts vertical FOV ($10.0^\circ$ to $90.0^\circ$); respects ImGui capture. |

---

## 🚀 Building and Running (Windows)

### Quickstart Commands

Open Windows PowerShell in the project directory:

```powershell
# 1. Navigate to project root
cd D:\Projects\cgvrel\TileWeaver

# 2. Configure build with CMake & Ninja
cmake -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release

# 3. Compile executable and test suite
cmake --build build --config Release

# 4. Run automated sanity unit tests
ctest --test-dir build --output-on-failure

# 5. Launch TileWeaver
.\build\bin\TileWeaver.exe
```

For complete troubleshooting (missing DLLs, driver compatibility, sandbox restrictions), see [`docs/BUILD_AND_RUN_GUIDE.md`](docs/BUILD_AND_RUN_GUIDE.md).

---

## 💡 Key Architectural Features

1. **Procedural Multi-Complexity Scene Testbed:**
   - Ground plane ($36 \times 36$ units, 24 subdivisions).
   - 4 complexity tiers of parametric spheres: Low-Poly (160 tris), Mid-Poly (864 tris), High-Poly (3,456 tris), Ultra-Poly (10,240 tris).
   - Multiple cubes arranged at varying depths and heights.
2. **Dynamic Blinn-Phong Illumination:**
   - Real-time orbiting light source with adjustable orbital speed.
   - Dynamic ambient, diffuse, specular, and shininess uniforms.
   - Exact normal matrix transformation: $N = (M_{3\times3})^{-T}$.
3. **Exact Viewport Tiling:**
   - Subdivides viewports into $M \times N$ tiles (default $4 \times 4$).
   - Exact integer remainder distribution guarantees zero pixel gaps on non-divisible resolutions.
4. **Interactive ImGui Diagnostic Telemetry:**
   - Real-time framerate and frame time monitoring.
   - GPU hardware driver introspection (`glGetString(GL_RENDERER)`).
   - Live scene graph inspection displaying triangle counts per object.
   - Dynamic camera and lighting adjustment sliders.

---

## 📚 Complete Documentation Index

- **[Project Overview & Architecture](docs/PROJECT_OVERVIEW.md)**: Problem statement, motivation, and system objectives.
- **[Execution Flow & Pipeline Trace](docs/WORKING_AND_EXECUTION_FLOW.md)**: Numbered lifecycle from `main()` to buffer swap.
- **[Technical Implementation Guide](docs/TECHNICAL_IMPLEMENTATION.md)**: Mathematics of tiling, MVP transforms, Blinn-Phong lighting, and the Crop Matrix.
- **[File & Folder Architecture Guide](docs/FILE_AND_FOLDER_GUIDE.md)**: Exhaustive breakdown of every file, class, and method.
- **[Windows Build & Run Guide](docs/BUILD_AND_RUN_GUIDE.md)**: Installation, compilation, test execution, and troubleshooting.
- **[Project Presentation & Viva Guide](docs/PROJECT_PRESENTATION_GUIDE.md)**: 30s, 2m, and 5m speeches, plus a step-by-step live demo script.
- **[Comprehensive Viva Questions & Answers](docs/VIVA_QUESTIONS.md)**: 42 technical faculty questions covering OpenGL, math, and rendering.
- **[Experimental Results & Benchmarking](docs/EXPERIMENTAL_RESULTS.md)**: Pixel reduction proofs, PSNR/SSIM quality evaluation, and honest performance interpretation.
