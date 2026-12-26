#include "ui/ControlPanel.hpp"

#include <imgui.h>
#include <string>

namespace carbon {

void ControlPanel::applyStyle() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 5.0f;
    style.GrabRounding = 4.0f;
    style.WindowPadding = ImVec2(12.0f, 10.0f);
    style.FramePadding = ImVec2(8.0f, 4.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.07f, 0.11f, 0.86f);
    c[ImGuiCol_TitleBg] = ImVec4(0.08f, 0.10f, 0.16f, 0.92f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.11f, 0.15f, 0.25f, 0.95f);
    c[ImGuiCol_FrameBg] = ImVec4(0.13f, 0.16f, 0.24f, 0.85f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.19f, 0.25f, 0.36f, 0.90f);
    c[ImGuiCol_Button] = ImVec4(0.16f, 0.32f, 0.52f, 0.85f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.24f, 0.45f, 0.70f, 0.95f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.32f, 0.68f, 0.95f, 0.90f);
    c[ImGuiCol_CheckMark] = ImVec4(0.42f, 0.85f, 1.00f, 1.00f);
}

PanelOutput ControlPanel::draw(SimulationParams& sim,
                               RenderSettings& render,
                               OrbitCamera& camera,
                               const std::vector<OrbitalDescriptor>& orbitals,
                               double lastGenMs,
                               std::size_t activePoints,
                               float fps) {
    PanelOutput out;

    ImGui::SetNextWindowPos(ImVec2(14.0f, 14.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Carbon Atom  (Z = 6, 1s2 2s2 2p2)")) {
        ImGui::End();
        return out;
    }

    // --- Hybridization ---
    if (ImGui::CollapsingHeader("Hybridization & Orbitals", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* hybItems[] = {
            "Unhybridized (1s, 2s, 2p)",
            "sp3 (Tetrahedral, 109.5 deg)",
            "sp2 (Trigonal Planar, 120 deg)",
            "sp (Linear, 180 deg)"
        };
        int hybIdx = static_cast<int>(sim.hybridization);
        if (ImGui::Combo("State", &hybIdx, hybItems, IM_ARRAYSIZE(hybItems))) {
            sim.hybridization = static_cast<HybridizationMode>(hybIdx);
            if (sim.hybridization == HybridizationMode::Unhybridized) {
                sim.orbitalEnabled = {true, true, true, true, false};
            } else {
                sim.orbitalEnabled = {true, true, true, true, true};
            }
            out.needsResample = true;
        }

        ImGui::Spacing();
        for (std::size_t i = 0; i < orbitals.size() && i < kMaxOrbitals; ++i) {
            const auto& orb = orbitals[i];
            const ImVec4 swatch(orb.baseColor[0], orb.baseColor[1], orb.baseColor[2], 1.0f);
            ImGui::ColorButton((std::string("##swatch") + std::to_string(i)).c_str(),
                               swatch,
                               ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoBorder,
                               ImVec2(14.0f, 14.0f));
            ImGui::SameLine();

            std::string label(orb.label);
            if (orb.defaultElectrons > 0) {
                label += "  (" + std::to_string(orb.defaultElectrons) + "e-)";
            }
            bool enabled = sim.orbitalEnabled[i];
            if (ImGui::Checkbox(label.c_str(), &enabled)) {
                sim.orbitalEnabled[i] = enabled;
                out.needsResample = true;
            }
        }
    }

    // --- Effective Nuclear Charge (Z_eff) ---
    if (ImGui::CollapsingHeader("Effective Nuclear Charge (Z_eff)", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* zeffItems[] = {
            "Slater Rules (5.70 / 3.25)",
            "Unscreened (Z = 6.00)",
            "Hydrogen-like (Z = 1.00)",
            "Custom"
        };
        int zIdx = static_cast<int>(sim.zeffMode);
        if (ImGui::Combo("Preset", &zIdx, zeffItems, IM_ARRAYSIZE(zeffItems))) {
            sim.zeffMode = static_cast<ZeffMode>(zIdx);
            if (sim.zeffMode == ZeffMode::Slater) {
                sim.zeff1s = ZeffPreset::kSlater1s;
                sim.zeff2sp = ZeffPreset::kSlater2sp;
            } else if (sim.zeffMode == ZeffMode::Unscreened) {
                sim.zeff1s = ZeffPreset::kUnscreened;
                sim.zeff2sp = ZeffPreset::kUnscreened;
            } else if (sim.zeffMode == ZeffMode::HydrogenLike) {
                sim.zeff1s = ZeffPreset::kHydrogenLike;
                sim.zeff2sp = ZeffPreset::kHydrogenLike;
            }
            out.needsResample = true;
        }

        float z1 = static_cast<float>(sim.zeff1s);
        float z2 = static_cast<float>(sim.zeff2sp);
        if (ImGui::SliderFloat("Z_eff (1s)", &z1, 0.5f, 8.0f, "%.2f")) {
            sim.zeff1s = static_cast<double>(z1);
            sim.zeffMode = ZeffMode::Custom;
            out.needsResample = true;
        }
        if (ImGui::SliderFloat("Z_eff (2s/2p)", &z2, 0.5f, 8.0f, "%.2f")) {
            sim.zeff2sp = static_cast<double>(z2);
            sim.zeffMode = ZeffMode::Custom;
            out.needsResample = true;
        }
    }

    // --- Sampling & Rendering ---
    if (ImGui::CollapsingHeader("Rendering", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* colorItems[] = {
            "Probability Density (Inferno)",
            "Wavefunction Phase (+psi / -psi)",
            "Orbital Identity"
        };
        int cIdx = static_cast<int>(render.colorMode);
        if (ImGui::Combo("Color Mode", &cIdx, colorItems, IM_ARRAYSIZE(colorItems))) {
            render.colorMode = static_cast<ColorMode>(cIdx);
        }

        int sampleK = sim.totalSamples / 1000;
        if (ImGui::SliderInt("Samples (x1000)", &sampleK, 20, 400, "%dk")) {
            sim.totalSamples = sampleK * 1000;
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            out.needsResample = true;
        }

        ImGui::SliderFloat("Point Size", &render.pointSize, 1.0f, 8.0f, "%.1f");
        ImGui::SliderFloat("Exposure", &render.exposure, 0.2f, 3.0f, "%.2f");
        ImGui::SliderFloat("Opacity", &render.baseAlpha, 0.04f, 0.55f, "%.2f");

        ImGui::Checkbox("Show Axes", &render.showAxes);
        ImGui::SameLine();
        ImGui::Checkbox("Show Nucleus", &render.showNucleus);
    }

    // --- Cutaway Slice Plane ---
    if (ImGui::CollapsingHeader("Cutaway Slice Plane", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Enable Slice (S)", &render.sliceEnabled);
        if (render.sliceEnabled) {
            ImGui::SameLine();
            ImGui::Checkbox("Flip", &render.flipSlice);
            const char* axes[] = {"X", "Y", "Z"};
            int ax = static_cast<int>(render.sliceAxis);
            if (ImGui::Combo("Axis", &ax, axes, IM_ARRAYSIZE(axes))) {
                render.sliceAxis = static_cast<SliceAxis>(ax);
            }
            ImGui::SliderFloat("Offset (a0)", &render.sliceOffset, -3.5f, 3.5f, "%.2f");
        }
    }

    // --- Camera & Stats ---
    if (ImGui::CollapsingHeader("Camera & Diagnostics")) {
        ImGui::Checkbox("Auto-Orbit (Space)", &camera.autoOrbit);
        ImGui::SliderFloat("Orbit Speed", &camera.autoOrbitSpeed, -1.2f, 1.2f, "%.2f");
        if (ImGui::Button("Reset Camera (R)")) {
            out.resetCamera = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Reseed Cloud")) {
            sim.seed += 137u;
            out.needsResample = true;
        }
    }

    ImGui::Separator();
    ImGui::Text("FPS: %.0f  |  Points: %zu  |  Sample: %.1f ms",
                fps, activePoints, lastGenMs);
    ImGui::TextDisabled("Drag: Orbit | Scroll: Zoom | 1-4: Hybrid | S: Slice");

    ImGui::End();
    return out;
}

} // namespace carbon
