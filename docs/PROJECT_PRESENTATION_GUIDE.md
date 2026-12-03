# Project Presentation and Viva Guide: TileWeaver

**Document Purpose:** Complete oral presentation script and interactive demonstration walkthrough designed for academic evaluations, project vivas, and faculty demonstrations.

---

## 1. 30-Second Introduction (Elevator Pitch)

> "Respected Professor, my project is **TileWeaver: An Adaptive Tile-Based 3D Rendering System for Resource-Constrained Devices**.
> 
> Traditional 3D graphics engines rasterize the entire screen at a single, uniform resolution, wasting massive GPU computation on empty background space and simple surfaces.
> 
> TileWeaver solves this by mathematically partitioning the viewport into a grid of discrete tiles, evaluating the geometric complexity visible in each tile, and dynamically allocating rendering quality where it matters most. High-detail regions receive full resolution, while simple regions are scaled down, reducing rasterization overhead while preserving visual fidelity.
> 
> The system is built from scratch in C++17 using modern OpenGL 3.3 Core Profile, with zero reliance on deprecated fixed-function pipelines."

---

## 2. 2-Minute Project Presentation Speech

> "Good morning, Professor. Today I am presenting **TileWeaver**, an adaptive 3D graphics rendering engine designed specifically for hardware platforms with limited GPU fill-rate and memory bandwidth, such as mobile chips, embedded systems, and integrated GPUs.
> 
> In conventional forward rendering, the entire viewport—say 1280 by 720 pixels—is treated as a single monolithic block. Every single fragment must execute the fragment shader, calculating surface normals, lighting vectors, and specular highlights. In a typical 3D game or simulation, large portions of the screen show flat ground, plain walls, or empty sky. Shading all these low-detail pixels at 100% native resolution wastes computational cycles and battery power.
> 
> TileWeaver introduces an adaptive, tile-based rendering pipeline:
> 
> First, our **TileManager** divides the viewport into a configurable 2D grid—for instance, 4 by 4 tiles. It uses an exact integer remainder distribution algorithm to guarantee that there are zero gaps or seams, even on non-divisible screen resolutions.
> 
> Second, our 3D scene is a procedurally generated **Lakeside Village** with clearly separated spatial complexity: a gradient sky and distant clouds (Very Low), rolling hills and an animated lake (Low), four cottages with roofs, fences, and a cobblestone pathway (Medium), a dense 68-tree pine forest (High), and an ornate central stone fountain (Ultra-High).
> 
> Third, the engine projects object bounding boxes into screen space to score per-tile complexity, applies **Temporal Complexity Smoothing (TCS)** via an Exponential Moving Average ($\alpha_{\text{slow}} = 0.15$, $\alpha_{\text{fast}} = 0.60$) to prevent quality flickering, renders each tile into its own scaled FBO (`0.50x`, `0.75x`, or `1.00x`) using an exact crop projection matrix, and composites them seamlessly. It also includes an optional **Foveal Priority Mode** (`F` key) and live **PSNR/SSIM** + `GL_TIME_ELAPSED` GPU benchmarking.
> 
> Finally, our interactive **Dear ImGui dashboard** displays real-time FPS, CPU and GPU frame times, pixel reduction percentage, per-tile TCS scores and quality switches, and full scene controls.
> 
> Everything you see is written cleanly in modern C++17 and OpenGL 3.3 Core Profile, fully adhering to modern shader-based graphics programming."

---

## 3. Detailed 5-Minute Comprehensive Presentation Speech

*(Use this when the teacher asks you to explain the complete project in detail from slides or the board).*

### Section 1: Problem Statement and Motivation (1 minute)
> "In real-time computer graphics, rasterization fill-rate and memory bandwidth are the primary bottlenecks on resource-constrained devices. When rendering a 3D scene at full HD, millions of fragment shader invocations occur every second. However, human visual perception is foveated and contrast-driven: our eyes notice geometric silhouettes, dense tessellation, and high-frequency specular highlights, but we barely notice minor resolution reductions on flat, homogeneous surfaces or empty backgrounds.
> 
> Traditional rendering engines treat the screen uniformly: whether a pixel shows a high-poly character or a plain concrete floor, both consume identical shading resources. Our motivation is to break this uniformity and allocate GPU power proportionally to visual complexity."

### Section 2: Proposed TileWeaver Architecture (1.5 minutes)
> "To achieve this, TileWeaver implements a 4-stage modular pipeline:
> 
> 1. **Viewport Partitioning:** The screen is divided into $M \times N$ tiles. For example, a $1280 \times 720$ canvas is partitioned into 16 tiles of $320 \times 180$ pixels. If the resolution is not divisible by the grid size, our `TileManager` calculates remainder pixels and distributes them to boundary tiles, ensuring mathematically exact coverage with zero seams.
> 2. **Procedural Geometry and Lighting:** Our `SceneRenderer` generates 10 structured 3D entities. We procedurally construct parametric spheres across 4 complexity tiers: Low-poly with 160 triangles, Mid-poly with 864 triangles, High-poly with 3,456 triangles, and Ultra-poly with 10,240 triangles. We implement a dynamic Blinn-Phong lighting model with orbiting light physics, ambient, diffuse, and specular components.
> 3. **Complexity and Quality Mapping:** The system analyzes the projected triangle count and vertex density per tile. High-complexity tiles are assigned full resolution ($1.0$), medium-complexity tiles are assigned a $0.75$ scale (giving a 43.75% pixel reduction), and low-complexity tiles receive a $0.50$ scale (giving a 75% pixel reduction).
> 4. **Projection Crop Matrix:** When rendering an individual tile into an offscreen framebuffer, we multiply the perspective projection matrix by a custom 2D Crop Matrix. This matrix scales and translates the frustum in $X$ and $Y$ while strictly preserving the $Z$ and $W$ coordinates, maintaining mathematically identical depth testing and perspective division across all tiles."

