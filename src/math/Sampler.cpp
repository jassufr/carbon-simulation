#include "math/Sampler.hpp"
#include "math/Wavefunction.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <glm/geometric.hpp>
#include <numbers>
#include <random>

namespace carbon {

namespace {

constexpr int kRadialBins = 4096;

class RadialCDF {
public:
    RadialCDF(double rMax, const std::function<double(double)>& pdf)
        : rMax_(rMax), cdf_(kRadialBins + 1, 0.0) {
        const double dr = rMax_ / static_cast<double>(kRadialBins);
        double accum = 0.0;
        double prevVal = pdf(0.0);
        cdf_[0] = 0.0;
        for (int i = 1; i <= kRadialBins; ++i) {
            const double r = static_cast<double>(i) * dr;
            const double val = pdf(r);
            accum += 0.5 * (prevVal + val) * dr;
            cdf_[i] = accum;
            prevVal = val;
        }
        if (accum > 0.0) {
            const double inv = 1.0 / accum;
            for (double& v : cdf_) {
                v *= inv;
            }
        }
        cdf_.back() = 1.0;
    }

    double sample(double u) const {
        u = std::clamp(u, 0.0, 1.0);
        auto it = std::lower_bound(cdf_.begin(), cdf_.end(), u);
        if (it == cdf_.begin()) {
            return 0.0;
        }
        const std::size_t idx = static_cast<std::size_t>(it - cdf_.begin());
        const double c0 = cdf_[idx - 1];
        const double c1 = cdf_[idx];
        const double t = (c1 > c0) ? ((u - c0) / (c1 - c0)) : 0.0;
        const double dr = rMax_ / static_cast<double>(kRadialBins);
        return (static_cast<double>(idx - 1) + t) * dr;
    }

private:
    double rMax_;
    std::vector<double> cdf_;
};

glm::dvec3 sampleUniformSphere(std::mt19937_64& rng,
                               std::uniform_real_distribution<double>& dist) {
    const double z = 2.0 * dist(rng) - 1.0;
    const double phi = 2.0 * std::numbers::pi * dist(rng);
    const double sinTheta = std::sqrt(std::max(0.0, 1.0 - z * z));
    return {sinTheta * std::cos(phi), sinTheta * std::sin(phi), z};
}

/// Exact inverse-CDF sampling for a p-orbital aligned with `axis` (unit vector).
/// Angular PDF is proportional to cos²(alpha), whose CDF is (u³ + 1) / 2.
glm::dvec3 samplePOrbitalDirection(const glm::dvec3& axis,
                                   std::mt19937_64& rng,
                                   std::uniform_real_distribution<double>& dist) {
    const double cosAlpha = std::cbrt(2.0 * dist(rng) - 1.0);
    const double sinAlpha = std::sqrt(std::max(0.0, 1.0 - cosAlpha * cosAlpha));
    const double phi = 2.0 * std::numbers::pi * dist(rng);

    // Orthonormal basis (t1, t2, axis)
    const glm::dvec3 ref = (std::abs(axis.y) < 0.9) ? glm::dvec3(0.0, 1.0, 0.0)
                                                    : glm::dvec3(1.0, 0.0, 0.0);
    const glm::dvec3 t1 = glm::normalize(glm::dvec3(
        ref.y * axis.z - ref.z * axis.y,
        ref.z * axis.x - ref.x * axis.z,
        ref.x * axis.y - ref.y * axis.x));
    const glm::dvec3 t2{
        axis.y * t1.z - axis.z * t1.y,
        axis.z * t1.x - axis.x * t1.z,
        axis.x * t1.y - axis.y * t1.x};

    return cosAlpha * axis + sinAlpha * (std::cos(phi) * t1 + std::sin(phi) * t2);
}

glm::dvec3 purePAxis(const OrbitalDescriptor& orb) {
    if (orb.c2px != 0.0) return {orb.c2px > 0 ? 1.0 : -1.0, 0.0, 0.0};
    if (orb.c2py != 0.0) return {0.0, orb.c2py > 0 ? 1.0 : -1.0, 0.0};
    return {0.0, 0.0, orb.c2pz > 0 ? 1.0 : -1.0};
}

} // namespace

SampleResult sampleCarbonAtom(const SimulationParams& params) {
    const auto tStart = std::chrono::steady_clock::now();

    SampleResult result;
    const auto orbitals = buildCarbonOrbitals(params.hybridization);

    // Gather enabled orbitals and allocate samples proportionally (minimum equal weight
    // for empty 2p_z when explicitly toggled on so it's clearly visible).
    std::vector<const OrbitalDescriptor*> active;
    double weightSum = 0.0;
    for (std::size_t i = 0; i < orbitals.size() && i < kMaxOrbitals; ++i) {
        if (params.orbitalEnabled[i]) {
            active.push_back(&orbitals[i]);
            const double w = (orbitals[i].defaultElectrons > 0)
                                 ? static_cast<double>(orbitals[i].defaultElectrons)
                                 : 1.0;
            weightSum += w;
        }
    }

    if (active.empty() || params.totalSamples <= 0) {
        return result;
    }

    const double zeff1s = std::max(params.zeff1s, 0.25);
    const double zeff2sp = std::max(params.zeff2sp, 0.25);

    const double rMax1s = suggestedCutoffRadius(1, zeff1s);
    const double rMax2sp = suggestedCutoffRadius(2, zeff2sp);

    const RadialCDF cdf1s(rMax1s, [zeff1s](double r) {
        const double R = radial1s(r, zeff1s);
        return r * r * R * R;
    });
    const RadialCDF cdf2s(rMax2sp, [zeff2sp](double r) {
        const double R = radial2s(r, zeff2sp);
        return r * r * R * R;
    });
    const RadialCDF cdf2p(rMax2sp, [zeff2sp](double r) {
        const double R = radial2p(r, zeff2sp);
        return r * r * R * R;
    });
    const RadialCDF cdfHybridEnv(rMax2sp, [zeff2sp](double r) {
        const double R2s = radial2s(r, zeff2sp);
        const double R2p = radial2p(r, zeff2sp);
        return 0.5 * r * r * (R2s * R2s + R2p * R2p);
    });

    std::mt19937_64 rng(params.seed);
    std::uniform_real_distribution<double> unitDist(0.0, 1.0);

    result.points.reserve(static_cast<std::size_t>(params.totalSamples));
    float maxRadiusSq = 0.0f;

    int remaining = params.totalSamples;
    for (std::size_t aIdx = 0; aIdx < active.size(); ++aIdx) {
        const OrbitalDescriptor& orb = *active[aIdx];
        const double w = (orb.defaultElectrons > 0)
                             ? static_cast<double>(orb.defaultElectrons)
                             : 1.0;
        const int count = (aIdx + 1 == active.size())
                              ? remaining
                              : std::max(1, static_cast<int>(std::llround(params.totalSamples * (w / weightSum))));
        remaining -= count;
        if (count <= 0) {
            continue;
        }

        const std::size_t startIdx = result.points.size();
        std::vector<double> rawDensities;
        rawDensities.reserve(static_cast<std::size_t>(count));
        double maxDensity = 1e-30;

        if (orb.isPure1s() || orb.isPure2s() || orb.isPure2p()) {
            const bool is1s = orb.isPure1s();
            const bool is2p = orb.isPure2p();
            const glm::dvec3 pAxis = is2p ? purePAxis(orb) : glm::dvec3(0.0, 0.0, 1.0);

            for (int i = 0; i < count; ++i) {
                const double r = is1s ? cdf1s.sample(unitDist(rng))
                                      : (is2p ? cdf2p.sample(unitDist(rng))
                                              : cdf2s.sample(unitDist(rng)));
                const glm::dvec3 dir = is2p ? samplePOrbitalDirection(pAxis, rng, unitDist)
                                            : sampleUniformSphere(rng, unitDist);
                const glm::dvec3 pos = dir * r;
                const double psi = evaluateWavefunction(orb, pos, zeff1s, zeff2sp);
                const double density = psi * psi;
                maxDensity = std::max(maxDensity, density);
                rawDensities.push_back(density);

                const glm::vec3 fpos(static_cast<float>(pos.x),
                                     static_cast<float>(pos.y),
                                     static_cast<float>(pos.z));
                maxRadiusSq = std::max(maxRadiusSq,
                                       fpos.x * fpos.x + fpos.y * fpos.y + fpos.z * fpos.z);

                result.points.push_back(OrbitalPoint{
                    .position = fpos,
                    .normalizedDensity = 0.0f,
                    .phase = (psi >= 0.0) ? 1.0f : -1.0f,
                    .orbitalId = static_cast<float>(orb.id)
                });
            }
        } else {
            // Hybrid orbital: exact-bound rejection sampling against (R_2s² + R_2p²)
            const double boundFactor = hybridAngularUpperBound(orb);
            int accepted = 0;
            while (accepted < count) {
                const double r = cdfHybridEnv.sample(unitDist(rng));
                const glm::dvec3 dir = sampleUniformSphere(rng, unitDist);
                const glm::dvec3 pos = dir * r;

                const double R2s = radial2s(r, zeff2sp);
                const double R2p = radial2p(r, zeff2sp);
                const double env = boundFactor * (R2s * R2s + R2p * R2p);
                if (env <= 1e-30) {
                    continue;
                }

                const double psi = evaluateWavefunction(orb, pos, zeff1s, zeff2sp);
                const double density = psi * psi;
                if (unitDist(rng) * env <= density) {
                    maxDensity = std::max(maxDensity, density);
                    rawDensities.push_back(density);

                    const glm::vec3 fpos(static_cast<float>(pos.x),
                                         static_cast<float>(pos.y),
                                         static_cast<float>(pos.z));
                    maxRadiusSq = std::max(maxRadiusSq,
                                           fpos.x * fpos.x + fpos.y * fpos.y + fpos.z * fpos.z);

                    result.points.push_back(OrbitalPoint{
                        .position = fpos,
                        .normalizedDensity = 0.0f,
                        .phase = (psi >= 0.0) ? 1.0f : -1.0f,
                        .orbitalId = static_cast<float>(orb.id)
                    });
                    ++accepted;
                }
            }
        }

        // Per-orbital perceptual density normalization (smooth log compression so both
        // bright inner lobes and outer shells read clearly, similar to kavan010/Atoms).
        const double logScale = 6.5;
        const double denom = std::log1p(logScale);
        for (int i = 0; i < count; ++i) {
            const double ratio = std::clamp(rawDensities[static_cast<std::size_t>(i)] / maxDensity, 0.0, 1.0);
            const double compressed = std::log1p(logScale * std::sqrt(ratio)) / denom;
            result.points[startIdx + static_cast<std::size_t>(i)].normalizedDensity =
                static_cast<float>(compressed);
        }
    }

    // Interleave/shuffle so additive blending draws evenly across orbitals without order bias.
    std::shuffle(result.points.begin(), result.points.end(), rng);
    result.maxRadius = std::max(1.5f, std::sqrt(maxRadiusSq));

    const auto tEnd = std::chrono::steady_clock::now();
    result.generationMs =
        std::chrono::duration<double, std::milli>(tEnd - tStart).count();

    return result;
}

} // namespace carbon
