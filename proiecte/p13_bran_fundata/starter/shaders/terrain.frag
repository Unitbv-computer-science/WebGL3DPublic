#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vTexCoords;

uniform sampler2D uOrtho; // imaginea Sentinel-2 (vara, ~10 m / pixel)

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 albedo = texture(uOrtho, vTexCoords).rgb * 1.1;
    // Imaginea are deja umbrele de la ora la care a fost facuta: iluminarea noastra doar partial.
    vec3 color = Lighting(albedo, n, vWorldPosition, 8.0, 0.02);
    color = mix(color, albedo * (uAmbient.rgb + 0.9 * uSunColor.rgb), 0.35);
    fragColor = vec4(ApplyFog(color, vWorldPosition), 1.0);
}
