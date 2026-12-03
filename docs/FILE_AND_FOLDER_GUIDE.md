# File and Folder Guide: TileWeaver

**Document Purpose:** Exhaustive repository reference detailing the exact structural layout, responsibility, interfaces, and dependencies of every source file in TileWeaver.

---

## 1. Directory Structure Overview

The repository is organized into distinct domain-specific directories under `src/`:

```
D:/Projects/cgvrel/TileWeaver/
├── CMakeLists.txt                # Build configuration and dependency acquisition
├── README.md                     # High-level project summary and quickstart
├── imgui.ini                     # Persisted Dear ImGui layout state
├── tileweaver.log                # Runtime diagnostic execution log sink
├── shaders/                      # GLSL 330 core shader source code
│   ├── basic.vert / basic.frag   # Fallback unlit color shaders
│   └── phong.vert / phong.frag   # Blinn-Phong lighting shaders with normal transform
├── src/                          # Primary C++17 source code
│   ├── main.cpp                  # Program entry point, event loop, frame coordination
│   ├── analysis/                 # Image and complexity metrics
│   │   ├── QualityMetrics.hpp    # QualityMetrics struct & PSNR/SSIM declarations
│   │   └── QualityMetrics.cpp    # C++17 PSNR and 8x8 luminance SSIM implementation
│   ├── graphics/                 # Low-level OpenGL & platform abstractions
│   │   ├── Camera.hpp / .cpp     # 6-DOF FPS Camera (View & Projection matrices)
│   │   ├── GeometryGenerator.hpp # Procedural generators (Terrain, SkyDome, Lake, Cylinder, Cone, Torus, Cube, Sphere)
│   │   ├── GeometryGenerator.cpp # Vertex calculation & tessellation algorithms
│   │   ├── Mesh.hpp / .cpp       # OpenGL VAO, VBO, EBO wrapper, AABB bounds & draw calls
│   │   ├── Shader.hpp / .cpp     # GLSL compilation, linking, and uniform dispatch
│   │   └── Window.hpp / .cpp     # GLFW window creation, event polling, and GLAD setup
│   ├── rendering/                # Scene orchestration and render interfaces
│   │   ├── Renderer.hpp          # Base abstract rendering interface
│   │   ├── RenderObject.hpp      # Scene node structures, materials, complexity tiers
│   │   ├── RenderObject.cpp      # Model matrix transformation calculation
│   │   └── SceneRenderer.hpp/.cpp# Lakeside Village scene, per-tile FBO passes & compositing
│   ├── tiling/                   # Viewport tiling, complexity & TCS logic
│   │   ├── Tile.hpp              # Tile data structures, quality & complexity enums
│   │   └── TileManager.hpp / .cpp# Grid partitioner, AABB complexity scoring, EMA TCS, Foveal mode
│   ├── ui/                       # Immediate-mode user interface
│   │   └── UIManager.hpp / .cpp  # Dear ImGui dashboard (Telemetry, Tiles & TCS, Camera, Lighting, Scene)
│   └── utils/                    # Common diagnostic and logging utilities
│       └── Logger.hpp / .cpp     # Thread-safe console & file logger
├── tests/                        # Automated unit testing suite
│   └── test_sanity.cpp           # C++17, GLM, Camera, Transform, and Tile unit tests
├── third_party/                  # Vendored dependencies
│   └── glad/                     # OpenGL 3.3 Core Profile loader
│       ├── include/glad/glad.h   # Modern OpenGL function declarations
│       ├── include/KHR/          # Khronos platform type definitions
│       └── src/glad.c            # Function pointer loader implementation
└── docs/                         # Technical documentation and presentation guides
```

---

## 2. Component Dependency Architecture

```mermaid
graph TD
    Main["src/main.cpp"]
    Window["Graphics::Window"]
    Camera["Graphics::Camera"]
    SceneRenderer["Rendering::SceneRenderer"]
    TileManager["Tiling::TileManager"]
    UIManager["UI::UIManager"]
    Logger["Utils::Logger"]
    Shader["Graphics::Shader"]
    Mesh["Graphics::Mesh"]
    GeomGen["Graphics::GeometryGenerator"]
    RenderObject["Rendering::RenderObject"]
    Tile["Tiling::Tile"]
    GLAD["third_party/glad"]
    GLFW["GLFW 3.4 (FetchContent)"]
    GLM["GLM 1.0.1 (FetchContent)"]
    ImGui["Dear ImGui (FetchContent)"]

    Main --> Window
    Main --> Camera
    Main --> SceneRenderer
    Main --> UIManager
    Main --> Logger
    Main --> GLAD
    Main --> GLFW

    Window --> GLFW
    Window --> GLAD
    Window --> Logger

    Camera --> GLM

    SceneRenderer --> Shader
    SceneRenderer --> RenderObject
    SceneRenderer --> GeomGen
    SceneRenderer --> Camera
    SceneRenderer --> Logger

    RenderObject --> Mesh
    RenderObject --> GLM

    Mesh --> GLAD
    Mesh --> GLM

    GeomGen --> Mesh
    GeomGen --> GLM

    Shader --> GLAD
    Shader --> GLM
    Shader --> Logger

    TileManager --> Tile
    TileManager --> GLM

    UIManager --> Camera
    UIManager --> SceneRenderer
    UIManager --> ImGui
    UIManager --> GLFW
    UIManager --> Logger
```

