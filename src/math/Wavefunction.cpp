#include "math/Wavefunction.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace carbon {

namespace {
constexpr double kInvSqrt4Pi = 0.28209479177387814347; // 1 / sqrt(4*pi)
constexpr double kSqrt3Over4Pi = 0.48860251190291992159; // sqrt(3 / (4*pi))
constexpr double kInvSqrt2 = 0.70710678118654752440;
constexpr double kInvSqrt3 = 0.57735026918962576451;
constexpr double kSqrt2Over3 = 0.81649658092772603273;
constexpr double kInvSqrt6 = 0.40824829046386301637;

double factorial(int n) {
    double result = 1.0;
    for (int i = 2; i <= n; ++i) {
        result *= static_cast<double>(i);
    }
    return result;
}
} // namespace

double associatedLaguerre(int k, int alpha, double x) {
    if (k <= 0) {
        return 1.0;
    }
    if (k == 1) {
        return 1.0 + static_cast<double>(alpha) - x;
    }

    double L_prev = 1.0;
    double L_curr = 1.0 + static_cast<double>(alpha) - x;
    for (int i = 1; i < k; ++i) {
        const double di = static_cast<double>(i);
        const double da = static_cast<double>(alpha);
        const double L_next =
            ((2.0 * di + 1.0 + da - x) * L_curr - (di + da) * L_prev) / (di + 1.0);
        L_prev = L_curr;
        L_curr = L_next;
    }
    return L_curr;
}

double radialWavefunction(int n, int l, double r, double Z) {
    if (n <= 0 || l < 0 || l >= n || Z <= 0.0) {
        return 0.0;
    }
    const double rho = (2.0 * Z * r) / static_cast<double>(n);
    const int k = n - l - 1;
    const int alpha = 2 * l + 1;

    const double scale = (2.0 * Z) / static_cast<double>(n);
    const double norm = std::sqrt(
        (scale * scale * scale) *
        factorial(k) /
        (2.0 * static_cast<double>(n) * factorial(n + l)));

    const double laguerre = associatedLaguerre(k, alpha, rho);
    return norm * std::exp(-0.5 * rho) * std::pow(rho, l) * laguerre;
}

double radial1s(double r, double zeff1s) {
    return radialWavefunction(1, 0, r, zeff1s);
}

double radial2s(double r, double zeff2sp) {
    return radialWavefunction(2, 0, r, zeff2sp);
}

double radial2p(double r, double zeff2sp) {
    return radialWavefunction(2, 1, r, zeff2sp);
}

double realY_s() {
    return kInvSqrt4Pi;
}

double realY_px(double ux) {
    return kSqrt3Over4Pi * ux;
}

double realY_py(double uy) {
    return kSqrt3Over4Pi * uy;
}

double realY_pz(double uz) {
    return kSqrt3Over4Pi * uz;
}

double evaluateWavefunction(const OrbitalDescriptor& orbital,
                            const glm::dvec3& pos,
                            double zeff1s,
                            double zeff2sp) {
    const double r = std::sqrt(pos.x * pos.x + pos.y * pos.y + pos.z * pos.z);
    const double invR = (r > 1e-12) ? (1.0 / r) : 0.0;
    const double ux = pos.x * invR;
    const double uy = pos.y * invR;
    const double uz = pos.z * invR;

    double psi = 0.0;
    if (orbital.c1s != 0.0) {
        psi += orbital.c1s * radial1s(r, zeff1s) * realY_s();
    }
    if (orbital.c2s != 0.0) {
        psi += orbital.c2s * radial2s(r, zeff2sp) * realY_s();
    }
    if (orbital.c2px != 0.0 || orbital.c2py != 0.0 || orbital.c2pz != 0.0) {
        const double R2p = radial2p(r, zeff2sp);
        psi += R2p * (orbital.c2px * realY_px(ux) +
                      orbital.c2py * realY_py(uy) +
                      orbital.c2pz * realY_pz(uz));
    }
    return psi;
}

