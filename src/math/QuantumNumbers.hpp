#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace carbon {

/// Effective nuclear charge presets for Carbon (Z = 6, 1s² 2s² 2p²).
struct ZeffPreset {
    static constexpr double kSlater1s = 5.70; // 6 - 0.30
    static constexpr double kSlater2sp = 3.25; // 6 - 2*0.85 - 3*0.35
    static constexpr double kUnscreened = 6.00;
    static constexpr double kHydrogenLike = 1.00;
};

enum class HybridizationMode : int {
    Unhybridized = 0, // 1s², 2s², 2p_x, 2p_y, (optional 2p_z)
    SP3 = 1,          // 1s² + 4 tetrahedral sp³ lobes (109.5°)
    SP2 = 2,          // 1s² + 3 trigonal planar sp² lobes (120°) + 2p_y
    SP = 3            // 1s² + 2 linear sp lobes (180°) + 2p_x + 2p_y
};

enum class ZeffMode : int {
    Slater = 0,
    Unscreened = 1,
    HydrogenLike = 2,
    Custom = 3
};

/// Describes a single atomic or hybrid orbital as a normalized linear combination:
///   ψ(r) = c1s·ψ1s + c2s·ψ2s + c2px·ψ2px + c2py·ψ2py + c2pz·ψ2pz
/// where 1s uses Z_eff(1s) and 2s/2p use Z_eff(2s,2p).
struct OrbitalDescriptor {
    int id = 0;
    std::string_view label;
    double c1s = 0.0;
    double c2s = 0.0;
    double c2px = 0.0;
    double c2py = 0.0;
    double c2pz = 0.0;
    int defaultElectrons = 1;
    std::array<float, 3> baseColor{0.4f, 0.7f, 1.0f};

    bool isPure1s() const { return c1s != 0.0 && c2s == 0.0 && c2px == 0.0 && c2py == 0.0 && c2pz == 0.0; }
    bool isPure2s() const { return c1s == 0.0 && c2s != 0.0 && c2px == 0.0 && c2py == 0.0 && c2pz == 0.0; }
    bool isPure2p() const {
        return c1s == 0.0 && c2s == 0.0 &&
               ((c2px != 0.0) + (c2py != 0.0) + (c2pz != 0.0) == 1);
    }
    bool isHybrid() const { return !isPure1s() && !isPure2s() && !isPure2p(); }
    int principalN() const { return isPure1s() ? 1 : 2; }
};

/// Maximum number of distinct orbitals displayed in any mode (1s + 4 valence).
inline constexpr std::size_t kMaxOrbitals = 5;

struct SimulationParams {
    HybridizationMode hybridization = HybridizationMode::Unhybridized;
    ZeffMode zeffMode = ZeffMode::Slater;
    double zeff1s = ZeffPreset::kSlater1s;
    double zeff2sp = ZeffPreset::kSlater2sp;

    std::array<bool, kMaxOrbitals> orbitalEnabled{true, true, true, true, false};
    int totalSamples = 180000;
    uint32_t seed = 42;
};

} // namespace carbon
