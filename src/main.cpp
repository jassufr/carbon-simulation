#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "math/QuantumNumbers.hpp"
#include "math/Sampler.hpp"
#include "math/Wavefunction.hpp"
#include "render/Camera.hpp"
#include "render/PointCloudRenderer.hpp"
#include "ui/ControlPanel.hpp"

#include <filesystem>
#include <iostream>
#include <string>

namespace {

struct InputState {
    carbon::OrbitCamera camera;
    carbon::SimulationParams* simParams = nullptr;
    carbon::RenderSettings* renderSettings = nullptr;
    bool dragging = false;
    double lastX = 0.0;
    double lastY = 0.0;
    bool resampleRequested = false;
};

std::string resolveShaderDir(const char* argv0) {
    namespace fs = std::filesystem;
    if (argv0) {
        const fs::path exeDir = fs::path(argv0).parent_path();
        if (fs::exists(exeDir / "shaders" / "orbital.vert")) {
            return (exeDir / "shaders").string();
        }
    }
    if (fs::exists("shaders/orbital.vert")) {
        return "shaders";
    }
    return "../shaders";
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
    auto* state = static_cast<InputState*>(glfwGetWindowUserPointer(window));
    if (!state) return;

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE) {
        state->dragging = false;
        return;
    }
    if (ImGui::GetIO().WantCaptureMouse) {
        return;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        state->dragging = true;
        glfwGetCursorPos(window, &state->lastX, &state->lastY);
    }
}

void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    auto* state = static_cast<InputState*>(glfwGetWindowUserPointer(window));
    if (!state || !state->dragging) return;

    const double dx = xpos - state->lastX;
    const double dy = ypos - state->lastY;
    state->lastX = xpos;
    state->lastY = ypos;

    state->camera.rotate(static_cast<float>(-dx * 0.0075),
                         static_cast<float>(dy * 0.0075));
}

void scrollCallback(GLFWwindow* window, double /*xoffset*/, double yoffset) {
    if (ImGui::GetIO().WantCaptureMouse) {
        return;
    }
    auto* state = static_cast<InputState*>(glfwGetWindowUserPointer(window));
    if (!state) return;
    state->camera.zoom(static_cast<float>(yoffset));
}

void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    if (action != GLFW_PRESS || ImGui::GetIO().WantCaptureKeyboard) {
        return;
    }
    auto* state = static_cast<InputState*>(glfwGetWindowUserPointer(window));
    if (!state) return;

    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE) {
        state->camera.autoOrbit = !state->camera.autoOrbit;
    } else if (key == GLFW_KEY_R) {
        state->camera.reset();
    } else if (key == GLFW_KEY_S && state->renderSettings) {
        state->renderSettings->sliceEnabled = !state->renderSettings->sliceEnabled;
    } else if (state->simParams) {
        if (key == GLFW_KEY_1) {
            state->simParams->hybridization = carbon::HybridizationMode::Unhybridized;
            state->simParams->orbitalEnabled = {true, true, true, true, false};
            state->resampleRequested = true;
        } else if (key == GLFW_KEY_2) {
            state->simParams->hybridization = carbon::HybridizationMode::SP3;
            state->simParams->orbitalEnabled = {true, true, true, true, true};
            state->resampleRequested = true;
        } else if (key == GLFW_KEY_3) {
            state->simParams->hybridization = carbon::HybridizationMode::SP2;
            state->simParams->orbitalEnabled = {true, true, true, true, true};
            state->resampleRequested = true;
        } else if (key == GLFW_KEY_4) {
            state->simParams->hybridization = carbon::HybridizationMode::SP;
            state->simParams->orbitalEnabled = {true, true, true, true, true};
            state->resampleRequested = true;
        }
    }
}

void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height) {
    glViewport(0, 0, width, height);
}

} // namespace

int main(int /*argc*/, char** argv) {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(1280, 800, "Carbon Atom Quantum Simulation", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    glewExperimental = GL_TRUE;
    const GLenum glewErr = glewInit();
    if (glewErr != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW: " << glewGetErrorString(glewErr) << "\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    std::cout << "OpenGL: " << glGetString(GL_VERSION)
              << " | Renderer: " << glGetString(GL_RENDERER) << "\n";

    carbon::SimulationParams simParams;
    carbon::RenderSettings renderSettings;
    carbon::PointCloudRenderer renderer;

    // Register app input callbacks BEFORE ImGui_ImplGlfw_InitForOpenGL so ImGui
    // chains onto them instead of having its own callbacks overwritten.
    InputState input;
    input.simParams = &simParams;
    input.renderSettings = &renderSettings;
    glfwSetWindowUserPointer(window, &input);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    // ImGui setup (install_callbacks = true chains onto the callbacks registered above)
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    carbon::ControlPanel controlPanel;
    controlPanel.applyStyle();

    const std::string shaderDir = resolveShaderDir(argv[0]);
    if (!renderer.init(shaderDir)) {
        std::cerr << "Failed to initialize PointCloudRenderer from shader dir: " << shaderDir << "\n";
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // Initial orbital sampling
    auto orbitals = carbon::buildCarbonOrbitals(simParams.hybridization);
    auto sampleResult = carbon::sampleCarbonAtom(simParams);
    renderer.setOrbitalColors(orbitals);
    renderer.uploadPoints(sampleResult.points);
    double lastGenMs = sampleResult.generationMs;
    std::cout << "Sampled " << sampleResult.points.size()
              << " Carbon orbital points in " << lastGenMs << " ms.\n";

    double prevTime = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = static_cast<float>(now - prevTime);
        prevTime = now;

        glfwPollEvents();
        input.camera.update(dt);

        if (input.resampleRequested) {
            input.resampleRequested = false;
            orbitals = carbon::buildCarbonOrbitals(simParams.hybridization);
            sampleResult = carbon::sampleCarbonAtom(simParams);
            renderer.setOrbitalColors(orbitals);
            renderer.uploadPoints(sampleResult.points);
            lastGenMs = sampleResult.generationMs;
        }

        int fbW = 1280;
        int fbH = 800;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        const float aspect = (fbH > 0) ? (static_cast<float>(fbW) / static_cast<float>(fbH)) : 1.0f;

        glViewport(0, 0, fbW, fbH);
        glClearColor(0.018f, 0.022f, 0.042f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 viewProj = input.camera.viewProjection(aspect);
        renderer.draw(viewProj, input.camera.distance(), static_cast<float>(now), renderSettings);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        const auto panelOut = controlPanel.draw(simParams,
                                                renderSettings,
                                                input.camera,
                                                orbitals,
                                                lastGenMs,
                                                renderer.pointCount(),
                                                ImGui::GetIO().Framerate);
        if (panelOut.resetCamera) {
            input.camera.reset();
        }
        if (panelOut.needsResample) {
            orbitals = carbon::buildCarbonOrbitals(simParams.hybridization);
            sampleResult = carbon::sampleCarbonAtom(simParams);
            renderer.setOrbitalColors(orbitals);
            renderer.uploadPoints(sampleResult.points);
            lastGenMs = sampleResult.generationMs;
        }

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
