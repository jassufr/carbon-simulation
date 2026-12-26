# Carbon Atom Quantum Simulation

A real-time **C++20 / OpenGL** quantum orbital visualizer for the **Carbon atom ($Z = 6$, $1s^2 2s^2 2p^2$)**, inspired by [kavan's *Simulating Atoms in C++*](https://www.youtube.com/watch?v=OSAOh4L41Wg) (`kavan010/Atoms`).

## Features (Planned)

- **Carbon Quantum Orbitals with Slater Screening ($Z_{\text{eff}}$)**
  - $1s^2$ core ($Z_{\text{eff}} = 5.70$) and $2s^2 2p^2$ valence ($Z_{\text{eff}} = 3.25$) using Associated Laguerre polynomials and real spherical harmonics.
  - Real-time switching between **Slater $Z_{\text{eff}}$**, **Unscreened $Z = 6$**, and **Custom $Z_{\text{eff}}$**.
- **Orbital Hybridization**
  - Toggle between **Unhybridized ($1s, 2s, 2p_x, 2p_y, 2p_z$)**, **$sp^3$ (tetrahedral)**, **$sp^2$ (trigonal planar)**, and **$sp$ (linear)**.
- **Real-Time 3D OpenGL Point-Cloud Renderer**
  - Soft Gaussian additive glow shader with probability density, wavefunction phase ($+\psi / -\psi$), and orbital identity colormaps.
  - Interactive **cutaway slice plane** to inspect the nested $1s$ core and $2s$ radial node.
- **Dear ImGui Control Panel**
  - Live toggles for individual orbitals, sample count, exposure, point size, colormap, slice plane, and camera reset.
- **Future Extension**
  - Optional volumetric GPU raymarcher mode.

## Roadmap

1. **Milestone 1:** Repository, CMake + `FetchContent` setup (GLFW, GLEW/GLAD, GLM, Dear ImGui), and OpenGL 3.3 window skeleton.
2. **Milestone 2:** Quantum wavefunction solver (Associated Laguerre, real $Y_{l,m}$, hybridization, Monte Carlo / CDF sampling) + normalization unit tests.
3. **Milestone 3:** Smooth spherical orbit camera, additive GLSL point-cloud renderer, colormaps, and cutaway slice plane.
4. **Milestone 4:** Dear ImGui control panel wired to live orbital regeneration and shader uniforms.
5. **Milestone 5:** Visual polish, verification, and documentation.

## Building

Requires **CMake 3.20+** and a **C++20** compiler (tested with `clang++` / llvm-mingw on Windows).

```bash
cmake -B build -G "MinGW Makefiles"
cmake --build build -j
./build/carbon_simulation
```

*(Dependencies are fetched automatically via CMake `FetchContent`.)*

## Reference

- Video: [Simulating Atoms in C++ — kavan](https://www.youtube.com/watch?v=OSAOh4L41Wg)
- Reference repo: [kavan010/Atoms](https://github.com/kavan010/Atoms)
