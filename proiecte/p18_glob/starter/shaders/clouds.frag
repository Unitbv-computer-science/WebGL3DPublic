#version 300 es
precision highp float;

#include "frame.glsl"

// Stratul de nori: o sfera putin mai mare, transparenta (alfa din textura), luminata de soare.
in vec3 vWorld;
in vec2 vUv;

uniform sampler2D uClouds;
uniform float uCloudOffset;
uniform float uOpacity;

out vec4 fragColor;

void main()
{
    vec3 N = normalize(vWorld);
    float a = texture(uClouds, vUv + vec2(uCloudOffset, 0.0)).a * uOpacity;
    float ndl = dot(N, uSunDirection.xyz);
    vec3 c = vec3(1.0) * (0.04 + 1.05 * smoothstep(-0.15, 0.35, ndl)) * mix(vec3(1.0, 0.75, 0.55), vec3(1.0), smoothstep(0.0, 0.3, ndl));
    fragColor = vec4(c, a);
}
