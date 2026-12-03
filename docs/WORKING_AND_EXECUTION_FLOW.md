# Working and Execution Flow: TileWeaver

**Document Purpose:** Detailed technical trace of the runtime execution flow in TileWeaver, from program launch to the presentation of the final composite frame on the display.

---

## 1. High-Level Execution Pipeline

The execution of TileWeaver follows an explicit, ordered sequence across three primary phases:

```mermaid
flowchart TD
    subgraph INIT ["Phase A: Initialization"]
        A1["1. Application Entry (main.cpp)"] --> A2["2. Logger Initialization (Utils::Logger)"]
        A2 --> A3["3. Window & OpenGL Context Creation (Graphics::Window, GLFW)"]
        A3 --> A4["4. GLAD Function Pointer Loading (glad.c)"]
        A4 --> A5["5. Dear ImGui Initialization (UI::UIManager)"]
        A5 --> A6["6. 6-DOF Camera Setup (Graphics::Camera)"]
        A6 --> A7["7. Scene Geometry & Shader Compilation (Rendering::SceneRenderer)"]
        A7 --> A8["8. OpenGL State Configuration (glEnable Depth Testing)"]
        A8 --> A9["9. Tile Grid Generation (Tiling::TileManager)"]
    end

    subgraph LOOP ["Phase B: Per-Frame Rendering Loop (while !window.shouldClose)"]
        B1["10. Delta Time & Clock Query (glfwGetTime)"] --> B2["11. Event Polling (glfwPollEvents)"]
        B2 --> B3["12. User Navigation & Input Handling (WASD, Q/E, F, Mouse Drag)"]
        B3 --> B4["13. Dynamic Scene Physics & Light Orbit (SceneRenderer::update)"]
        B4 --> B5["14. Per-Tile AABB Complexity Scoring & TCS EMA (TileManager)"]
        B5 --> B6["15. Adaptive Per-Tile FBO Passes + Crop Matrix (SceneRenderer)"]
        B6 --> B7["16. Seamless Textured-Quad Compositing & GL_TIME_ELAPSED Readback"]
        B7 --> B8["17. Dear ImGui Telemetry & Tiles/TCS Overlay (UIManager)"]
        B8 --> B9["18. Double-Buffer Swap (Window::swapBuffers)"]
    end

    subgraph SHUTDOWN ["Phase C: Shutdown & Cleanup"]
        C1["19. Loop Exit"] --> C2["20. Scene & Mesh Destruction (SceneRenderer::shutdown)"]
        C2 --> C3["21. ImGui Context Destruction (UIManager::shutdown)"]
        C3 --> C4["22. Window & Context Destruction (Window::shutdown, glfwTerminate)"]
    end

    INIT --> LOOP
    LOOP --> SHUTDOWN
```

---

## 2. Step-by-Step Technical Execution Trace

### Step 1: Application Entry Point
- **What happens:** The operating system launches the executable, entering `int main(int argc, char* argv[])` in `src/main.cpp`.
- **Why required:** Initializes the C++ runtime and orchestrates subsystem bootstrapping.
- **Source File / Component:** `src/main.cpp`.
- **Inputs:** Command line arguments (`argc`, `argv`).
- **Outputs:** Application return code (`0` for clean exit, non-zero for fatal error).
- **Next Step:** Transitions to logger initialization.

### Step 2: Diagnostic Logger Initialization
- **What happens:** The singleton logger is initialized with an active logging threshold (`LogLevel::Debug`) and an output file destination (`tileweaver.log`).
- **Why required:** Ensures all subsequent subsystem events, hardware queries, shader compilation logs, and warnings are recorded to both the console and persistent disk storage.
- **Source File / Component:** `src/utils/Logger.hpp`, `src/utils/Logger.cpp` (`Utils::Logger::getInstance()`).
- **Mechanism:** Thread-safe singleton with mutex protection, formatted timestamps, colored ANSI console output, and file stream sink.
- **Inputs:** Log level enum (`Utils::LogLevel::Debug`), log file name (`"tileweaver.log"`).
- **Outputs:** Created/truncated log file and formatted startup banner.
- **Next Step:** Window configuration and context creation.

