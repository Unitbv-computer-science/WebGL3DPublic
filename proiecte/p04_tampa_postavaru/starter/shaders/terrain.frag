#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vTexCoords;

uniform sampler2D uOrtho; // imaginea Sentinel-2 (unitatea 0)

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    // TODO (cerinta 1): culoarea din imaginea satelitara, la coordonatele vTexCoords
    // (u = 0 la vest, v = 1 la nord). Imaginea are deja umbrele de la ora fotografierii:
    // amestecati iluminarea noastra doar partial cu culoarea ei.
    vec3 albedo = vec3(0.35, 0.45, 0.25);
    vec3 color = Lighting(albedo, n, vWorldPosition, 8.0, 0.02);
    fragColor = vec4(ApplyFog(color, vWorldPosition), 1.0);
}
