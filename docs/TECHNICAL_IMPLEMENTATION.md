# Technical Implementation Guide: TileWeaver

**Document Purpose:** In-depth technical, mathematical, and algorithmic documentation of the core computer graphics mechanisms in TileWeaver.

---

## 1. Viewport Tiling Mechanics

### Simple Explanation
Imagine taking a large rectangular window and using a ruler to draw a grid over it, creating 16 smaller window panes (e.g., 4 rows by 4 columns). Each small pane knows its exact starting pixel coordinate and how many pixels wide and tall it is.

### Technical Explanation
The viewport of dimension $W \times H$ pixels is partitioned into a discrete 2D grid of $C$ columns and $R$ rows. Because integer division $W / C$ and $H / R$ often produces remainders when screen resolutions are not perfectly divisible by the grid dimensions, simple division leaves unassigned edge pixels (black gaps). TileWeaver solves this by calculating the base dimensions using integer truncation and distributing the remainder pixels explicitly to the final row and column.

### Mathematical Formulation
For column index $c \in [0, C-1]$ and row index $r \in [0, R-1]$:
$$\text{baseTileWidth} = \left\lfloor \frac{W}{C} \right\rfloor, \quad \text{remainderW} = W \pmod C$$
$$\text{baseTileHeight} = \left\lfloor \frac{H}{R} \right\rfloor, \quad \text{remainderH} = H \pmod R$$

The pixel coordinates and dimensions for tile $(c, r)$ are:
$$x = c \cdot \text{baseTileWidth}$$
$$y = r \cdot \text{baseTileHeight}$$
$$\text{width}(c) = \begin{cases} \text{baseTileWidth} + \text{remainderW}, & \text{if } c = C - 1 \\ \text{baseTileWidth}, & \text{otherwise} \end{cases}$$
$$\text{height}(r) = \begin{cases} \text{baseTileHeight} + \text{remainderH}, & \text{if } r = R - 1 \\ \text{baseTileHeight}, & \text{otherwise} \end{cases}$$

Normalized Device Coordinates (NDC) or normalized texture space coordinates in $[0, 1]$ are computed as:
$$\text{normX}_1 = \frac{x}{W}, \quad \text{normX}_2 = \frac{x + \text{width}}{W}, \quad \text{normY}_1 = \frac{y}{H}, \quad \text{normY}_2 = \frac{y + \text{height}}{H}$$

### Numerical Example
Consider a viewport of $W = 1280, H = 720$ with a $4 \times 4$ grid ($C = 4, R = 4$):
- $\text{baseTileWidth} = 1280 / 4 = 320$, $\text{remainderW} = 0$.
- $\text{baseTileHeight} = 720 / 4 = 180$, $\text{remainderH} = 0$.
- Tile $(0, 0)$: $x = 0, y = 0, \text{width} = 320, \text{height} = 180$.
- Tile $(3, 3)$: $x = 960, y = 540, \text{width} = 320, \text{height} = 180$.
- Total covered pixels: $16 \times (320 \times 180) = 921,600 = 1280 \times 720$ (100% exact coverage).

Now consider an odd viewport $W = 1023, H = 767$ with $C = 4, R = 4$:
- $\text{baseTileWidth} = \lfloor 1023 / 4 \rfloor = 255$, $\text{remainderW} = 3$.
- $\text{baseTileHeight} = \lfloor 767 / 4 \rfloor = 191$, $\text{remainderH} = 3$.
- Columns $0, 1, 2$ get width $255$. Column $3$ gets $255 + 3 = 258$.
- $255 + 255 + 255 + 258 = 1023$ pixels (zero pixel gap).

### Source Location
- `src/tiling/Tile.hpp`: `struct Tile`, `struct TileGridConfig`.
- `src/tiling/TileManager.cpp`: `TileManager::generateTiles()`.

### Advantages & Limitations
- **Advantages:** Zero pixel seams, exact coverage for any resolution, deterministic integer math.
- **Limitations:** The boundary tiles may be slightly larger by a few pixels on non-divisible resolutions, causing negligible fractional scale differences.

---

## 2. Geometric Transformations and MVP Pipeline

### Simple Explanation
In 3D graphics, an object is modeled in its own local coordinates. To display it on your flat 2D screen, its vertices must undergo three transformations: position it in the world, look at it through the camera lens, and project it into 2D perspective space.

### Technical Explanation
TileWeaver strictly uses OpenGL's column-major matrix conventions implemented via GLM. A vertex position in local object space $\vec{v}_{local} = (x, y, z, 1)^T$ undergoes three successive matrix multiplications:
$$\vec{v}_{clip} = P \cdot V \cdot M \cdot \vec{v}_{local}$$