### Step 3: GLFW Window & OpenGL 3.3 Core Context Creation
- **What happens:** GLFW is initialized via `glfwInit()`. Window hints request an OpenGL 3.3 Core Profile context (`GLFW_CONTEXT_VERSION_MAJOR = 3`, `GLFW_CONTEXT_VERSION_MINOR = 3`, `GLFW_OPENGL_PROFILE = GLFW_OPENGL_CORE_PROFILE`, `GLFW_OPENGL_FORWARD_COMPAT = GL_TRUE`). A 1280×720 window is instantiated, and `glfwMakeContextCurrent(window)` binds the context to the main thread. VSync is enabled via `glfwSwapInterval(1)`.
- **Why required:** OpenGL is an abstract specification with no built-in windowing or input mechanisms. GLFW bridges the operating system window manager with OpenGL context creation.
- **Source File / Component:** `src/graphics/Window.hpp`, `src/graphics/Window.cpp` (`Graphics::Window::initialize()`).
- **Inputs:** `Graphics::WindowConfig` (1280×720, title, vsync=true, OpenGL 3.3).
- **Outputs:** Valid `GLFWwindow*` handle and active OpenGL rendering context.
- **Next Step:** GLAD function loader initialization.

### Step 4: OpenGL Function Pointer Loading via GLAD
- **What happens:** `gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)` queries the GPU driver to resolve function pointers for all modern OpenGL 3.3 functions (e.g., `glGenVertexArrays`, `glCompileShader`, `glUniformMatrix4fv`).
- **Why required:** On Windows, the default `opengl32.dll` only exports OpenGL 1.1 primitives. Modern function pointers must be queried dynamically from the installed graphics driver at runtime.
- **Source File / Component:** `third_party/glad/src/glad.c`, `src/graphics/Window.cpp`.
- **Inputs:** GLFW process address loader `glfwGetProcAddress`.
- **Outputs:** Fully populated GLAD dispatch table; verified hardware driver strings.
- **Next Step:** ImGui user interface initialization.

### Step 5: Dear ImGui Diagnostics System Setup
- **What happens:** Dear ImGui context is created (`ImGui::CreateContext()`). The dark theme is applied (`ImGui::StyleColorsDark()`). Platform and renderer backends are initialized (`ImGui_ImplGlfw_InitForOpenGL` and `ImGui_ImplOpenGL3_Init("#version 330")`).
- **Why required:** Provides an immediate-mode diagnostic overlay to visualize framerate, hardware specifications, camera parameters, light coordinates, and scene complexity without needing third-party debugging tools.
- **Source File / Component:** `src/ui/UIManager.hpp`, `src/ui/UIManager.cpp` (`UI::UIManager::initialize()`).
- **Inputs:** `GLFWwindow*` pointer, GLSL version string `"#version 330"`.
- **Outputs:** Initialized ImGui IO context, fonts, and GPU shader pipeline for 2D UI quads.
- **Next Step:** Camera initialization.

### Step 6: 6-DOF FPS Camera Initialization
- **What happens:** A `Graphics::Camera` instance is constructed at world coordinates $(0.0, 4.0, 10.0)$ with an up vector of $(0, 1, 0)$, yaw of $-90.0^\circ$ (looking along the negative Z-axis), and pitch of $-15.0^\circ$. Scroll wheel callback is chained between GLFW and ImGui.
- **Why required:** Establishes the viewer's position in 3D world space and generates the camera View Matrix ($V$) and Perspective Projection Matrix ($P$).
- **Source File / Component:** `src/graphics/Camera.hpp`, `src/graphics/Camera.cpp`.
- **Inputs:** Initial vectors (position, up, yaw, pitch).
- **Outputs:** Initialized Camera object with default Euler angles and Cartesian directional vectors.
- **Next Step:** Scene geometry and shader creation.

