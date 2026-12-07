#version 300 es
precision highp float;

#include "frame.glsl"
#include "logdepth.glsl"

// Inelele lui Saturn: transparente (alfa din profilul radial), luminate de Soare pe o fata si slab prin transparenta
// pe cealalta, umbrite de planeta (harta de umbre).
in vec3 vWorld;
in vec3 vNormal;
in vec2 vUv;
in float vLogZ;

uniform sampler2D uRings;
uniform vec3 uSunPos;
uniform float uExposure;

out vec4 fragColor;

void main()
{
    vec4 c = texture(uRings, vec2(vUv.x, 0.5));
    if (c.a < 0.01) discard;
    vec3 n = normalize(vNormal);
    vec3 l = normalize(uSunPos - vWorld);
    vec3 v = normalize(-vWorld);
    float lit = dot(n, l), view = dot(n, v);
    float shadow = ShadowFactor(vWorld, lit >= 0.0 ? n : -n);
    // fata neluminata: doar lumina care trece printre particule (mai multa unde inelul e rar)
    float side = lit * view >= 0.0 ? 1.0 : 0.55 * (1.0 - c.a) + 0.08;
    vec3 color = c.rgb * (0.25 + 0.95 * abs(lit)) * side * shadow + c.rgb * 0.01;
    fragColor = vec4(color * uExposure, c.a);
    WriteDepth(vLogZ);
}
