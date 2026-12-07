#version 300 es
precision highp float;

#include "frame.glsl"

// Planetele, Soarele, inelele: coordonatele sunt relative la camera (camera in origine, uView = doar rotatia).
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords;

uniform mat4 uModel;

out vec3 vWorld;
out vec3 vNormal;
out vec2 vUv;
out float vLogZ;

void main()
{
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorld = world.xyz;
    vNormal = mat3(uModel) * aNormal;
    vUv = aTexCoords;
    gl_Position = uProjection * uView * world;
    vLogZ = 1.0 + gl_Position.w;
}