### Step 7: 3D Scene Geometry & Shader Compilation
- **What happens:** `Rendering::SceneRenderer::initialize()` is invoked:
  1. The Blinn-Phong GLSL shaders (`shaders/phong.vert`, `shaders/phong.frag`) are loaded, compiled, and linked into an OpenGL shader program.
  2. Procedural meshes are generated via `Graphics::GeometryGenerator`:
     - Ground plane (36×36 units, 24 subdivisions).
     - Unit cube (12 triangles).
     - 4 tiers of parametric UV spheres:
       - Low-Poly (8 rings × 10 sectors: 160 triangles).
       - Mid-Poly (18 rings × 24 sectors: 864 triangles).
       - High-Poly (36 rings × 48 sectors: 3,456 triangles).
       - Ultra-Poly (64 rings × 80 sectors: 10,240 triangles).
  3. Meshes upload vertex attributes (Position, Normal, UV, Color) into GPU Vertex Buffer Objects (VBOs) and index data into Element Buffer Objects (EBOs) bound to Vertex Array Objects (VAOs).
  4. 10 structured `RenderObject` instances are configured with distinct materials, transforms, and colors.
- **Why required:** Populates GPU memory with all scene geometry and lighting shaders before the main render loop begins.
- **Source File / Component:** `src/rendering/SceneRenderer.cpp`, `src/graphics/GeometryGenerator.cpp`, `src/graphics/Mesh.cpp`, `src/graphics/Shader.cpp`.
- **Inputs:** Parametric geometry dimensions, shader files or embedded fallback code.
- **Outputs:** GPU-resident VAOs, VBOs, EBOs, compiled program ID, and the object list `m_objects`.
- **Next Step:** Global OpenGL pipeline configuration.

### Step 8: OpenGL Pipeline State Configuration
- **What happens:** Global depth testing is enabled:
  ```cpp
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  ```
- **Why required:** Without depth buffering, fragments would be drawn in arbitrary submission order, causing distant geometry to overwrite foreground geometry.
- **Source File / Component:** `src/main.cpp`.
- **Next Step:** Viewport tiling partition initialization.

### Step 9: Viewport Tiling Partition Initialization
- **What happens:** The `Tiling::TileManager` calculates the grid structure (default: 4 columns × 4 rows across 1280×720 pixels). It generates 16 discrete `Tile` instances, computing their pixel bounds $[x, x + w) \times [y, y + h)$ and normalized coordinates $[0, 1]^2$.
- **Why required:** Defines the spatial foundation for viewport subdivision and regional complexity allocation.
- **Source File / Component:** `src/tiling/TileManager.cpp`, `src/tiling/Tile.hpp`.
- **Inputs:** `TileGridConfig` (cols=4, rows=4, width=1280, height=720).
- **Outputs:** Populated vector of 16 `Tile` structures with exact pixel bounds.
- **Next Step:** Entering the per-frame render loop.

---

### Step 10: Delta Time Calculation & Event Polling
- **What happens:** At the beginning of each frame iteration in `while (!window.shouldClose())`:
  1. `glfwGetTime()` provides high-precision wall-clock time; `deltaTime = currentFrameTime - lastFrameTime` is computed.
  2. `window.pollEvents()` invokes `glfwPollEvents()` to process OS messages, key presses, and mouse movements.
- **Why required:** Ensures smooth, frame-rate independent camera movement and responsiveness to user window interactions.
- **Source File / Component:** `src/main.cpp`, `src/graphics/Window.cpp`.

### Step 11: Keyboard and Mouse Input Processing
- **What happens:** Key states are queried (`glfwGetKey` for W, A, S, D, Q, E). If ImGui does not request keyboard capture (`!io.WantCaptureKeyboard`), the camera position is updated:
  $$\vec{P}_{new} = \vec{P}_{old} + \vec{D} \cdot speed \cdot \Delta t$$
  When the Right Mouse Button is held and not over an ImGui window, mouse deltas $(\Delta x, \Delta y)$ adjust camera yaw and pitch.
- **Why required:** Gives the user full 6-DOF interactive exploration of the 3D scene.
- **Source File / Component:** `src/main.cpp`, `src/graphics/Camera.cpp`.

### Step 12: Scene Physics and Light Animation Update
- **What happens:** `sceneRenderer.update(deltaTime)` is called:
  1. The point light orbits around the scene:
     $$X = R \cos(\theta), \quad Z = R \sin(\theta), \quad Y = Y_0 + A \sin(2\theta)$$
  2. Scene objects with `autoRotate = true` update their rotation Euler angles.
- **Why required:** Introduces dynamic specular highlights, shifting surface normals, and varying visual complexity across frames.
- **Source File / Component:** `src/rendering/SceneRenderer.cpp` (`SceneRenderer::update`).

