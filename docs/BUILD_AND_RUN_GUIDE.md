# Build and Run Guide: TileWeaver

**Document Purpose:** Complete, step-by-step instructions for configuring, building, testing, and running TileWeaver on a Windows workstation.

---

## 1. Prerequisites and Software Requirements

Before building TileWeaver, ensure the following software is installed on your Windows machine:

1. **Operating System:** Windows 10 or Windows 11 (64-bit).
2. **C++ Compiler:**
   - **MinGW-w64 GCC:** Version 11.0 or higher supporting C++17 (e.g., WinLibs POSIX UCRT distribution), **OR**
   - **Microsoft Visual C++ (MSVC):** Visual Studio 2019 or Visual Studio 2022 with the "Desktop development with C++" workload.
3. **Build Generator:**
   - **Ninja** (recommended for rapid builds), or CMake default (Visual Studio Generator / MinGW Makefiles).
4. **CMake:** Version 3.20 or newer. Verify by opening PowerShell and running:
   ```powershell
   cmake --version
   ```
5. **Graphics Hardware & Driver:** A GPU supporting **OpenGL 3.3 Core Profile** or higher (Intel HD/UHD Graphics 4000+, NVIDIA GeForce 400 series+, AMD Radeon HD 5000 series+). Ensure manufacturer graphics drivers are installed.

---

## 2. Dependencies and Automated Acquisition

TileWeaver uses CMake's `FetchContent` module to automatically download, configure, and compile its third-party C++ libraries during the CMake configuration step. You do **not** need to manually download or install these:

| Dependency | Version | Acquisition Method | Purpose |
| :--- | :--- | :--- | :--- |
| **GLFW** | 3.4 | CMake FetchContent | Cross-platform window creation, input polling, OpenGL context creation. |
| **GLM** | 1.0.1 | CMake FetchContent | Header-only OpenGL mathematics library (vectors, matrices, quaternions). |
| **Dear ImGui** | v1.91.8 | CMake FetchContent | Immediate-mode graphical user interface and telemetry overlay. |
| **GLAD** | 3.3 Core | Vendored in `third_party/glad/` | Modern OpenGL function pointer loader. |
| **OpenCV** | Optional | System `find_package` | Used for advanced image quality metrics (PSNR, SSIM). Optional. |

---

## 3. Step-by-Step Build Instructions

Open Windows PowerShell or Command Prompt, then execute the following commands in order:

### Step 1: Open the Project Directory
```powershell
cd D:\Projects\cgvrel\TileWeaver
```

### Step 2: Configure the Project via CMake
Generate the build system using the Ninja generator in Release configuration:
```powershell
cmake -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release
```
*What this does:*
- Inspects the system compiler and validates C++17 support.
- Automatically fetches GLFW 3.4, GLM 1.0.1, and Dear ImGui from GitHub.
- Configures static library targets (`glad`, `glfw`, `imgui`) and executable targets (`TileWeaver`, `TileWeaverTests`).
- Writes the build configuration into the `build/` directory.

*(Alternative for Visual Studio users):*
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
```

### Step 3: Compile the Project
Compile the application and test binaries:
```powershell
cmake --build build --config Release
```
*What this does:*
- Compiles all C/C++ source files.
- Links `TileWeaver.exe` and `TileWeaverTests.exe`.
- Automatically executes CMake POST_BUILD commands:
  - Deploys `shaders/` and `assets/` into `build/bin/`.
  - On MinGW, copies `libwinpthread-1.dll` to `build/bin/` so the executable runs standalone.

### Step 4: Run the Automated Unit Tests
Run CTest to verify math, camera, transform, and tile partition logic:
```powershell
ctest --test-dir build --output-on-failure
```
*Expected Output:*
```
Test project D:/Projects/cgvrel/TileWeaver/build
    Start 1: SanityCheck
1/1 Test #1: SanityCheck ......................   Passed    0.10 sec

