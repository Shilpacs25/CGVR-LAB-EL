# Comprehensive Viva and Technical Interview Questions: TileWeaver

**Document Purpose:** At least 40 rigorous technical questions and answers designed to prepare you for faculty viva voce examinations, technical project defenses, and computer graphics interviews.

---

## Category 1: Computer Graphics & Pipeline Fundamentals

### Q1: What is the primary difference between immediate mode and modern core profile OpenGL?
**Answer:** Immediate mode (OpenGL 1.x/2.x) used fixed-function pipelines (`glBegin()`, `glEnd()`, `glVertex3f()`) where vertex data was transmitted individually from the CPU to GPU every frame, creating severe CPU-GPU bus bottlenecks. Modern OpenGL 3.3 Core Profile completely deprecates the fixed-function pipeline; vertex data is buffered directly in GPU VRAM using Vertex Buffer Objects (VBOs), and all vertex and fragment transformations are executed via programmable GLSL shaders.

### Q2: What is the Graphics Rendering Pipeline?
**Answer:** The graphics pipeline is the sequence of steps that transforms 3D geometric primitives into 2D pixels on a screen:
1. **Vertex Specification:** Application feeds vertex buffers to the GPU.
2. **Vertex Shader:** Transforms 3D vertex positions from Model space to Clip space ($MVP$).
3. **Primitive Assembly:** Vertices are grouped into geometric primitives (e.g., triangles).
4. **Rasterization:** Primitives are converted into discrete pixel fragments; vertex attributes are interpolated across the triangle surface.
5. **Fragment Shader:** Evaluates lighting, textures, and colors for each fragment.
6. **Per-Sample Operations (Tests & Blending):** Depth test, stencil test, and alpha blending determine if the fragment is written to the framebuffer.

### Q3: What is the purpose of Depth Testing, and how does it work?
**Answer:** Depth testing (Z-buffering) solves the hidden surface removal problem. For every fragment, its normalized depth value $z \in [0, 1]$ is compared against the value stored in the depth buffer at that pixel location. If `glDepthFunc(GL_LESS)` is active and the fragment's $z$ is smaller than the stored depth, the fragment passes, its color is written to the color buffer, and the depth buffer is updated. Otherwise, the fragment is discarded.

### Q4: What is Double Buffering, and why is it essential?
**Answer:** In single buffering, drawing directly to the screen buffer causes flickering and screen tearing because the monitor displays the buffer while the GPU is halfway through drawing. Double buffering uses two memory buffers: the **Front Buffer** (currently read by the display) and the **Back Buffer** (where the GPU renders the next frame). Once rendering finishes, `glfwSwapBuffers()` swaps the pointers, ensuring only completely rendered frames are ever displayed.

### Q5: What is VSync, and how does `glfwSwapInterval(1)` affect it?
**Answer:** VSync (Vertical Synchronization) synchronizes buffer swaps with the monitor's refresh rate (e.g., 60 Hz or 144 Hz). Calling `glfwSwapInterval(1)` instructs the GPU driver to wait for the monitor's vertical blanking interval before swapping buffers, eliminating horizontal screen tearing and capping framerates to the display refresh rate.

---

## Category 2: OpenGL, GLFW, and GLAD

### Q6: What is GLFW, and what role does it play in TileWeaver?
**Answer:** OpenGL is strictly an API specification for rendering; it has no built-in capability to create an operating system window, receive mouse clicks, or create an OpenGL context. GLFW is a lightweight C library that handles cross-platform window creation, input polling (keyboard, mouse drag, scroll wheel), and OpenGL context initialization.

### Q7: What is GLAD, and why can't we just `#include <GL/gl.h>` on Windows?
**Answer:** On Windows, the default system header `<GL/gl.h>` and `opengl32.dll` only provide functions up to OpenGL version 1.1. Modern OpenGL functions (like `glGenBuffers` or `glCompileShader`) must be queried dynamically at runtime from the graphics driver using function pointers (`wglGetProcAddress`). GLAD generates the function pointer loading code so we can call modern OpenGL functions transparently.

### Q8: What does OpenGL 3.3 Core Profile enforce?
**Answer:** The Core Profile disables all backwards-compatible, deprecated features (like `glMatrixMode`, `glLoadIdentity`, display lists, and client-side vertex arrays). It enforces that all rendering must use programmable shaders and Vertex Array Objects.

