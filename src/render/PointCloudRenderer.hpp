#pragma once

#include "math/QuantumNumbers.hpp"
#include "math/Sampler.hpp"
#include "render/Shader.hpp"

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <array>
#include <string>
#include <vector>

namespace carbon {

enum class ColorMode : int {
    Probability = 0,
    Phase = 1,
    OrbitalIdentity = 2
};

enum class SliceAxis : int {
    X = 0,
    Y = 1,
    Z = 2
};

struct RenderSettings {
    ColorMode colorMode = ColorMode::OrbitalIdentity;
    float pointSize = 3.2f;
    float exposure = 1.0f;
    float baseAlpha = 0.18f;

    bool sliceEnabled = false;
    SliceAxis sliceAxis = SliceAxis::Z;
    float sliceOffset = 0.0f;

    bool showAxes = true;
    bool showNucleus = true;
    bool flipSlice = false;
};

class PointCloudRenderer {
public:
    PointCloudRenderer() = default;
    ~PointCloudRenderer();

    PointCloudRenderer(const PointCloudRenderer&) = delete;
    PointCloudRenderer& operator=(const PointCloudRenderer&) = delete;

    bool init(const std::string& shaderDir);
    void uploadPoints(const std::vector<OrbitalPoint>& points);
    void setOrbitalColors(const std::vector<OrbitalDescriptor>& orbitals);
    void draw(const glm::mat4& viewProj,
              float cameraDist,
              float timeSec,
              const RenderSettings& settings) const;

    std::size_t pointCount() const { return pointCount_; }

private:
    Shader orbitalShader_;
    Shader guideShader_;

    unsigned int cloudVao_ = 0;
    unsigned int cloudVbo_ = 0;
    std::size_t pointCount_ = 0;

    unsigned int axesVao_ = 0;
    unsigned int axesVbo_ = 0;
    unsigned int nucleusVao_ = 0;
    unsigned int nucleusVbo_ = 0;

    std::array<glm::vec3, kMaxOrbitals> orbitalColors_{};
};

} // namespace carbon
