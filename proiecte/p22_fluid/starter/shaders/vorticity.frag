#version 300 es
precision highp float;
precision highp sampler2D;

// Vorticity confinement (Fedkiw, Stam, Jensen 2001): advectia pe grila "toceste" vartejurile mici; o forta
// orientata spre maximul |rotor| (si perpendiculara pe gradientul lui) le readuce.
in vec2 vUv;
uniform sampler2D uVelocity;
uniform sampler2D uCurl;
uniform sampler2D uObstacles;
uniform vec2 uTexel;
uniform float uStrength;
uniform float uDt;
out vec4 fragColor;

void main()
{
    vec2 vel = texture(uVelocity, vUv).xy;
    if (texture(uObstacles, vUv).r > 0.5) {
        fragColor = vec4(0.0);
        return;
    }
    float L = texture(uCurl, vUv - vec2(uTexel.x, 0.0)).r;
    float R = texture(uCurl, vUv + vec2(uTexel.x, 0.0)).r;
    float B = texture(uCurl, vUv - vec2(0.0, uTexel.y)).r;
    float T = texture(uCurl, vUv + vec2(0.0, uTexel.y)).r;
    float C = texture(uCurl, vUv).r;
    vec2 force = 0.5 * vec2(abs(T) - abs(B), abs(R) - abs(L));
    force /= length(force) + 1e-5;
    force *= uStrength * C * uTexel.x * 16.0; // aceeasi intensitate la orice rezolutie
    force.y *= -1.0;
    fragColor = vec4(vel + force * uDt, 0.0, 1.0);
}
