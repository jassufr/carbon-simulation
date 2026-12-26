#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in float aDensity;   // Normalized [0, 1]
layout (location = 2) in float aPhase;     // +1.0 or -1.0
layout (location = 3) in float aOrbitalId; // 0..4

uniform mat4 uViewProj;
uniform float uPointSize;
uniform float uCameraDist;
uniform vec3 uSliceNormal;
uniform float uSliceOffset;
uniform int uSliceEnabled;
uniform float uTime;

out float vDensity;
out float vPhase;
out float vOrbitalId;
out float vClipped;

void main() {
    // Subtle breathing / shimmer only when desired (kept tiny so physics stays honest)
    gl_Position = uViewProj * vec4(aPos, 1.0);

    if (uSliceEnabled != 0) {
        float signedDist = dot(aPos, uSliceNormal) - uSliceOffset;
        vClipped = (signedDist > 0.0) ? 1.0 : 0.0;
    } else {
        vClipped = 0.0;
    }

    float viewScale = clamp(4.5 / max(gl_Position.w, 0.35), 0.35, 3.5);
    float densityScale = mix(0.65, 1.35, aDensity);
    gl_PointSize = clamp(uPointSize * viewScale * densityScale, 1.0, 24.0);

    vDensity = aDensity;
    vPhase = aPhase;
    vOrbitalId = aOrbitalId;
}
