#version 330 core

in vec3 vColor;
uniform int uIsPoint;
uniform float uAlpha;

out vec4 FragColor;

void main() {
    if (uIsPoint != 0) {
        vec2 c = gl_PointCoord * 2.0 - 1.0;
        float r2 = dot(c, c);
        if (r2 > 1.0) {
            discard;
        }
        float glow = exp(-r2 * 4.5);
        float core = exp(-r2 * 22.0);
        vec3 col = mix(vColor, vec3(1.0, 0.98, 0.92), core * 0.85);
        FragColor = vec4(col * glow * uAlpha, glow * uAlpha);
    } else {
        FragColor = vec4(vColor, uAlpha);
    }
}