---

## 3. Detailed File-by-File Technical Breakdown

### `src/main.cpp`
- **Purpose:** Application orchestration, main loop timing, input delegation, and frame synchronization.
- **Key Functions:**
  - `int main(int argc, char* argv[])`: Initializes subsystems in order, enters the rendering loop, and performs orderly teardown.
  - `static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset)`: Intercepts mouse wheel events to zoom the camera, respecting ImGui mouse capture.
- **Collaborators:** Coordinates `Graphics::Window`, `UI::UIManager`, `Graphics::Camera`, `Rendering::SceneRenderer`, and `Utils::Logger`.
- **Pipeline Stage:** Master coordinator.

---

### Folder: `src/graphics/`

#### `src/graphics/Window.hpp` & `Window.cpp`
- **Purpose:** Manages the GLFW window lifecycle, context creation, and event dispatching.
- **Key Classes / Structs:**
  - `struct WindowConfig`: Configuration struct holding width, height, title, VSync, and OpenGL version numbers.
  - `class Window`: Manages `GLFWwindow*` handle, framebuffers sizes, event polling, and buffer swaps.
- **Key Functions:**
  - `bool initialize()`: Configures GLFW hints, creates the native window, binds the context, and calls `gladLoadGLLoader`.
  - `void pollEvents()`: Invokes `glfwPollEvents()`.
  - `void swapBuffers()`: Invokes `glfwSwapBuffers()`.
- **Collaborators:** Used by `main.cpp`. Calls GLFW and GLAD.

#### `src/graphics/Camera.hpp` & `Camera.cpp`
- **Purpose:** Implements a 6-Degrees-of-Freedom (6-DOF) First-Person Shooter (FPS) camera.
- **Key Classes / Structs:**
  - `enum class CameraMovement`: `Forward`, `Backward`, `Left`, `Right`, `Up`, `Down`.
  - `class Camera`: Stores Cartesian position, Front, Up, Right vectors, and Euler angles (Yaw, Pitch, Zoom/FOV).
- **Key Functions:**
  - `glm::mat4 getViewMatrix() const`: Computes $V = \text{lookAt}(\vec{P}, \vec{P} + \vec{F}, \vec{U})$.
  - `glm::mat4 getProjectionMatrix(float aspect, float near, float far) const`: Computes perspective matrix $P$.
  - `void processKeyboard(CameraMovement dir, float deltaTime)`: Translates camera along local basis vectors.
  - `void processMouseMovement(float xoffset, float yoffset)`: Adjusts yaw and pitch with clamping at $[-89^\circ, 89^\circ]$.
- **Collaborators:** Used by `main.cpp`, `SceneRenderer`, and `UIManager`.

#### `src/graphics/Shader.hpp` & `Shader.cpp`
- **Purpose:** Encapsulates GLSL shader program compilation, linking, validation, and uniform dispatch.
- **Key Classes / Structs:**
  - `class Shader`: Manages `GLuint m_programId`.
- **Key Functions:**
  - `bool loadFromFile(const std::string& vPath, const std::string& fPath)`: Reads disk files, compiles, and links.
  - `bool loadFromSource(const std::string& vSrc, const std::string& fSrc)`: Compiles shaders directly from C-strings.
  - `void setMat4(...)`, `setVec3(...)`, `setFloat(...)`, `setBool(...)`: Dispatches typed uniforms via `glUniform*`.
- **Collaborators:** Used by `SceneRenderer`.

#### `src/graphics/Mesh.hpp` & `Mesh.cpp`
- **Purpose:** Encapsulates GPU vertex and index buffer objects for indexed triangle rendering.
- **Key Classes / Structs:**
  - `struct Vertex`: 11-float layout: `position` (vec3), `normal` (vec3), `texCoords` (vec2), `color` (vec3).
  - `class Mesh`: Owns `GLuint m_vao, m_vbo, m_ebo`. Move-only semantic prevents duplicate GPU handle deletion.
- **Key Functions:**
  - `void setupMesh(...)`: Generates and uploads VBO and EBO data; binds attribute pointers.
  - `void draw() const`: Binds VAO and calls `glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, 0)`.
- **Collaborators:** Used by `RenderObject` and `GeometryGenerator`.

#### `src/graphics/GeometryGenerator.hpp` & `GeometryGenerator.cpp`
- **Purpose:** Procedurally generates standard geometric primitives with mathematically exact normals and UVs.
- **Key Functions:**
  - `createPlane(float width, float depth, int subdivisions)`: Generates a subdivided floor grid.
  - `createCube(float size)`: Generates a 24-vertex unit cube with independent face normals.
  - `createSphere(float radius, int rings, int sectors)`: Parametrically tessellates a UV sphere with configurable triangle counts.
- **Collaborators:** Used by `SceneRenderer::setupSceneGeometries()`.

---

### Folder: `src/rendering/`

