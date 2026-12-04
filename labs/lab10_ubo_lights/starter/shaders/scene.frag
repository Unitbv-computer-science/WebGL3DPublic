#version 300 es
precision highp float; // aceeasi precizie ca in vertex shader pentru blocurile comune (cerinta 1)

in vec3 vWorldPosition;
in vec3 vNormal;

uniform vec3 uObjectColor;
uniform vec3 uLightPosition; // o singura lumina punctuala
uniform vec3 uLightColor;
uniform vec3 uAmbient;

// TODO (cerinta 2): atenuare cu distanta si reflexie speculara (Blinn-Phong).
// TODO (cerinta 3): struct PointLight { vec3 position; float radius; vec3 color; float intensity; };
//                   uniform PointLight uPoint[8]; uniform int uPointCount;
// TODO (cerinta 4): mutati luminile intr-un uniform block (layout(std140) uniform Lights { ... }).
// TODO (cerinta 5): lanterna (spot light) din pozitia camerei.

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 l = normalize(uLightPosition - vWorldPosition);
    vec3 color = uObjectColor * (uAmbient + max(dot(n, l), 0.0) * uLightColor);
    fragColor = vec4(color, 1.0);
}
