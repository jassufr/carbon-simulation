# Carbon Atom Quantum Simulation

A real-time **C++20 / OpenGL 3.3** quantum orbital visualizer for the **Carbon atom ($Z = 6$, $1s^2 2s^2 2p^2$)**, inspired by [kavan's *Simulating Atoms in C++*](https://www.youtube.com/watch?v=OSAOh4L41Wg) (`kavan010/Atoms`).

## Features

- **Slater-Screened Carbon Wavefunctions ($Z_{\text{eff}}$)**
  - Normalized radial wavefunctions using Associated Laguerre polynomials $L_{n-l-1}^{2l+1}(\rho)$ and real Cartesian spherical harmonics $Y_{l,m}^{\text{real}}$.
  - Default Slater screening for Carbon ($Z = 6$): **$1s$ ($Z_{\text{eff}} = 5.70$)** and **$2s, 2p$ ($Z_{\text{eff}} = 3.25$)**, plus **Unscreened ($Z = 6$)**, **Hydrogen-like ($Z = 1$)**, and custom sliders.
- **Orbital Hybridization**
  - Switch live between **Unhybridized ($1s, 2s, 2p_x, 2p_y, 2p_z$)**, **$sp^3$ (tetrahedral, $109.5^\circ$)**, **$sp^2$ (trigonal planar, $120^\circ$)**, and **$sp$ (linear, $180^\circ$)**.
  - Pure orbitals use exact radial CDF + analytical angular sampling; hybrids use radial envelope CDF + Cauchy-Schwarz exact-bound rejection sampling.
- **Real-Time 3D OpenGL Point-Cloud Renderer**
  - Soft Gaussian additive glow sprites (`GL_POINTS`).
  - Three color modes: **Probability Density (Inferno)**, **Wavefunction Phase ($+\psi / -\psi$)**, and **Orbital Identity**.
  - Interactive **GPU cutaway slice plane** (`X`/`Y`/`Z`, offset slider, flip) to inspect the nested $1s$ core and $2s$ radial node.
- **Dear ImGui Control Panel**
  - Live orbital toggles, hybridization & $Z_{\text{eff}}$ selectors, sample count (20k–400k), point size, exposure, opacity, axes/nucleus markers, camera controls, and FPS / sampling-time readout.

## Controls

| Input | Action |
|-------|--------|
| Left-drag | Orbit camera |
| Scroll wheel | Zoom in / out |
| `Space` | Toggle auto-orbit |
| `R` | Reset camera |
| `S` | Toggle cutaway slice plane |
| `1` – `4` | Switch Unhybridized / $sp^3$ / $sp^2$ / $sp$ |
| `Esc` | Quit |

## Building & Testing

Requires **CMake 3.20+** and a **C++20** compiler (tested with `clang++ 22.1.3` / llvm-mingw on Windows). Dependencies (`GLFW`, `GLM`, `GLEW`, `Dear ImGui`) are fetched automatically via CMake `FetchContent`.

```bash
cmake -B build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 8
./build/wavefunction_tests.exe
./build/carbon_simulation.exe
```

## Next Steps (Planned)

- Optional **volumetric GPU raymarcher** mode (similar to kavan's raytracer build)
- Optional toggleable **Carbon-12 nucleus cluster** (6 protons + 6 neutrons)

## Reference

- Video: [Simulating Atoms in C++ — kavan](https://www.youtube.com/watch?v=OSAOh4L41Wg)
- Reference repo: [kavan010/Atoms](https://github.com/kavan010/Atoms)
