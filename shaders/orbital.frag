#version 330 core

in float vDensity;
in float vPhase;
in float vOrbitalId;
in float vClipped;

uniform int uColorMode;     // 0 = Probability (Inferno), 1 = Phase (+ψ/-ψ), 2 = Orbital Identity
uniform float uExposure;
uniform float uBaseAlpha;
uniform vec3 uOrbitalColors[5];

out vec4 FragColor;

// Smooth Inferno-inspired ramp for high-contrast luminous quantum clouds
vec3 colormapInferno(float t) {
    t = clamp(t, 0.0, 1.0);
    const vec3 c0 = vec3(0.06, 0.02, 0.18);
    const vec3 c1 = vec3(0.38, 0.07, 0.45);
    const vec3 c2 = vec3(0.78, 0.21, 0.26);
    const vec3 c3 = vec3(0.98, 0.62, 0.10);
    const vec3 c4 = vec3(1.00, 0.96, 0.72);
    if (t < 0.25) return mix(c0, c1, t / 0.25);
    if (t < 0.50) return mix(c1, c2, (t - 0.25) / 0.25);
    if (t < 0.75) return mix(c2, c3, (t - 0.50) / 0.25);
    return mix(c3, c4, (t - 0.75) / 0.25);
}

void main() {
    if (vClipped > 0.5) {
        discard;
    }

    vec2 centered = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(centered, centered);
    if (r2 > 1.0) {
        discard;
    }

    // Soft Gaussian sprite falloff
    float sprite = exp(-r2 * 3.8);

    vec3 color;
    if (uColorMode == 0) {
        // Probability density (kavan-style luminous heat map)
        color = colormapInferno(vDensity);
    } else if (uColorMode == 1) {
        // Wavefunction phase: cyan/blue for +ψ, coral/magenta for -ψ
        vec3 posColor = mix(vec3(0.10, 0.35, 0.95), vec3(0.45, 0.95, 1.00), vDensity);
        vec3 negColor = mix(vec3(0.85, 0.15, 0.35), vec3(1.00, 0.65, 0.25), vDensity);
        color = (vPhase >= 0.0) ? posColor : negColor;
    } else {
        // Distinct tint per orbital (1s, 2s, 2p / hybrids)
        int idx = clamp(int(vOrbitalId + 0.5), 0, 4);
        vec3 base = uOrbitalColors[idx];
        color = mix(base * 0.35, base * 1.25 + vec3(0.18), vDensity);
    }

    float intensity = mix(0.28, 1.0, vDensity * vDensity);
    float alpha = sprite * uBaseAlpha * uExposure * intensity;
    FragColor = vec4(color * alpha, alpha);
}
