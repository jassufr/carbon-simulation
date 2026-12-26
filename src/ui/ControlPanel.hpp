#pragma once

#include "math/QuantumNumbers.hpp"
#include "render/Camera.hpp"
#include "render/PointCloudRenderer.hpp"

#include <vector>

namespace carbon {

struct PanelOutput {
    bool needsResample = false;
    bool resetCamera = false;
};

class ControlPanel {
public:
    void applyStyle();
    PanelOutput draw(SimulationParams& simParams,
                     RenderSettings& renderSettings,
                     OrbitCamera& camera,
                     const std::vector<OrbitalDescriptor>& orbitals,
                     double lastGenMs,
                     std::size_t activePoints,
                     float fps);
};

} // namespace carbon