std::vector<OrbitalDescriptor> buildCarbonOrbitals(HybridizationMode mode) {
    std::vector<OrbitalDescriptor> orbs;
    orbs.reserve(kMaxOrbitals);

    // Slot 0: Core 1s² orbital (present in all Carbon hybridization states)
    orbs.push_back(OrbitalDescriptor{
        .id = 0,
        .label = "1s",
        .c1s = 1.0,
        .defaultElectrons = 2,
        .baseColor = {1.00f, 0.85f, 0.35f} // Warm gold core
    });

    switch (mode) {
    case HybridizationMode::Unhybridized:
        orbs.push_back(OrbitalDescriptor{
            .id = 1, .label = "2s", .c2s = 1.0,
            .defaultElectrons = 2, .baseColor = {0.25f, 0.88f, 1.00f} // Cyan
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 2, .label = "2px", .c2px = 1.0,
            .defaultElectrons = 1, .baseColor = {1.00f, 0.42f, 0.25f} // Coral orange
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 3, .label = "2py", .c2py = 1.0,
            .defaultElectrons = 1, .baseColor = {0.42f, 0.62f, 1.00f} // Electric blue
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 4, .label = "2pz (empty)", .c2pz = 1.0,
            .defaultElectrons = 0, .baseColor = {0.72f, 0.42f, 1.00f} // Violet
        });
        break;

    case HybridizationMode::SP3:
        // Four equivalent tetrahedral lobes pointing toward alternating cube corners
        orbs.push_back(OrbitalDescriptor{
            .id = 1, .label = "sp3 (1)",
            .c2s = 0.5, .c2px = 0.5, .c2py = 0.5, .c2pz = 0.5,
            .defaultElectrons = 1, .baseColor = {0.25f, 0.90f, 1.00f}
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 2, .label = "sp3 (2)",
            .c2s = 0.5, .c2px = 0.5, .c2py = -0.5, .c2pz = -0.5,
            .defaultElectrons = 1, .baseColor = {1.00f, 0.42f, 0.25f}
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 3, .label = "sp3 (3)",
            .c2s = 0.5, .c2px = -0.5, .c2py = 0.5, .c2pz = -0.5,
            .defaultElectrons = 1, .baseColor = {0.38f, 0.95f, 0.52f}
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 4, .label = "sp3 (4)",
            .c2s = 0.5, .c2px = -0.5, .c2py = -0.5, .c2pz = 0.5,
            .defaultElectrons = 1, .baseColor = {0.82f, 0.45f, 1.00f}
        });
        break;

    case HybridizationMode::SP2:
        // Three trigonal planar lobes in XZ plane (120° apart) + unhybridized 2p_y
        orbs.push_back(OrbitalDescriptor{
            .id = 1, .label = "sp2 (1)",
            .c2s = kInvSqrt3, .c2px = kSqrt2Over3,
            .defaultElectrons = 1, .baseColor = {0.25f, 0.90f, 1.00f}
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 2, .label = "sp2 (2)",
            .c2s = kInvSqrt3, .c2px = -kInvSqrt6, .c2pz = kInvSqrt2,
            .defaultElectrons = 1, .baseColor = {1.00f, 0.42f, 0.25f}
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 3, .label = "sp2 (3)",
            .c2s = kInvSqrt3, .c2px = -kInvSqrt6, .c2pz = -kInvSqrt2,
            .defaultElectrons = 1, .baseColor = {0.38f, 0.95f, 0.52f}
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 4, .label = "2py (unhyb)",
            .c2py = 1.0,
            .defaultElectrons = 1, .baseColor = {0.82f, 0.45f, 1.00f}
        });
        break;

    case HybridizationMode::SP:
        // Two linear lobes along ±Z + two perpendicular unhybridized 2p orbitals
        orbs.push_back(OrbitalDescriptor{
            .id = 1, .label = "sp (+Z)",
            .c2s = kInvSqrt2, .c2pz = kInvSqrt2,
            .defaultElectrons = 1, .baseColor = {0.25f, 0.90f, 1.00f}
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 2, .label = "sp (-Z)",
            .c2s = kInvSqrt2, .c2pz = -kInvSqrt2,
            .defaultElectrons = 1, .baseColor = {1.00f, 0.42f, 0.25f}
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 3, .label = "2px (unhyb)",
            .c2px = 1.0,
            .defaultElectrons = 1, .baseColor = {0.38f, 0.95f, 0.52f}
        });
        orbs.push_back(OrbitalDescriptor{
            .id = 4, .label = "2py (unhyb)",
            .c2py = 1.0,
            .defaultElectrons = 1, .baseColor = {0.82f, 0.45f, 1.00f}
        });
        break;
    }

    return orbs;
}

double hybridAngularUpperBound(const OrbitalDescriptor& orbital) {
    // By Cauchy-Schwarz:
    //   |c_s R2s Y_s + R2p (c·u) sqrt(3/4π)|²
    //   <= (c_s²/(4π) + ||c_p||² * 3/(4π)) * (R2s² + R2p²)
    const double cp2 = orbital.c2px * orbital.c2px +
                       orbital.c2py * orbital.c2py +
                       orbital.c2pz * orbital.c2pz;
    const double cs2 = orbital.c2s * orbital.c2s;
    return (cs2 + 3.0 * cp2) / (4.0 * std::numbers::pi);
}

double suggestedCutoffRadius(int n, double zeff) {
    const double z = std::max(zeff, 0.25);
    return (n == 1) ? (12.0 / z) : (22.0 / z);
}

} // namespace carbon
