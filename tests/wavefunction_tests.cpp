#include "math/Sampler.hpp"
#include "math/Wavefunction.hpp"

#include <cmath>
#include <iostream>
#include <numbers>

namespace {

int gFailures = 0;

void checkNear(const char* name, double actual, double expected, double tol) {
    const double diff = std::abs(actual - expected);
    if (diff > tol) {
        std::cerr << "[FAIL] " << name << ": got " << actual
                  << ", expected " << expected << " (diff=" << diff << " > " << tol << ")\n";
        ++gFailures;
    } else {
        std::cout << "[PASS] " << name << ": " << actual << "\n";
    }
}

void checkTrue(const char* name, bool cond) {
    if (!cond) {
        std::cerr << "[FAIL] " << name << "\n";
        ++gFailures;
    } else {
        std::cout << "[PASS] " << name << "\n";
    }
}

double integrateRadialNorm(int n, int l, double Z, double rMax, int steps = 4000) {
    const double dr = rMax / static_cast<double>(steps);
    double sum = 0.0;
    for (int i = 0; i <= steps; ++i) {
        const double r = static_cast<double>(i) * dr;
        const double R = carbon::radialWavefunction(n, l, r, Z);
        const double f = r * r * R * R;
        const double w = (i == 0 || i == steps) ? 0.5 : 1.0;
        sum += w * f;
    }
    return sum * dr;
}

double integrateRadialOverlap(int n1, int l1, int n2, int l2, double Z, double rMax, int steps = 4000) {
    const double dr = rMax / static_cast<double>(steps);
    double sum = 0.0;
    for (int i = 0; i <= steps; ++i) {
        const double r = static_cast<double>(i) * dr;
        const double f = r * r *
                         carbon::radialWavefunction(n1, l1, r, Z) *
                         carbon::radialWavefunction(n2, l2, r, Z);
        const double w = (i == 0 || i == steps) ? 0.5 : 1.0;
        sum += w * f;
    }
    return sum * dr;
}

double integrate3DNorm(const carbon::OrbitalDescriptor& orb, double z1s, double z2sp) {
    // Simple spherical midpoint quadrature (fast & accurate for s, p, sp3, sp2, sp)
    const int nR = 120;
    const int nTheta = 36;
    const int nPhi = 72;
    const double rMax = carbon::suggestedCutoffRadius(orb.principalN(), orb.isPure1s() ? z1s : z2sp);
    const double dr = rMax / nR;
    const double dTheta = std::numbers::pi / nTheta;
    const double dPhi = (2.0 * std::numbers::pi) / nPhi;

    double total = 0.0;
    for (int ir = 0; ir < nR; ++ir) {
        const double r = (ir + 0.5) * dr;
        const double r2 = r * r;
        for (int it = 0; it < nTheta; ++it) {
            const double theta = (it + 0.5) * dTheta;
            const double sinT = std::sin(theta);
            const double cosT = std::cos(theta);
            for (int ip = 0; ip < nPhi; ++ip) {
                const double phi = (ip + 0.5) * dPhi;
                const glm::dvec3 pos{
                    r * sinT * std::cos(phi),
                    r * sinT * std::sin(phi),
                    r * cosT
                };
                const double psi = carbon::evaluateWavefunction(orb, pos, z1s, z2sp);
                total += psi * psi * r2 * sinT;
            }
        }
    }
    return total * dr * dTheta * dPhi;
}

} // namespace

int main() {
    // 1. Radial normalization with Carbon Slater Z_eff values
    checkNear("norm(1s, Z_eff=5.70)", integrateRadialNorm(1, 0, carbon::ZeffPreset::kSlater1s, 6.0), 1.0, 1e-4);
    checkNear("norm(2s, Z_eff=3.25)", integrateRadialNorm(2, 0, carbon::ZeffPreset::kSlater2sp, 12.0), 1.0, 1e-4);
    checkNear("norm(2p, Z_eff=3.25)", integrateRadialNorm(2, 1, carbon::ZeffPreset::kSlater2sp, 12.0), 1.0, 1e-4);

    // 2. Radial orthogonality of 1s and 2s at same Z
    checkNear("overlap(1s, 2s, Z=6)", integrateRadialOverlap(1, 0, 2, 0, 6.0, 10.0), 0.0, 1e-4);

    // 3. Exact 2s radial node location at r = 2 / Z_eff
    const double rNode = 2.0 / carbon::ZeffPreset::kSlater2sp;
    checkNear("2s node at r=2/Z_eff", carbon::radial2s(rNode, carbon::ZeffPreset::kSlater2sp), 0.0, 1e-12);

    // 4. Full 3D normalization of hybridized orbitals
    const auto sp3 = carbon::buildCarbonOrbitals(carbon::HybridizationMode::SP3);
    const auto sp2 = carbon::buildCarbonOrbitals(carbon::HybridizationMode::SP2);
    const auto sp  = carbon::buildCarbonOrbitals(carbon::HybridizationMode::SP);
    checkNear("3D norm(sp3 lobe 1)", integrate3DNorm(sp3[1], carbon::ZeffPreset::kSlater1s, carbon::ZeffPreset::kSlater2sp), 1.0, 5e-3);
    checkNear("3D norm(sp2 lobe 1)", integrate3DNorm(sp2[1], carbon::ZeffPreset::kSlater1s, carbon::ZeffPreset::kSlater2sp), 1.0, 5e-3);
    checkNear("3D norm(sp  lobe 1)", integrate3DNorm(sp[1],  carbon::ZeffPreset::kSlater1s, carbon::ZeffPreset::kSlater2sp), 1.0, 5e-3);

    // 5. Sampler sanity check (unhybridized and sp3)
    carbon::SimulationParams params;
    params.totalSamples = 10000;
    params.orbitalEnabled = {true, true, true, true, false};
    const auto resUnhyb = carbon::sampleCarbonAtom(params);
    checkTrue("sampler produces requested count (unhyb)", static_cast<int>(resUnhyb.points.size()) == 10000);

    params.hybridization = carbon::HybridizationMode::SP3;
    params.orbitalEnabled = {true, true, true, true, true};
    const auto resSp3 = carbon::sampleCarbonAtom(params);
    checkTrue("sampler produces requested count (sp3)", static_cast<int>(resSp3.points.size()) == 10000);

    if (gFailures == 0) {
        std::cout << "\nAll wavefunction & sampler tests PASSED.\n";
        return 0;
    }
    std::cerr << "\n" << gFailures << " test(s) FAILED.\n";
    return 1;
}
