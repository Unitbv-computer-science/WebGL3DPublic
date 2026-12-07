#version 300 es
precision highp float;

#include "frame.glsl"

// Terenul e deja in coordonatele lumii. Coordonatele in imaginea satelitara se calculeaza din x, z:
// u = 0 la vest, v = 1 la nord (randul de sus al imaginii).
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

uniform vec2 uInverseSize; // 1 / latimea, 1 / adancimea terenului (metri)

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vTexCoords;

void main()
{
    vWorldPosition = aPosition;
    vNormal = aNormal;
    vTexCoords = vec2(0.5 + aPosition.x * uInverseSize.x, 0.5 - aPosition.z * uInverseSize.y);
    gl_Position = uProjection * uView * vec4(aPosition, 1.0);
}
