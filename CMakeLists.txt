cmake_minimum_required(VERSION 3.20)
project(carbon_simulation VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Required for older FetchContent dependencies (e.g., glew-cmake) under CMake 4.x
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)

# ---------------------------------------------------------------------------
# Dependencies via FetchContent
# ---------------------------------------------------------------------------

# GLFW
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

# GLM (header-only math)
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)

# GLEW (pure CMake fork, matches kavan010/Atoms, zero Python needed)
set(ONLY_LIBS ON CACHE BOOL "" FORCE)
set(glew-cmake_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(glew-cmake_BUILD_STATIC ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    glew
    GIT_REPOSITORY https://github.com/Perlmint/glew-cmake.git
    GIT_TAG glew-cmake-2.2.0
    GIT_SHALLOW TRUE
)

# Dear ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.8
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(glfw glm glew imgui)

# Dear ImGui library target (GLFW + OpenGL3 backend)
add_library(imgui_lib STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui_lib PUBLIC glfw)
if (WIN32)
    target_link_libraries(imgui_lib PUBLIC opengl32)
endif()

# ---------------------------------------------------------------------------
# Pure Quantum Physics Core (reused by both app and unit tests)
# ---------------------------------------------------------------------------
add_library(carbon_core STATIC
    src/math/Wavefunction.cpp
    src/math/Sampler.cpp
)
target_include_directories(carbon_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(carbon_core PUBLIC glm::glm)

# ---------------------------------------------------------------------------
# Main Application
# ---------------------------------------------------------------------------
add_executable(carbon_simulation
    src/main.cpp
    src/render/Shader.cpp
    src/render/Camera.cpp
    src/render/PointCloudRenderer.cpp
    src/ui/ControlPanel.cpp
)
target_include_directories(carbon_simulation PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_compile_definitions(carbon_simulation PRIVATE GLEW_STATIC)
target_link_libraries(carbon_simulation PRIVATE
    carbon_core
    glfw
    libglew_static
    glm::glm
    imgui_lib
)
if (WIN32)
    target_link_libraries(carbon_simulation PRIVATE opengl32 gdi32)
endif()

if (MSVC)
    target_compile_options(carbon_simulation PRIVATE /W4)
    target_compile_options(carbon_core PRIVATE /W4)
else()
    target_compile_options(carbon_simulation PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(carbon_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy shaders alongside the executable so running from build/ works cleanly
add_custom_command(TARGET carbon_simulation POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:carbon_simulation>/shaders
    COMMENT "Copying GLSL shaders to build output directory"
)

# ---------------------------------------------------------------------------
# Verification / Unit Tests
# ---------------------------------------------------------------------------
enable_testing()
add_executable(wavefunction_tests
    tests/wavefunction_tests.cpp
)
target_link_libraries(wavefunction_tests PRIVATE carbon_core)
if (NOT MSVC)
    target_compile_options(wavefunction_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME wavefunction_tests COMMAND wavefunction_tests)