### Q9: What happens if an application requests an OpenGL version unsupported by the GPU driver?
**Answer:** `glfwCreateWindow()` fails and returns `nullptr`. In `Graphics::Window::initialize()`, TileWeaver checks for this condition, logs a fatal error using `TW_LOG_ERROR`, and exits cleanly instead of crashing.

---

## Category 3: Buffers (VAO, VBO, EBO) & Shaders

### Q10: What is the difference between a VAO, a VBO, and an EBO?
**Answer:**
- **VBO (Vertex Buffer Object):** A GPU memory buffer that stores raw vertex data (positions, normals, texture coordinates, colors).
- **EBO (Element Buffer Object) / IBO:** A GPU memory buffer that stores indices defining which vertices form each triangle, eliminating duplicate vertex storage.
- **VAO (Vertex Array Object):** An OpenGL state container that remembers the associations between vertex attributes and the active VBO/EBO. Binding a VAO immediately restores all attribute pointers and buffer bindings with a single API call.

### Q11: Explain the memory layout of the `Vertex` struct in TileWeaver.
**Answer:** In `src/graphics/Mesh.hpp`, `struct Vertex` contains:
```cpp
struct Vertex {
    glm::vec3 position;  // 3 floats (12 bytes), offset 0
    glm::vec3 normal;    // 3 floats (12 bytes), offset 12
    glm::vec2 texCoords; // 2 floats (8 bytes),  offset 24
    glm::vec3 color;     // 3 floats (12 bytes), offset 32
};
```
Total stride is $12 + 12 + 8 + 12 = 44$ bytes. In `Mesh::setupMesh()`, `glVertexAttribPointer` maps these offsets to shader locations 0, 1, 2, and 3.

### Q12: Why does the `Mesh` class implement Move Semantics and delete the Copy Constructor?
**Answer:** A `Mesh` manages GPU resource handles (`m_vao`, `m_vbo`, `m_ebo`). If a `Mesh` were copied by value, both copies would hold the same integer IDs; when the first copy goes out of scope, its destructor would call `glDeleteVertexArrays` and `glDeleteBuffers`, invalidating the GPU buffers for the remaining copy (double deletion bug). Deleting the copy constructor and providing move semantics (`Mesh(Mesh&&)`) transfers ownership safely.

### Q13: How does TileWeaver compile shaders and detect compilation errors?
**Answer:** In `src/graphics/Shader.cpp`:
1. `glCreateShader()` creates vertex/fragment shader handles.
2. `glShaderSource()` attaches the GLSL source code, and `glCompileShader()` compiles it.
3. `glGetShaderiv(shader, GL_COMPILE_STATUS, &success)` checks compilation.
4. If it fails, `glGetShaderInfoLog()` retrieves the GPU driver's compilation error log, which `TW_LOG_ERROR` outputs to the console and `tileweaver.log`.

---

## Category 4: Mathematical Transformations (MVP Pipeline)

### Q14: Explain the order of matrix multiplication in the MVP pipeline.
**Answer:** In column-major math (GLM / OpenGL convention):
$$\vec{v}_{clip} = P \cdot V \cdot M \cdot \vec{v}_{local}$$
Because matrix multiplication associates from right to left:
1. $M \cdot \vec{v}_{local}$ transforms local coordinates into World Space.
2. $V \cdot (M \vec{v})$ transforms world coordinates into Camera/Eye Space.
3. $P \cdot (V M \vec{v})$ transforms camera coordinates into Homogeneous Clip Space.

### Q15: What is Perspective Division, and when does it occur?
**Answer:** In the vertex shader, the output `gl_Position` has 4 components $(x, y, z, w)$. Perspective division is performed automatically by GPU hardware immediately after the vertex shader:
$$x_{ndc} = \frac{x}{w}, \quad y_{ndc} = \frac{y}{w}, \quad z_{ndc} = \frac{z}{w}$$
Because $w = -z_{camera}$, vertices further from the camera have larger $w$ values, which scales down their $(x, y)$ coordinates, producing perspective foreshortening (distant objects appear smaller).

### Q16: Why cannot surface normals be transformed using the standard Model matrix?
**Answer:** If the Model matrix contains non-uniform scaling (e.g., stretching an object along $X$ by 2.0 while keeping $Y$ at 1.0), transforming surface normal vectors directly with $M$ causes them to lose their perpendicularity to the surface. To maintain orthogonality, normals must be transformed by the **Normal Matrix**, which is the transpose of the inverse of the upper-left $3 \times 3$ model matrix:
$$N = (M_{3\times3})^{-T}$$

