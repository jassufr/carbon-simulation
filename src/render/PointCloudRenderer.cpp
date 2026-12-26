#include "render/PointCloudRenderer.hpp"

#include <GL/glew.h>

#include <cstddef>

namespace carbon {

PointCloudRenderer::~PointCloudRenderer() {
    if (cloudVbo_) glDeleteBuffers(1, &cloudVbo_);
    if (cloudVao_) glDeleteVertexArrays(1, &cloudVao_);
    if (axesVbo_) glDeleteBuffers(1, &axesVbo_);
    if (axesVao_) glDeleteVertexArrays(1, &axesVao_);
    if (nucleusVbo_) glDeleteBuffers(1, &nucleusVbo_);
    if (nucleusVao_) glDeleteVertexArrays(1, &nucleusVao_);
}

bool PointCloudRenderer::init(const std::string& shaderDir) {
    if (!orbitalShader_.loadFromFiles(shaderDir + "/orbital.vert", shaderDir + "/orbital.frag")) {
        return false;
    }
    if (!guideShader_.loadFromFiles(shaderDir + "/guide.vert", shaderDir + "/guide.frag")) {
        return false;
    }

    // Cloud VAO/VBO
    glGenVertexArrays(1, &cloudVao_);
    glGenBuffers(1, &cloudVbo_);
    glBindVertexArray(cloudVao_);
    glBindBuffer(GL_ARRAY_BUFFER, cloudVbo_);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(OrbitalPoint),
                          reinterpret_cast<void*>(offsetof(OrbitalPoint, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(OrbitalPoint),
                          reinterpret_cast<void*>(offsetof(OrbitalPoint, normalizedDensity)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(OrbitalPoint),
                          reinterpret_cast<void*>(offsetof(OrbitalPoint, phase)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(OrbitalPoint),
                          reinterpret_cast<void*>(offsetof(OrbitalPoint, orbitalId)));

    // Coordinate axes (X = red, Y = green, Z = blue)
    constexpr float kAxisLen = 3.2f;
    const float axesVerts[] = {
        -kAxisLen, 0.0f, 0.0f,   0.75f, 0.25f, 0.25f,
         kAxisLen, 0.0f, 0.0f,   0.95f, 0.35f, 0.35f,
         0.0f, -kAxisLen, 0.0f,  0.25f, 0.72f, 0.32f,
         0.0f,  kAxisLen, 0.0f,  0.35f, 0.92f, 0.42f,
         0.0f, 0.0f, -kAxisLen,  0.25f, 0.48f, 0.85f,
         0.0f, 0.0f,  kAxisLen,  0.38f, 0.68f, 1.00f,
    };
    glGenVertexArrays(1, &axesVao_);
    glGenBuffers(1, &axesVbo_);
    glBindVertexArray(axesVao_);
    glBindBuffer(GL_ARRAY_BUFFER, axesVbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(axesVerts), axesVerts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));

    // Nucleus marker at origin
    const float nucleusVert[] = {
        0.0f, 0.0f, 0.0f,  1.0f, 0.90f, 0.65f
    };
    glGenVertexArrays(1, &nucleusVao_);
    glGenBuffers(1, &nucleusVbo_);
    glBindVertexArray(nucleusVao_);
    glBindBuffer(GL_ARRAY_BUFFER, nucleusVbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(nucleusVert), nucleusVert, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));

    glBindVertexArray(0);
    return true;
}

void PointCloudRenderer::uploadPoints(const std::vector<OrbitalPoint>& points) {
    pointCount_ = points.size();
    glBindBuffer(GL_ARRAY_BUFFER, cloudVbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(points.size() * sizeof(OrbitalPoint)),
                 points.empty() ? nullptr : points.data(),
                 GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void PointCloudRenderer::setOrbitalColors(const std::vector<OrbitalDescriptor>& orbitals) {
    for (std::size_t i = 0; i < kMaxOrbitals && i < orbitals.size(); ++i) {
        orbitalColors_[i] = glm::vec3(orbitals[i].baseColor[0],
                                      orbitals[i].baseColor[1],
                                      orbitals[i].baseColor[2]);
    }
}

void PointCloudRenderer::draw(const glm::mat4& viewProj,
                              float cameraDist,
                              float timeSec,
                              const RenderSettings& settings) const {
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);

    // 1. Subtle coordinate axes
    if (settings.showAxes) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        guideShader_.use();
        guideShader_.setMat4("uViewProj", viewProj);
        guideShader_.setFloat("uPointSize", 1.0f);
        guideShader_.setInt("uIsPoint", 0);
        guideShader_.setFloat("uAlpha", 0.30f);
        glBindVertexArray(axesVao_);
        glDrawArrays(GL_LINES, 0, 6);
    }

    // 2. Electron probability point cloud (additive glow)
    if (pointCount_ > 0) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);

        glm::vec3 normal(0.0f, 0.0f, 1.0f);
        if (settings.sliceAxis == SliceAxis::X) normal = glm::vec3(1.0f, 0.0f, 0.0f);
        else if (settings.sliceAxis == SliceAxis::Y) normal = glm::vec3(0.0f, 1.0f, 0.0f);
        if (settings.flipSlice) normal = -normal;

        orbitalShader_.use();
        orbitalShader_.setMat4("uViewProj", viewProj);
        orbitalShader_.setFloat("uPointSize", settings.pointSize);
        orbitalShader_.setFloat("uCameraDist", cameraDist);
        orbitalShader_.setVec3("uSliceNormal", normal);
        orbitalShader_.setFloat("uSliceOffset", settings.sliceOffset);
        orbitalShader_.setInt("uSliceEnabled", settings.sliceEnabled ? 1 : 0);
        orbitalShader_.setFloat("uTime", timeSec);
        orbitalShader_.setInt("uColorMode", static_cast<int>(settings.colorMode));
        orbitalShader_.setFloat("uExposure", settings.exposure);
        orbitalShader_.setFloat("uBaseAlpha", settings.baseAlpha);
        orbitalShader_.setVec3Array("uOrbitalColors",
                                    static_cast<int>(kMaxOrbitals),
                                    orbitalColors_.data());

        glBindVertexArray(cloudVao_);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(pointCount_));
    }

    // 3. Soft glowing nucleus marker
    if (settings.showNucleus) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        guideShader_.use();
        guideShader_.setMat4("uViewProj", viewProj);
        guideShader_.setFloat("uPointSize", 18.0f);
        guideShader_.setInt("uIsPoint", 1);
        guideShader_.setFloat("uAlpha", 0.92f);
        glBindVertexArray(nucleusVao_);
        glDrawArrays(GL_POINTS, 0, 1);
    }

    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
}

} // namespace carbon
