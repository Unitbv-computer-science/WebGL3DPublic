#version 300 es
precision highp float;

#include "frame.glsl"

// Terenul poligonului: iarba repetata (16 m), pamant pe pante.
// Extindere: urmele senilelor si craterele dintr-o textura persistenta (vezi README.md).
in vec3 vWorldPosition;
in vec3 vNormal;

uniform sampler2D uGrass;

out vec4 fragColor;

void main()
{
    vec3 p = vWorldPosition;
    vec3 n = normalize(vNormal);
    vec3 grass = texture(uGrass, p.xz / 16.0).rgb * mix(0.85, 1.1, texture(uGrass, p.xz / 97.0).g * 2.0 - 0.6);
    vec3 dirt = vec3(0.42, 0.34, 0.24) * (0.8 + 0.4 * texture(uGrass, p.xz / 7.0).r);
    vec3 albedo = mix(grass, dirt, smoothstep(0.93, 0.8, n.y));
    vec3 color = Lighting(albedo, n, p, 8.0, 0.03);
    fragColor = vec4(ApplyFog(color, p), 1.0);
}
