#version 300 es
precision highp float;

#include "frame.glsl"

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

out vec3 vWorldPosition;
out vec3 vNormal;

void main()
{
    vWorldPosition = aPosition; // terenul e deja in coordonatele lumii
    vNormal = aNormal;
    gl_Position = uProjection * uView * vec4(aPosition, 1.0);
}
