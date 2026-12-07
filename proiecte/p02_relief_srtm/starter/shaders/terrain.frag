#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    // TODO (cerinta 2): culoarea dupa altitudine: albastru (cel mai jos), verde, galben, maro, alb (varfuri).
    // Normalizati altitudinea vWorldPosition.y la [0, 1] cu minimul si maximul trimise din C++.
    vec3 albedo = vec3(0.6);
    // TODO (cerinta 4): curbele de nivel: o linie subtire la fiecare N metri (mod + fwidth).
    vec3 color = Lighting(albedo, n, vWorldPosition, 16.0, 0.05);
    fragColor = vec4(ApplyFog(color, vWorldPosition), 1.0);
}