1. **Model Matrix ($M$):** Transforms local vertex coordinates to World Space:
   $$M = T(\vec{p}) \cdot R(\theta_x, \theta_y, \theta_z) \cdot S(\vec{s})$$
   where $T$ is translation, $R$ is rotation (from Euler angles via pitch, yaw, roll), and $S$ is non-uniform scale.
2. **View Matrix ($V$):** Transforms World Space coordinates to Camera (Eye) Space:
   $$V = \begin{bmatrix} R_x & R_y & R_z & -\vec{R} \cdot \vec{E} \\ U_x & U_y & U_z & -\vec{U} \cdot \vec{E} \\ -F_x & -F_y & -F_z & \vec{F} \cdot \vec{E} \\ 0 & 0 & 0 & 1 \end{bmatrix}$$
   where $\vec{E}$ is camera eye position, $\vec{F}$ is normalized forward vector, $\vec{R} = \text{normalize}(\vec{F} \times \vec{U}_{world})$ is right vector, and $\vec{U} = \vec{R} \times \vec{F}$ is true up vector.
3. **Projection Matrix ($P$):** Projects Camera Space into Clip Space with perspective division:
   $$P = \begin{bmatrix} \frac{1}{\tan(\text{fov}/2) \cdot \text{aspect}} & 0 & 0 & 0 \\ 0 & \frac{1}{\tan(\text{fov}/2)} & 0 & 0 \\ 0 & 0 & -\frac{f + n}{f - n} & -\frac{2fn}{f - n} \\ 0 & 0 & -1 & 0 \end{bmatrix}$$
   where $n$ is near clipping plane ($0.1$), $f$ is far plane ($150.0$), $\text{fov}$ is vertical field-of-view in radians, and $\text{aspect} = W / H$.
4. **Normal Matrix ($N$):** Normals cannot be transformed by non-uniform scale or translation. The normal matrix is the inverse transpose of the upper-left $3 \times 3$ model matrix:
   $$N = (M_{3\times3})^{-T}$$

### Source Location
- `src/graphics/Camera.cpp`: `Camera::getViewMatrix()`, `Camera::getProjectionMatrix()`.
- `src/rendering/RenderObject.cpp`: `RenderObject::getModelMatrix()`.
- `src/rendering/SceneRenderer.cpp`: `SceneRenderer::renderScene()`.

---

## 3. Illumination Model: Blinn-Phong Shading

### Simple Explanation
Light hits an object in three ways: general ambient background light, directional diffuse light that scatters off rough surfaces, and a bright specular spotlight reflecting directly into the camera.

### Technical Explanation
TileWeaver implements the full Phong illumination model inside `shaders/phong.vert` and `shaders/phong.frag`. For each rasterized fragment:
$$I_{total} = I_{ambient} + I_{diffuse} + I_{specular}$$

1. **Ambient Component:**
   $$I_{ambient} = k_a \cdot C_{light} \cdot M_{ambient} \cdot C_{base}$$
   where $k_a$ is ambient intensity uniform, $C_{light}$ is light color, $M_{ambient}$ is material ambient coefficient, and $C_{base}$ is object surface color.
2. **Diffuse Component (Lambertian Reflection):**
   $$\vec{L} = \text{normalize}(\vec{P}_{light} - \vec{P}_{frag}), \quad \vec{N} = \text{normalize}(\vec{N}_{frag})$$
   $$I_{diffuse} = \max(\vec{N} \cdot \vec{L}, 0.0) \cdot k_d \cdot C_{light} \cdot M_{diffuse} \cdot C_{base}$$
3. **Specular Component (Phong Reflection):**
   $$\vec{V} = \text{normalize}(\vec{P}_{cam} - \vec{P}_{frag}), \quad \vec{R} = \text{reflect}(-\vec{L}, \vec{N}) = -\vec{L} + 2(\vec{N} \cdot \vec{L})\vec{N}$$
   $$I_{specular} = \left(\max(\vec{V} \cdot \vec{R}, 0.0)\right)^{\alpha} \cdot k_s \cdot C_{light} \cdot M_{specular}$$
   where $\alpha$ is material shininess exponent (e.g., $16.0$ to $128.0$), controlling highlight tightness.

### Source Location
- `shaders/phong.vert`, `shaders/phong.frag`.
- Embedded strings `fallbackPhongVert`, `fallbackPhongFrag` in `src/rendering/SceneRenderer.cpp`.

---

## 4. Complexity Estimation Architecture

### Concept
To assign rendering quality adaptively, the system must evaluate how computationally intensive each tile's visible contents are. 