### Q17: How does the FPS camera prevent Gimbal Lock?
**Answer:** In `Camera::processMouseMovement()`, the camera's pitch angle is clamped between $-89.0^\circ$ and $+89.0^\circ$. If the pitch reached $\pm 90.0^\circ$, the camera's directional vector would align directly with the global up vector $(0, 1, 0)$, causing the cross product $\vec{F} \times \vec{U}$ to degenerate to zero, losing one degree of rotational freedom (gimbal lock).

---

## Category 5: Illumination & Phong Shading

### Q18: What are the three components of the Blinn-Phong lighting model?
**Answer:**
1. **Ambient:** Simulates indirect, scattered background illumination; constant across the scene.
2. **Diffuse:** Simulates light scattering equally in all directions off a rough, matte surface; proportional to the cosine of the angle between surface normal and light direction ($\vec{N} \cdot \vec{L}$).
3. **Specular:** Simulates shiny reflections of the light source into the viewer's eye; proportional to the angle between the reflection vector and view direction ($\vec{V} \cdot \vec{R}$).

### Q19: What is the mathematical difference between Phong and Blinn-Phong specular reflection?
**Answer:**
- **Phong:** Uses the reflection vector $\vec{R} = \text{reflect}(-\vec{L}, \vec{N})$ and computes $(\vec{V} \cdot \vec{R})^\alpha$.
- **Blinn-Phong:** Computes the halfway vector $\vec{H} = \text{normalize}(\vec{L} + \vec{V})$ and computes $(\vec{N} \cdot \vec{H})^\alpha$. Blinn-Phong is computationally more efficient and produces more realistic highlights at grazing angles.

### Q20: Where is lighting calculated in TileWeaver: in the vertex shader or fragment shader?
**Answer:** In the **fragment shader** (per-pixel shading, also known as Phong shading). Gouraud shading calculates lighting in the vertex shader and interpolates colors across polygons, which produces jagged, distorted specular highlights on low-poly meshes. Per-pixel shading interpolates surface normals across the polygon and recalculates lighting equations at every fragment, yielding smooth, high-fidelity highlights.

---

## Category 6: Viewport Tiling & Remainder Distribution

### Q21: How does TileWeaver prevent black seams when screen resolution is not divisible by the grid count?
**Answer:** In `TileManager::generateTiles()`, integer division $W / C$ and $H / R$ leaves remainder pixels:
$$\text{remainderW} = W \pmod C, \quad \text{remainderH} = H \pmod R$$
TileWeaver adds these remainder pixels to the tiles in the last column ($c = C-1$) and last row ($r = R-1$). This guarantees that the sum of all tile widths equals $W$ exactly and the sum of all tile heights equals $H$ exactly.

### Q22: What data is stored in the `Tile` structure?
**Answer:** In `src/tiling/Tile.hpp`, each tile stores:
- `uint32_t id`: Unique sequential identifier ($0$ to $M \times N - 1$).
- `uint32_t x, y`: Pixel origin in screen space.
- `uint32_t width, height`: Physical pixel dimensions.
- `glm::vec2 center`: Floating-point centroid.
- `glm::vec4 normalized`: Bounds in normalized $[0, 1]$ coordinate space.
- `TileQuality quality`: Assigned quality level (`Low`, `Medium`, `High`, `Ultra`).
- `float estimatedComplexity`: Normalized complexity metric in $[0.0, 1.0]$.

---

## Category 7: Complexity Estimation & Quality Allocation

### Q23: Why should more complex tiles receive higher rendering resolution?
**Answer:** In human visual perception, high spatial frequencies (dense silhouette edges, high-contrast textures, tightly curved surfaces with shifting specular highlights) require high pixel sampling density to avoid aliasing and edge crawling. Low-complexity regions (empty sky or flat ground) have low spatial frequencies; rendering them at reduced resolution and bilinearly upscaling them introduces virtually zero perceptual distortion while saving substantial fragment shader invocations.

### Q24: What are the three resolution scales defined in TileWeaver?
**Answer:**
- **High Quality:** $s = 1.0$ ($100\%$ width, $100\%$ height $\to 100\%$ pixels).
- **Medium Quality:** $s = 0.75$ ($75\%$ width, $75\%$ height $\to 56.25\%$ pixels, saving **43.75%**).
- **Low Quality:** $s = 0.50$ ($50\%$ width, $50\%$ height $\to 25.00\%$ pixels, saving **75.00%**).

