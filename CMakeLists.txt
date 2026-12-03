cmake_minimum_required(VERSION 3.20)
project(TileWeaver VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for IDE tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Configure output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# -----------------------------------------------------------------------------
# Dependency Management (FetchContent & Local)
# -----------------------------------------------------------------------------
include(FetchContent)

# 1. OpenGL (Khronos / System)
find_package(OpenGL REQUIRED)

# 2. GLAD (OpenGL 3.3 Core Profile Loader)
add_library(glad STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/src/glad.c
)
target_include_directories(glad PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include
)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

# 3. GLFW (Windowing and Context Management)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glfw)

# 4. GLM (OpenGL Mathematics)
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glm)

# 5. Dear ImGui (Immediate Mode GUI for Controls & Diagnostics)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.8
    GIT_SHALLOW TRUE
)
FetchContent_GetProperties(imgui)
if(NOT imgui_POPULATED)
    FetchContent_Populate(imgui)
    add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_demo.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
    )
    target_include_directories(imgui PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
    )
    target_link_libraries(imgui PUBLIC glfw glad)
endif()

# 6. OpenCV (Computer Vision for Quality Analysis & SSIM)
find_package(OpenCV QUIET)
if(OpenCV_FOUND)
    message(STATUS "OpenCV found: ${OpenCV_VERSION}")
else()
    message(STATUS "OpenCV not found in system path; can be supplied via -DOpenCV_DIR=<path> when configuring adaptive analysis modules.")
endif()

# -----------------------------------------------------------------------------
# Main Executable: TileWeaver
# -----------------------------------------------------------------------------
set(TILEWEAVER_SOURCES
    src/main.cpp
    src/utils/Logger.cpp
    src/graphics/Window.cpp
    src/graphics/Shader.cpp
    src/graphics/Camera.cpp
    src/graphics/Mesh.cpp
    src/graphics/GeometryGenerator.cpp
    src/rendering/RenderObject.cpp
    src/rendering/SceneRenderer.cpp
    src/tiling/TileManager.cpp
    src/analysis/QualityMetrics.cpp
    src/ui/UIManager.cpp
)

set(TILEWEAVER_HEADERS
    src/utils/Logger.hpp
    src/graphics/Window.hpp
    src/graphics/Shader.hpp
    src/graphics/Camera.hpp
    src/graphics/Mesh.hpp
    src/graphics/GeometryGenerator.hpp
    src/rendering/Renderer.hpp
    src/rendering/RenderObject.hpp
    src/rendering/SceneRenderer.hpp
    src/ui/UIManager.hpp
    src/tiling/Tile.hpp
    src/tiling/TileManager.hpp
    src/analysis/QualityMetrics.hpp
)

add_executable(TileWeaver
    ${TILEWEAVER_SOURCES}
    ${TILEWEAVER_HEADERS}
)

target_include_directories(TileWeaver PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include
)

target_link_libraries(TileWeaver PRIVATE
    glad
    glfw
    glm::glm
    imgui
    OpenGL::GL
)

if(MINGW)
    target_link_options(TileWeaver PRIVATE -static-libgcc -static-libstdc++)

    # Copy MinGW runtime DLLs to binary directory for seamless execution
    get_filename_component(MINGW_BIN_DIR ${CMAKE_CXX_COMPILER} DIRECTORY)
    add_custom_command(TARGET TileWeaver POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${MINGW_BIN_DIR}/libwinpthread-1.dll
            $<TARGET_FILE_DIR:TileWeaver>/libwinpthread-1.dll
        COMMENT "Copying MinGW runtime DLLs to output directory"
    )
endif()

if(OpenCV_FOUND)
    target_compile_definitions(TileWeaver PRIVATE TILEWEAVER_HAS_OPENCV)
    target_include_directories(TileWeaver PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(TileWeaver PRIVATE ${OpenCV_LIBS})
endif()

# Copy shaders and assets to output directory
add_custom_command(TARGET TileWeaver POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:TileWeaver>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:TileWeaver>/assets
    COMMENT "Deploying shaders and assets to binary directory"
)

# -----------------------------------------------------------------------------
# Test Executable: TileWeaverTests
# -----------------------------------------------------------------------------
enable_testing()

add_executable(TileWeaverTests
    tests/test_sanity.cpp
    src/utils/Logger.cpp
    src/graphics/Camera.cpp
    src/graphics/Mesh.cpp
    src/graphics/GeometryGenerator.cpp
    src/rendering/RenderObject.cpp
    src/tiling/TileManager.cpp
    src/analysis/QualityMetrics.cpp
)

target_include_directories(TileWeaverTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include
)

target_link_libraries(TileWeaverTests PRIVATE
    glad
    glm::glm
    OpenGL::GL
)

if(MINGW)
    target_link_options(TileWeaverTests PRIVATE -static-libgcc -static-libstdc++)
endif()

add_test(NAME SanityCheck COMMAND TileWeaverTests)