### Geometric Feature Extraction & Screen-Space Projection
Each tile's complexity score $S \in [0.0, 1.0]$ is computed in `TileManager::updateComplexityAndQuality()` by projecting each non-sky `RenderObject`'s 8 local AABB corners into clip space via $MVP = P \cdot V \cdot M$:
1. **Frustum Culling:** Objects with all 8 corners behind the near plane ($w \le 0.001$) or outside a single frustum plane are skipped.
2. **Screen-Space Overlap:** Clamped NDC coordinates are mapped to $[0, 1]^2$, and the overlap fraction between the object's screen-space AABB and each tile's normalized bounds is computed.
3. **Weighted Accumulation & Normalization:** Each overlapping tile accumulates $\text{triangles} \times \text{weight} \times \text{overlapFraction}$ (with `Terrain`/`Water` weighted at $0.15$ and `Fountain` at $1.50$), then normalized by $\max_i(\text{raw}_i)$ into $[0.0, 1.0]$ and stored in `Tile::estimatedComplexity`.

### Temporal Complexity Smoothing (TCS)
To prevent quality flickering when complexity fluctuates around classification thresholds ($0.33$ and $0.66$), TileWeaver applies an Exponential Moving Average (EMA):
$$\text{smoothed}[i] = \alpha \cdot \text{current}[i] + (1 - \alpha) \cdot \text{previous}[i]$$
Camera movement is detected by comparing the current and previous $4 \times 4$ view matrices ($\max |\Delta V_{rc}| > 10^{-4}$):
- **Camera Moving:** $\alpha = \text{ALPHA\_FAST} = 0.60$ (rapid adaptation to new viewpoints).
- **Scene Stable:** $\alpha = \text{ALPHA\_SLOW} = 0.15$ (strong hysteresis against minor oscillations).

### Tile Crop Projection Matrix
For tile $i$ with normalized bounds $[u_0, u_1] \times [v_0, v_1]$, the NDC sub-rectangle is $[2u_0 - 1, 2u_1 - 1] \times [2v_0 - 1, 2v_1 - 1]$. `SceneRenderer::computeTileCropMatrix()` constructs:
$$C = \begin{bmatrix} \frac{2}{w} & 0 & 0 & -\frac{\text{ndcRight} + \text{ndcLeft}}{w} \\ 0 & \frac{2}{h} & 0 & -\frac{\text{ndcTop} + \text{ndcBottom}}{h} \\ 0 & 0 & 1 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix}, \quad P_{\text{tile}} = C \cdot P_{\text{full}}$$
where $w = \text{ndcRight} - \text{ndcLeft}$ and $h = \text{ndcTop} - \text{ndcBottom}$. This preserves exact perspective and depth values across tile boundaries.

### Source Data Structures
- `src/tiling/Tile.hpp`: `TileQuality`, `Tile::estimatedComplexity`, `Tile::smoothedComplexity`, `Tile::resolutionScale`, `Tile::qualityTransitions`.
- `src/tiling/TileManager.cpp`: `TileManager::updateComplexityAndQuality()`, `TileManager::classifyComplexity()`, `TileManager::applyEMA()`.
- `src/rendering/SceneRenderer.cpp`: `SceneRenderer::computeTileCropMatrix()`, `SceneRenderer::ensureTileRenderTargets()`.

---

## 5. Adaptive Quality Allocation & Frame-Time Adaptation

### Quality Level Definitions and Resolution Scales
The system defines 3 discrete quality operational tiers:
- **High Quality:** Native resolution scale $s = 1.0$ (100% dimensions $\to$ 100% pixels).
- **Medium Quality:** Resolution scale $s = 0.75$ (75% dimensions $\to 0.75^2 = 56.25\%$ pixels, a **43.75% reduction**).
- **Low Quality:** Resolution scale $s = 0.50$ (50% dimensions $\to 0.50^2 = 25.00\%$ pixels, a **75.00% reduction**).

### Complexity Mapping Policy
In an adaptive visual system, computational resources follow visual detail:
- High geometric complexity ($S \ge 0.66$) $\to$ **High Quality** ($s = 1.0$).
- Moderate geometric complexity ($0.33 \le S < 0.66$) $\to$ **Medium Quality** ($s = 0.75$).
- Low/empty complexity ($S < 0.33$) $\to$ **Low Quality** ($s = 0.50$).

### Frame-Time Closed-Loop Feedback & Hysteresis
To prevent thermal throttling or frame drops on resource-constrained devices, a frame-time adaptation controller monitors execution time:
1. **Rolling Average:** A moving window of recent frame times:
   $$\bar{t}_{frame} = \frac{1}{N} \sum_{i=1}^N t_i$$
