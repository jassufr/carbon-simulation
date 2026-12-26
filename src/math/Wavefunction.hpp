#pragma once

#include "math/QuantumNumbers.hpp"

#include <glm/vec3.hpp>
#include <vector>

namespace carbon {

/// Generalized Laguerre polynomial L_k^alpha(x) using stable recurrence.
double associatedLaguerre(int k, int alpha, double x);

/// Normalized radial hydrogen-like wavefunction R_{n,l}(r; Z) in atomic units (a0 = 1).
double radialWavefunction(int n, int l, double r, double Z);

/// Exact radial functions for Carbon's n=1, n=2 shells.
double radial1s(double r, double zeff1s);
double radial2s(double r, double zeff2sp);
double radial2p(double r, double zeff2sp);

/// Real spherical harmonics evaluated directly from unit direction (ux, uy, uz).
double realY_s();
double realY_px(double ux);
double realY_py(double uy);
double realY_pz(double uz);

/// Evaluates the signed wavefunction ψ(x, y, z) for the given orbital descriptor.
double evaluateWavefunction(const OrbitalDescriptor& orbital,
                            const glm::dvec3& pos,
                            double zeff1s,
                            double zeff2sp);

/// Returns the ordered list of Carbon orbitals for the requested hybridization mode.
/// Slot 0 is always 1s; slots 1..4 are valence orbitals.
std::vector<OrbitalDescriptor> buildCarbonOrbitals(HybridizationMode mode);

/// Analytical upper bound factor on |ψ(r,θ,φ)|² for hybrid rejection sampling:
///   |ψ_hyb|² <= bound * (R_2s(r)² + R_2p(r)²)
double hybridAngularUpperBound(const OrbitalDescriptor& orbital);

/// Suggested cutoff radius (in Bohr radii a0) capturing > 99.9% of radial probability.
double suggestedCutoffRadius(int n, double zeff);

} // namespace carbon
