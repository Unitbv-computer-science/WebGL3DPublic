#version 300 es
precision highp float;
precision highp sampler2D;

// Proiectia: viteza - gradientul presiunii = o viteza fara divergenta (fluid incompresibil).
in vec2 vUv;
uniform sampler2D uPressure;
uniform sampler2D uVelocity;
uniform sampler2D uObstacles;
uniform vec2 uTexel;
out vec4 fragColor;

void main()
{
    // TODO (cerinta 2): viteza - 0.5 * (pR - pL, pT - pB), cu aceleasi reguli la pereti ca in pressure.frag;
    // pe obstacole viteza e 0.
    fragColor = vec4(texture(uVelocity, vUv).xy, 0.0, 1.0);
}