#### `src/rendering/Renderer.hpp`
- **Purpose:** Abstract base class defining the standard rendering lifecycle (`initialize`, `beginFrame`, `render`, `endFrame`, `shutdown`).
- **Collaborators:** Inherited by `SceneRenderer`.

#### `src/rendering/RenderObject.hpp` & `RenderObject.cpp`
- **Purpose:** Defines 3D scene entity components, materials, transforms, and geometric complexity classifications.
- **Key Classes / Structs:**
  - `enum class MeshComplexity`: `Low`, `Medium`, `High`, `Ultra`.
  - `struct Material`: Ambient, diffuse, specular vectors, and shininess float.
  - `struct LightSource`: Position, color, intensities, orbit animation toggle, and speed.
  - `struct RenderObject`: Name, type, shared mesh pointer, position, rotation, scale, color, material, complexity tier.
- **Key Functions:**
  - `glm::mat4 getModelMatrix() const`: Computes $M = T \cdot R \cdot S$ in GLM column-major order.
- **Collaborators:** Used by `SceneRenderer` and `UIManager`.

#### `src/rendering/SceneRenderer.hpp` & `SceneRenderer.cpp`
- **Purpose:** Orchestrates 3D scene objects, light physics, and rasterization passes.
- **Key Classes / Structs:**
  - `struct SceneStatistics`: Aggregates total objects, vertices, triangles, and complexity tier breakdowns.
  - `class SceneRenderer`: Owns Phong shader, dynamic light source, shared mesh cache, and object collection.
- **Key Functions:**
  - `bool initialize()`: Compiles Phong shaders and instantiates all 10 scene objects.
  - `void update(float deltaTime)`: Updates light orbit physics and object auto-rotations.
  - `void renderScene(const Camera& camera, float aspect)`: Uploads light, camera, and material uniforms; draws all objects.
  - `SceneStatistics getStatistics() const`: Computes live triangle and vertex totals.
- **Collaborators:** Used by `main.cpp` and `UIManager`.

---

### Folder: `src/tiling/`

#### `src/tiling/Tile.hpp`
- **Purpose:** Fundamental data structures for viewport partitioning and complexity classification.
- **Key Classes / Structs:**
  - `enum class TileQuality`: `Low`, `Medium`, `High`, `Ultra`.
  - `enum class ComplexityClass`: `Low`, `Medium`, `High`.
  - `struct Tile`: Integer pixel bounds $(x, y, w, h)$, floating-point center, normalized bounds in $[0, 1]$, quality level, estimated complexity.
  - `struct TileGridConfig`: Grid dimensions (`columns`, `rows`, `viewportWidth`, `viewportHeight`).
- **Collaborators:** Used by `TileManager` and test suites.

#### `src/tiling/TileManager.hpp` & `TileManager.cpp`
- **Purpose:** Computes the mathematical 2D tile partition over arbitrary viewport dimensions.
- **Key Functions:**
  - `void generateTiles()`: Computes base width/height and assigns remainder pixels to edge tiles.
  - `void onResize(uint32_t newWidth, uint32_t newHeight)`: Regenerates tiles when the window is resized.
- **Collaborators:** Used by `main.cpp` and test suites.

---

### Folder: `src/analysis/`

#### `src/analysis/QualityMetrics.hpp`
- **Purpose:** Data structure storing visual quality evaluation and performance metrics.
- **Key Structs:**
  - `struct QualityMetrics`: Stores Peak Signal-to-Noise Ratio (`psnr`), Structural Similarity Index (`ssim`), render time (`renderTimeMs`), active tile count, and quality distribution histogram (`qualityDistribution[4]`).
- **Collaborators:** Consumed by performance monitoring modules.

---

### Folder: `src/ui/`

#### `src/ui/UIManager.hpp` & `UIManager.cpp`
- **Purpose:** Manages the Dear ImGui immediate-mode user interface.
- **Key Classes / Structs:**
  - `struct UIData`: Clear color, navigation help toggle, demo window toggle, grid configuration.
  - `class UIManager`: Manages ImGui lifecycle and rendering.
- **Key Functions:**
  - `void render(...)`: Assembles the 4-tab control dashboard (Telemetry, Camera, Lighting, Scene Objects).
- **Collaborators:** Used by `main.cpp`. Inspects `Camera` and `SceneRenderer`.

---

### Folder: `src/utils/`

#### `src/utils/Logger.hpp` & `Logger.cpp`
- **Purpose:** High-performance, thread-safe diagnostic logger with ANSI terminal coloring and file persistence.
- **Key Macros:**
  - `TW_LOG_INFO(...)`, `TW_LOG_WARN(...)`, `TW_LOG_ERROR(...)`, `TW_LOG_DEBUG(...)`.
- **Collaborators:** Globally utilized across all modules.

---

### Folder: `tests/`

#### `tests/test_sanity.cpp`
- **Purpose:** Verification suite for C++17 language features, GLM matrix transformations, Camera view/projection math, RenderObject model matrix generation, and Tile bounds integrity.
- **Collaborators:** Compiled into standalone `TileWeaverTests.exe` executed via CTest.

