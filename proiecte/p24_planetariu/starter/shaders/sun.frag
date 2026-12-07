#version 300 es
precision highp float;

#include "frame.glsl"
#include "logdepth.glsl"

// Soarele: granulatia (zgomot 3D care curge incet) si intunecarea spre margine (limb darkening).
in vec3 vWorld;
in vec3 vNormal;
in vec2 vUv;
in float vLogZ;

uniform float uTime;

out vec4 fragColor;

float Hash(vec3 p)
{
    p = fract(p * 0.3183099 + 0.1);
    p *= 17.0;
    return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

float Noise(vec3 x)
{
    vec3 i = floor(x);
    vec3 f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(Hash(i), Hash(i + vec3(1, 0, 0)), f.x), mix(Hash(i + vec3(0, 1, 0)), Hash(i + vec3(1, 1, 0)), f.x), f.y),
               mix(mix(Hash(i + vec3(0, 0, 1)), Hash(i + vec3(1, 0, 1)), f.x), mix(Hash(i + vec3(0, 1, 1)), Hash(i + vec3(1, 1, 1)), f.x), f.y),
               f.z);
}

void main()
{
    vec3 n = normalize(vNormal);
    vec3 v = normalize(-vWorld);
    float mu = max(dot(n, v), 0.0);
    vec3 p = n * 40.0 + vec3(0.0, uTime * 0.05, 0.0);
    float g = 0.5 * Noise(p) + 0.25 * Noise(p * 2.1) + 0.125 * Noise(p * 4.3);
    float spots = smoothstep(0.78, 0.86, Noise(n * 6.0 + 3.0)) * smoothstep(0.6, 0.2, abs(n.y));
    vec3 base = vec3(1.0, 0.80, 0.48);
    float limb = 0.3 + 0.7 * pow(mu, 0.45);
    vec3 color = base * limb * (0.8 + 0.45 * g) * (1.0 - 0.7 * spots) * 2.4;
    fragColor = vec4(color, 1.0);
    WriteDepth(vLogZ);
}
