#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vDirection;

uniform samplerCube uSkyMap; // cubemap-ul generat de Sky (R = stele, G = nori -> aici nebuloasa)
uniform vec3 uNebulaA;
uniform vec3 uNebulaB;
uniform float uStretch;      // > 0 in timpul saltului in hiperspatiu

out vec4 fragColor;

void main()
{
    vec3 dir = normalize(vDirection);
    vec4 map = texture(uSkyMap, dir);
    vec4 map2 = texture(uSkyMap, dir.zxy);
    // Stelele pe toata sfera (nu doar deasupra orizontului, ca la Sky), nebuloasa din canalul G.
    vec3 color = vec3(map.r) * (1.2 + uStretch * 3.0);
    color += mix(uNebulaA, uNebulaB, map2.g) * pow(map.g, 2.5) * 0.35;
    // Soarele: disc mic si stralucitor (bloom-ul face restul).
    float s = max(dot(dir, uSunDirection.xyz), 0.0);
    color += vec3(1.0, 0.95, 0.85) * (smoothstep(0.9990, 0.9995, s) * 8.0 + pow(s, 400.0) * 1.5 + pow(s, 12.0) * 0.08);
    fragColor = vec4(color, 1.0);
}