### Q25: How does a 75% resolution scale result in a 43.75% pixel reduction?
**Answer:** Total pixel count is a 2D area product ($W \times H$). When both width and height are scaled by $0.75$:
$$\text{Pixels}_{scaled} = (0.75 \cdot W) \times (0.75 \cdot H) = 0.5625 \cdot (W \cdot H)$$
The reduction is:
$$1.0 - 0.5625 = 0.4375 = 43.75\%$$

---

## Category 8: Crop Matrix & Multi-Resolution FBOs

### Q26: Why is a 2D Crop Matrix required when rendering an individual tile?
**Answer:** If you render a tile into a small framebuffer using the standard camera projection matrix, the camera's full field of view is rendered into that small tile. The Crop Matrix pre-transforms the projection matrix so that only the narrow frustum sub-cone passing through that specific tile's screen-space rectangle is mapped into NDC $[-1, 1]$.

### Q27: Why must the Crop Matrix preserve the Z and W components?
**Answer:** The crop transformation must only alter the screen-space window ($X$ and $Y$). If the Crop Matrix modified $Z$ or $W$:
1. Depth buffer values would be scaled or distorted, breaking depth testing between objects.
2. Non-linear perspective division ($z / w$) would be corrupted, causing vertices to pop or clip against the near/far planes improperly.
Setting rows 3 and 4 of the Crop Matrix to $[0, 0, 1, 0]$ and $[0, 0, 0, 1]$ ensures $Z$ and $W$ pass through completely unaltered.

### Q28: How does an OpenGL Framebuffer Object (FBO) work?
**Answer:** An FBO is an offscreen rendering target. Unlike the default window framebuffer provided by the OS, an application can create an FBO (`glGenFramebuffers`), attach a custom texture as a color buffer (`glFramebufferTexture2D`), attach a renderbuffer as a depth buffer (`glFramebufferRenderbuffer`), and redirect all subsequent draw calls into this offscreen texture by calling `glBindFramebuffer(GL_FRAMEBUFFER, fboId)`.

---

## Category 9: Compositing, PSNR, SSIM & Benchmarking

### Q29: What is PSNR, and how is it interpreted?
**Answer:** Peak Signal-to-Noise Ratio (PSNR) measures the pixel-level difference between an altered image and a reference image based on Mean Squared Error (MSE):
$$\text{PSNR} = 10 \cdot \log_{10}\left(\frac{\text{MAX}^2}{\text{MSE}}\right)$$
A higher PSNR indicates higher fidelity. When comparing an image to an identical copy, $\text{MSE} = 0$, resulting in $\text{PSNR} = \infty$. Typically, values above 35–40 dB indicate visual degradation is barely perceptible to human eyes.

### Q30: What is SSIM, and why is it superior to PSNR for graphics evaluation?
**Answer:** Structural Similarity Index (SSIM) evaluates image similarity based on three human visual perception factors: luminance, contrast, and structural correlation. While PSNR only computes raw pixel intensity differences, SSIM recognizes patterns and structures. SSIM ranges from $0.0$ to $1.0$, where $1.0$ represents identical structural quality.

### Q31: Why are warm-up frames necessary during benchmarking?
**Answer:** During initial startup frames, operating systems allocate memory, the GPU driver uploads shader bytecode, caches are cold, and background services may spike. Excluding the first 30–60 warm-up frames ensures that recorded timing samples reflect steady-state rendering performance rather than initialization jitter.

---

## Category 10: Tough Faculty / Viva Questions (The Critical 15)

### Q32: Why is this project necessary? Why not just upgrade the GPU?
**Answer:** In embedded systems, mobile devices, IoT devices, robotics, and low-cost laptops, upgrading the GPU is physically and economically impossible due to fixed silicon, strict thermal envelopes, and battery capacity limits. Software-level efficiency improvements that dynamically reduce rasterization load allow complex 3D visualizations to run on hardware that would otherwise experience severe frame drops.

### Q33: How is TileWeaver different from traditional LOD (Level of Detail)?
**Answer:** Traditional geometric LOD swaps mesh models (e.g., swapping a 10,000-triangle mesh for a 500-triangle mesh) based on distance from the camera. TileWeaver operates on the **viewport rasterization domain**, scaling fragment shading resolution per screen region. LOD and TileWeaver are complementary: LOD reduces vertex processing, while TileWeaver reduces fragment fill-rate.

