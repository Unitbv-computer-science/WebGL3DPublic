#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 v = normalize(uCameraPosition.xyz - vWorldPosition);
    // Apa: albastru foarte inchis, reflexia cerului dupa unghi (Fresnel) si stralucirea lunii.
    float fresnel = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    vec3 color = mix(vec3(0.005, 0.03, 0.05) + uAmbient.rgb * 0.15, uFogColor.rgb, fresnel);
    vec3 h = normalize(uSunDirection.xyz + v);
    color += uSunColor.rgb * pow(max(dot(n, h), 0.0), 180.0) * 3.0;
    fragColor = vec4(ApplyFog(color, vWorldPosition), 1.0);
}
