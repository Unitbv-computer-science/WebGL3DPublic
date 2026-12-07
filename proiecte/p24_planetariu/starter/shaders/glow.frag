#version 300 es
precision highp float;

#include "logdepth.glsl"

in vec2 vUv;
in float vLogZ;
uniform vec3 uColor;
out vec4 fragColor;

void main()
{
    float r = length(vUv);
    if (r > 1.0) discard;
    float a = exp(-r * 7.0) * 1.6 + exp(-r * 2.5) * 0.25;
    // raze in cruce, slabe
    a += 0.08 * exp(-abs(vUv.x) * 60.0) * (1.0 - r) + 0.08 * exp(-abs(vUv.y) * 60.0) * (1.0 - r);
    fragColor = vec4(uColor * a * (1.0 - r), 1.0);
    WriteDepth(vLogZ);
}
