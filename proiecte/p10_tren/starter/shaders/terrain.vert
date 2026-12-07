#version 300 es
precision highp float;

#include "frame.glsl"

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vTexCoords;

void main()
{
    vWorldPosition = aPosition; // terenul e deja in coordonatele lumii
    vNormal = aNormal;
    vTexCoords = aTexCoords;    // u = 0 la vest, v = 1 la nord (randul de sus al imaginii)
    gl_Position = uProjection * uView * vec4(aPosition, 1.0);
}