100% tests passed, 0 tests failed out of 1
```

### Step 5: Launch TileWeaver
Run the compiled executable:
```powershell
.\build\bin\TileWeaver.exe
```

---

## 4. How to Verify Successful Execution

When `TileWeaver.exe` launches successfully, you should observe:
1. **Application Window:** A 1280×720 window titled `"TileWeaver - Adaptive Tile-Based 3D Rendering (OpenGL 3.3 Core)"`.
2. **3D Scene Viewport:**
   - A large checkerboard ground plane.
   - 4 spheres with different colors and geometric detail levels:
     - Red low-poly faceted sphere on the left.
     - Green mid-poly sphere in the foreground.
     - Blue smooth sphere in the background.
     - Gold ultra-poly dense sphere on the right.
   - Multiple cubes (including a floating rotating cube).
   - An orbiting dynamic point light source casting smooth Blinn-Phong highlights.
3. **Dear ImGui Dashboard:**
   - A semi-transparent "Navigation Controls" window in the top-right.
   - A multi-tab "TileWeaver Control Center" window in the top-left showing Telemetry (live FPS), Camera controls, Lighting sliders, and the Scene Objects hierarchy table.
4. **Log File:** A file named `tileweaver.log` created in the executable's directory containing timestamps and subsystem startup events.

---

## 5. Troubleshooting and Common Errors

### 1. CMake FetchContent Fails to Clone (Network Timeout)
- **Symptom:** CMake halts during `FetchContent_Populate` with a git clone error.
- **Cause:** Restricted firewall, VPN, or lack of internet connectivity during the initial configuration.
- **Solution:** Ensure internet access is enabled during the initial CMake configuration. Once downloaded, dependencies are cached inside `build/_deps` and do not require internet access for subsequent builds.

### 2. "An Application Control policy has blocked this file" (Windows AppLocker / Sandbox Error)
- **Symptom:** Running `.\build\bin\TileWeaver.exe` or `TileWeaverTests.exe` in a restricted sandbox shell fails with `Application Control policy has blocked this file`.
- **Cause:** Windows Application Control (AppLocker / WDAC) restricts launching newly generated binaries from untrusted scripts in sandboxed environments.
- **Solution:** Open a regular, native Windows PowerShell or Command Prompt terminal outside the sandbox with standard user permissions and execute the binary directly:
  ```powershell
  cd D:\Projects\cgvrel\TileWeaver
  .\build\bin\TileWeaver.exe
  ```

### 3. Missing `libwinpthread-1.dll`
- **Symptom:** A Windows dialog box appears stating `The code execution cannot proceed because libwinpthread-1.dll was not found`.
- **Cause:** When building with MinGW GCC, the C++ threading library is dynamically linked by default.
- **Solution:** The project's `CMakeLists.txt` automatically copies `libwinpthread-1.dll` to `build/bin/`. If missing, copy it manually from your MinGW bin folder:
  ```powershell
  copy "C:\Users\<user>\...\mingw64\bin\libwinpthread-1.dll" ".\build\bin\"
  ```

### 4. Failed to Initialize GLAD / OpenGL Context Creation Failure
- **Symptom:** Console log: `[Error] Fatal: Failed to initialize application window.`
- **Cause:** GPU driver does not support OpenGL 3.3 Core Profile, or graphics drivers are using the default Windows Microsoft Basic Render Driver.
- **Solution:** Install the official GPU driver from Intel, NVIDIA, or AMD. If running inside a virtual machine, enable 3D hardware acceleration in the hypervisor settings.

### 5. Black Screen with Only UI Visible
- **Symptom:** Dear ImGui controls appear, but the 3D viewport behind them is completely black.
- **Cause:** Shaders failed to find `shaders/phong.vert` and `shaders/phong.frag` on disk, and fallback shaders failed to link.
- **Solution:** TileWeaver contains embedded fallback GLSL source strings directly in `SceneRenderer.cpp`. Ensure that the `shaders/` directory was copied into `build/bin/` by the CMake POST_BUILD step.

### 6. Ninja Recompaction Permission Denied
- **Symptom:** `ninja: error: failed recompaction: Permission denied`.
- **Cause:** An instance of `TileWeaver.exe` or `ninja.exe` is still running in the background, locking the binary or build database.
- **Solution:** Open Task Manager or PowerShell and terminate any orphaned instances:
  ```powershell
  Get-Process | Where-Object { $_.ProcessName -match "TileWeaver|ninja" } | Stop-Process -Force
  ```

