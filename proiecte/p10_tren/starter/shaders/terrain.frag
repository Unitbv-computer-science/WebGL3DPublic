#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vTexCoords;

uniform sampler2D uOrtho;   // imaginea Sentinel-2 (12 m / pixel, culori naturale)
uniform sampler2D uDetail;  // zgomot gri, repetat des (detaliu de aproape)

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 ortho = texture(uOrtho, vTexCoords).rgb;
    float d = length(uCameraPosition.xyz - vWorldPosition);
    float detail = texture(uDetail, vWorldPosition.xz / 25.0).r;
    vec3 albedo = ortho * mix(0.75 + 0.5 * detail, 1.0, smoothstep(300.0, 1500.0, d)) * 1.1;

    // Imaginea are deja umbrele de la ora la care a fost facuta: iluminarea noastra doar partial.
    vec3 color = Lighting(albedo, n, vWorldPosition, 8.0, 0.02);
    color = mix(color, albedo * (uAmbient.rgb + 0.9 * uSunColor.rgb), 0.35);

    // Noaptea: luminile localitatilor (zonele construite: gri / caramiziu, nu verzi).
    float green = ortho.g - max(ortho.r, ortho.b);
    float built = smoothstep(0.0, -0.04, green) * smoothstep(0.2, 0.36, dot(ortho, vec3(0.33)));
    // Aproape: becuri mici (un punct in unele celule de 9 m); departe: o stralucire medie (altfel ar clipi).
    vec2 cell = floor(vWorldPosition.xz / 9.0);
    float h = fract(sin(dot(cell, vec2(12.9898, 78.233))) * 43758.5453);
    vec2 offset = vec2(fract(h * 7.31), fract(h * 3.17)) * 0.6 - 0.3;
    float bulb = step(0.55, h) * smoothstep(0.11, 0.03, length(fract(vWorldPosition.xz / 9.0) - 0.5 - offset)) * 4.0;
    float lights = mix(bulb, 0.35, smoothstep(400.0, 2500.0, d));
    color += vec3(1.0, 0.72, 0.4) * built * lights * (1.0 - uSunDirection.w);

    fragColor = vec4(ApplyFog(color, vWorldPosition), 1.0);
}