### Q34: Is this the same as hardware tile-based rendering used in mobile GPUs (TBDR)?
**Answer:** No. Hardware Tile-Based Deferred Rendering (TBDR, found in PowerVR or Apple Silicon) divides the screen into small $16 \times 16$ pixel on-chip SRAM cache tiles at the silicon architecture level to save memory bandwidth. TileWeaver is a **software-level rendering architecture** implemented via standard OpenGL 3.3. It divides the screen into macro-tiles (e.g., $320 \times 180$) and dynamically changes the rasterization resolution of each tile.

### Q35: Why use tiles instead of rendering the entire screen at a lower resolution and upscaling?
**Answer:** Global resolution scaling (such as lowering 1080p to 720p across the whole screen) degrades the entire image uniformly, blurring UI text, silhouette edges, and fine specular highlights. Tiling allows high-detail focal regions to retain 100% native sharpness while restricting downscaling only to simple, background, or empty regions.

### Q36: Does reducing rendered pixels always improve FPS?
**Answer:** No. In computer graphics, reducing pixel count only improves FPS if the application is **fill-rate bound (fragment shader / memory bandwidth bottlenecked)**. If the application is CPU-bound (e.g., too many draw calls or CPU complexity calculation overhead) or vertex-bound, reducing fragment resolution will not increase framerate and can even reduce FPS slightly due to framebuffer binding and compositing overhead. Honest benchmarking must acknowledge this distinction.

### Q37: Why might lower-resolution tile rendering sometimes be slower than native rendering?
**Answer:** When you render $4 \times 4 = 16$ tiles separately:
1. The CPU must issue draw calls 16 times (once per tile).
2. The GPU must switch framebuffer bindings 16 times (`glBindFramebuffer`).
3. An additional compositing pass is required to blit or texture-map the 16 tiles back to the screen.
On simple scenes, the overhead of 16 framebuffer switches exceeds the rasterization time saved, making tiled rendering slower. Tiling only yields speedups when scenes have heavy fragment shaders and dense pixel fill workloads.

### Q38: How do you guarantee that tiles do not have visible seams or borders?
**Answer:** Seams occur due to two reasons:
1. **Fractional pixel gaps:** Solved by our `TileManager` integer remainder distribution, ensuring tile pixel boundaries align continuously.
2. **Frustum misalignment:** Solved by the Crop Matrix, which scales and translates the projection strictly in $X$ and $Y$ without altering perspective depth or $W$, ensuring that geometry rasterized across a boundary aligns to the exact same sub-pixel position in adjacent tiles.

### Q39: What happens when an object crosses tile boundaries?
**Answer:** In the standard pipeline, the scene is drawn with the tile's cropped projection matrix. The GPU's hardware primitive clipper automatically clips triangles against the tile frustum planes. The portion of the object inside Tile A is rasterized into Tile A's FBO; the portion inside Tile B is rasterized into Tile B's FBO. When composited, the two halves meet seamlessly.

### Q40: What happens when the window is resized?
**Answer:** In `src/tiling/TileManager.cpp`, `TileManager::onResize(newW, newH)` intercepts the new dimensions and recalculates all tile widths, heights, pixel offsets, and normalized coordinates. Tile framebuffers are reallocated to match the new dimensions.

### Q41: What happens if frame time increases dramatically (e.g., complex objects move on screen)?
**Answer:** The adaptive frame-time controller's rolling average exceeds the configured frame-time target ($t_{target}$). Once the target is exceeded for $K$ consecutive frames, the controller lowers the global quality cap (e.g., from High to Medium), capping the maximum resolution of all tiles to stabilize the framerate.

### Q42: What is your original contribution in this project?
**Answer:**
1. Built a complete, modern C++17 / OpenGL 3.3 Core rendering engine from scratch without legacy code.
2. Designed a procedural geometric complexity benchmark containing calibrated objects across 4 discrete complexity tiers (12 to 10,240 triangles).
3. Formulated and verified the mathematical Crop Matrix that preserves $Z$ and $W$ coordinates for seam-free sub-frustum rendering.
4. Implemented an exact integer remainder distribution algorithm ensuring zero pixel gaps across arbitrary screen resolutions.
5. Integrated live telemetry, lighting animation, camera controls, and scene graph inspection into an interactive Dear ImGui control dashboard.