### Step 13: Viewport Clearance
- **What happens:** The main framebuffer dimensions are queried (`window.getFramebufferWidth()`, `window.getFramebufferHeight()`). `glViewport(0, 0, fbWidth, fbHeight)` configures the rasterizer canvas. `glClearColor(...)` sets the background color, and `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)` resets color and depth buffers.
- **Why required:** Prepares an empty canvas for the new frame; clears depth values to $1.0$ (maximum distance).
- **Source File / Component:** `src/main.cpp`.

### Step 14: 3D Scene Rasterization Pass
- **What happens:** `sceneRenderer.renderScene(camera, aspectRatio)` executes:
  1. Activates the Phong shader program (`glUseProgram`).
  2. Uploads the View matrix $V$ (`camera.getViewMatrix()`), Perspective Projection matrix $P$ (`camera.getProjectionMatrix(aspectRatio)`), and camera eye position $\vec{E}$ (`uViewPos`).
  3. Uploads dynamic light uniforms (position, color, ambient, diffuse, specular intensities).
  4. Iterates over all 10 `RenderObject` instances:
     - Computes the Model matrix $M = T \cdot R \cdot S$.
     - Computes the normal matrix $N = (M_{3\times3})^{-T}$.
     - Uploads material properties (ambient, diffuse, specular, shininess, base color).
     - Calls `mesh->draw()`, which binds the object's VAO and executes `glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, 0)`.
- **Why required:** Renders all 3D scene objects with accurate perspective, occlusion, and Phong illumination into the backbuffer.
- **Source File / Component:** `src/rendering/SceneRenderer.cpp`, `src/graphics/Mesh.cpp`, `src/graphics/Shader.cpp`.

### Step 15: Dear ImGui Interface Assembly
- **What happens:** `uiManager.beginFrame()` starts a new ImGui frame. `uiManager.render(uiData, camera, sceneRenderer, width, height)` constructs:
  - Navigation help overlay.
  - Telemetry tab (framerate, frame-time, OpenGL GPU vendor).
  - Camera control tab (position drag sliders, FOV, sensitivity, speed).
  - Lighting tab (orbit toggle, light position, RGB color picker, intensities).
  - Scene objects tab (hierarchy table, triangle counts, geometric complexity tiers).
- **Why required:** Transforms diagnostic engine states into interactive, human-readable visual panels.
- **Source File / Component:** `src/ui/UIManager.cpp`.

### Step 16: UI Rasterization Pass
- **What happens:** `uiManager.endFrame()` invokes `ImGui::Render()`, generating optimized vertex and index buffers for 2D UI elements. `ImGui_ImplOpenGL3_RenderDrawData(...)` executes draw calls to composite the UI over the rendered 3D scene.
- **Why required:** Blends the interactive UI controls on top of the rendered 3D viewport.
- **Source File / Component:** `src/ui/UIManager.cpp`, `backends/imgui_impl_opengl3.cpp`.

### Step 17: Double-Buffer Swap and Frame Presentation
- **What happens:** `window.swapBuffers()` calls `glfwSwapBuffers(m_window)`. The front buffer (currently displayed on the monitor) and back buffer (just rendered into) are exchanged.
- **Why required:** Modern graphics hardware utilizes double-buffering to eliminate screen tearing, ensuring the user only sees completely rendered frames.
- **Source File / Component:** `src/graphics/Window.cpp`.

### Step 18: Resource Deallocation on Shutdown
- **What happens:** When `window.shouldClose()` becomes true (user clicks window close button or sends close signal):
  1. `sceneRenderer.shutdown()` clears objects and resets shared mesh pointers, freeing GPU VAOs, VBOs, and EBOs.
  2. `uiManager.shutdown()` destroys the ImGui OpenGL3/GLFW backends and context.
  3. `window.shutdown()` destroys the GLFW window handle and calls `glfwTerminate()`.
  4. The logger writes the clean termination banner.
- **Why required:** Guarantees zero resource leaks and orderly detachment of GPU driver memory before process termination.
- **Source File / Component:** `src/main.cpp`, `src/rendering/SceneRenderer.cpp`, `src/ui/UIManager.cpp`, `src/graphics/Window.cpp`.