2. **Quality Cap Degradation:** If $\bar{t}_{frame} > t_{target} + \delta_{high}$ for $K$ consecutive frames, the global quality cap decreases:
   $$\text{Cap} = \min(\text{Cap}, \text{Medium})$$
   All per-tile assignments are clamped by this ceiling:
   $$\text{Quality}_{final}(i) = \min(\text{Quality}_{complexity}(i), \text{Cap})$$
3. **Hysteresis Prevention:** To prevent oscillation between quality levels, upgrading the cap requires:
   $$\bar{t}_{frame} < t_{target} - \delta_{low}$$
   and a minimum dwell time (e.g., $1.0$ second) before allowing another change.

---

## 6. Multi-Resolution Framebuffers & The Crop Matrix

### Why a Separate Framebuffer Object (FBO)?
When rendering a tile at reduced resolution (e.g., scale $s = 0.50$), OpenGL cannot simply render into part of the screen buffer because rasterization occurs at the screen buffer's fixed physical resolution. Instead:
1. An offscreen Framebuffer Object (FBO) is bound (`glBindFramebuffer(GL_FRAMEBUFFER, fbo)`).
2. A color texture is attached (`GL_COLOR_ATTACHMENT0`) sized to $(w_{tile} \cdot s) \times (h_{tile} \cdot s)$.
3. A depth renderbuffer (`GL_DEPTH_ATTACHMENT`) is attached with identical scaled dimensions.
4. `glViewport(0, 0, w_{tile} \cdot s, h_{tile} \cdot s)` restricts fragment generation to the reduced resolution.

### The Crop Matrix Formulation
If we render the scene with the normal projection matrix $P$ into a tile's FBO, the entire scene would be squeezed into that tiny tile! To render *only the frustum sub-region* corresponding to that tile, the projection matrix is pre-multiplied by a 2D Crop Matrix $C$:
$$P_{tile} = C \cdot P$$

For a tile whose normalized viewport coordinates are $x \in [L, R]$ and $y \in [B, T]$ (where $0 \le L < R \le 1$ and $0 \le B < T \le 1$), the corresponding Normalized Device Coordinates (NDC) are:
$$x_{ndc} \in [2L - 1, 2R - 1], \quad y_{ndc} \in [2B - 1, 2T - 1]$$
Let:
$$l = 2L - 1, \quad r = 2R - 1, \quad b = 2B - 1, \quad t = 2T - 1$$

The crop matrix maps the box $[l, r] \times [b, t]$ to standard NDC $[-1, 1] \times [-1, 1]$:
$$C = \begin{bmatrix} \frac{2}{r - l} & 0 & 0 & -\frac{r + l}{r - l} \\ 0 & \frac{2}{t - b} & 0 & -\frac{t + b}{t - b} \\ 0 & 0 & 1 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix}$$

**Critical Mathematical Property:** Notice row 3 and row 4 are identical to the identity matrix ($[0, 0, 1, 0]$ and $[0, 0, 0, 1]$). This preserves the $Z$ and $W$ coordinates exactly, ensuring that depth testing, non-linear perspective depth division ($z_{ndc} = z_{clip} / w_{clip}$), and perspective-correct interpolation are unmodified!

---

## 7. Tile Compositing

Once all $M \times N$ tiles are rendered into their respective FBO textures:
1. The default screen framebuffer is bound (`glBindFramebuffer(GL_FRAMEBUFFER, 0)`).
2. `glViewport(0, 0, W, H)` is restored.
3. For each tile, a textured 2D quad covering screen rectangle $[x, x + w) \times [y, y + h)$ is rasterized using linear filtering (`GL_LINEAR`), or `glBlitFramebuffer` transfers pixels directly with automatic hardware bilinear upscaling.
4. Because each tile's crop matrix mapped exactly to its physical pixel boundary, the reconstructed image aligns seamlessly across borders.

---

## 8. Software Adaptive Tile Rendering vs. Hardware TBDR

It is essential to distinguish TileWeaver from mobile GPU hardware architectures:
- **Hardware Tile-Based Deferred Rendering (TBDR):** Present in PowerVR, ARM Mali, and Apple Silicon GPUs. The GPU hardware itself splits the screen into $16 \times 16$ pixel cache tiles in on-chip SRAM to minimize external memory bandwidth. The developer has no direct software control over individual tile resolutions.
- **TileWeaver Software Adaptive Tiling:** An application-level software rendering architecture implemented via standard OpenGL 3.3. It partitions the screen into macro-tiles (e.g., $320 \times 180$ pixels) and dynamically alters the rasterization resolution per tile based on scene content complexity.

