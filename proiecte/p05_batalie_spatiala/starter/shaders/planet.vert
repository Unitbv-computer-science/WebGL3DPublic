#version 300 es
precision highp float;

#include "frame.glsl"

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

uniform mat4 uModel;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec3 vLocal; // pozitia pe sfera unitate: coordonatele "geografice" ale planetei

void main()
{
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPosition = world.xyz;
    vNormal = mat3(uModel) * aNormal;
    vLocal = normalize(aPosition);
    gl_Position = uProjection * uView * world;
}
