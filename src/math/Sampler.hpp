#pragma once

#include "math/QuantumNumbers.hpp"

#include <glm/vec3.hpp>
#include <vector>

namespace carbon {

/// GPU-ready vertex record for a single sampled electron position.
struct OrbitalPoint {
    glm::vec3 position;       // Cartesian position in Bohr radii (a0)
    float normalizedDensity;  // Log/gamma-mapped probability density in [0, 1]
    float phase;              // +1.0 for ψ >= 0, -1.0 for ψ < 0
    float orbitalId;          // 0 = 1s, 1..4 = valence orbitals
};

struct SampleResult {
    std::vector<OrbitalPoint> points;
    float maxRadius = 4.0f;
    double generationMs = 0.0;
};

/// Generates a Monte Carlo point cloud representing Carbon's enabled orbitals.
/// - Pure 1s/2s/2p orbitals use exact radial CDF + analytical angular sampling.
/// - Hybrid orbitals (sp³, sp², sp) use radial envelope CDF + exact-bound rejection sampling.
SampleResult sampleCarbonAtom(const SimulationParams& params);

} // namespace carbon