### Section 3: Technical Implementation and OpenGL Standards (1.5 minutes)
> "Architecturally, TileWeaver strictly follows modern OpenGL 3.3 Core Profile standards:
> - All vertex coordinates are passed via Vertex Buffer Objects (VBOs) and Element Buffer Objects (EBOs) bound to Vertex Array Objects (VAOs).
> - All transformations—Model, View, Projection, and the inverse-transpose Normal Matrix—are computed using GLM column-major conventions and passed as uniforms to GLSL 330 core shaders.
> - The camera is a true 6-Degrees-of-Freedom system with Euler angle clamping to prevent gimbal lock.
> - The UI is integrated via Dear ImGui, providing complete real-time diagnostic control without affecting the underlying OpenGL state."

### Section 4: Current Status and Future Scope (1 minute)
> "Currently, the foundation of TileWeaver is fully implemented and operational: windowing, modern OpenGL 3.3 context, procedural multi-tier geometry, Blinn-Phong lighting, camera mechanics, tile grid mathematics, and diagnostic telemetry.
> 
> The next phase of development expands the offscreen Framebuffer Object (FBO) pooling and automated image quality verification using OpenCV SSIM and PSNR to quantitatively prove that adaptive tiling saves fragment shading work while preserving perceived visual quality.
> 
> Thank you, Professor. I would be pleased to demonstrate the live application."

---

## 4. Live Application Demonstration Walkthrough

Follow this exact sequence during your practical demonstration:

| Step | Action in Application | What Appears on the Screen | What You Should Say to the Teacher | Technical Mechanism Demonstrated |
| :---: | :--- | :--- | :--- | :--- |
| **1** | Launch `TileWeaver.exe` from PowerShell. | Application window opens at 1280×720 with 3D scene and ImGui dashboard. | "Notice that the application initializes cleanly at 1280×720 with an OpenGL 3.3 Core Profile context. The console log outputs all subsystem steps." | Modern OpenGL 3.3 Core Profile initialization via GLAD & GLFW. |
| **2** | Point to the 3D scene objects. | Ground plane, multiple cubes, and 4 colored spheres visible. | "Here is our 3D testbed. Notice the 4 spheres: Red is low-poly, Green is medium-poly, Blue is high-poly, and Gold is an ultra-poly sphere with over 10,000 triangles. They are placed at varying depths to test depth testing." | Procedural geometry generation (`Graphics::GeometryGenerator`) & 4 complexity tiers. |
| **3** | Click the **"Scene Objects"** tab in the ImGui control center. | A hierarchical table appears listing all 10 objects, their types, triangle counts, and complexity tiers. | "Our UI reflects the live scene hierarchy. We have over 14,000 triangles in total. The table displays the exact polygon count of each entity." | Scene graph aggregation (`SceneRenderer::getStatistics()`) and ImGui table rendering. |
| **4** | Click the **"Lighting"** tab. Observe the moving light and sliders. | The light orbits around the scene; specular highlights glide across the spheres. | "We have an animated point light executing an orbital path in real time. We can adjust ambient, diffuse, and specular intensities dynamically using these sliders." | Blinn-Phong lighting model, uniform uploads, normal matrix transformations. |
| **5** | Hold **Right Mouse Button** and drag to rotate the view. Press **W, A, S, D, Q, E**. | The camera orbits and flies smoothly through the 3D space. | "The camera is a full 6-DOF FPS camera. Pitch is clamped to $\pm 89^\circ$ to prevent gimbal lock, and view updates are frame-rate independent via delta-time integration." | Euler angle camera mathematics ($V = \text{lookAt}(\vec{P}, \vec{P}+\vec{F}, \vec{U})$). |
| **6** | Scroll the mouse wheel inside the 3D viewport, then scroll over the ImGui panel. | Viewport zooms in/out (FOV changes). Inside ImGui, the panel scrolls without altering camera FOV. | "Notice callback chaining: when the mouse hovers over an ImGui window, `io.WantCaptureMouse` is true, so mouse wheel events scroll the UI rather than accidentally zooming the 3D camera." | GLFW callback chaining and input arbitration. |
| **7** | Click the **"Telemetry"** tab. Point to Framerate and Frame Time. | Live FPS (e.g., 60.0 FPS with VSync) and GPU hardware vendor name. | "The telemetry tab queries OpenGL driver strings directly via `glGetString(GL_RENDERER)`. It displays real-time framerate and frame time." | Hardware driver introspection and performance monitoring. |
| **8** | Point to the "Tile Partitioning Architecture" section. | Shows tile configuration and modules ready for adaptive scaling. | "Here is our tile partitioning foundation. The `TileManager` divides this 1280×720 canvas into a 4×4 grid of 320×180 tiles, calculating exact pixel offsets with zero seam gaps." | Viewport grid partitioning math (`Tiling::TileManager`). |

