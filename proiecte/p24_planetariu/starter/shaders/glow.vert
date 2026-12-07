#version 300 es
precision highp float;

#include "frame.glsl"

// Un dreptunghi intors spre camera (billboard) in jurul Soarelui.
layout(location = 0) in vec3 aPosition;

uniform vec3 uCenter;   // relativ la camera
uniform float uSize;

out vec2 vUv;
out float vLogZ;

void main()
{
    vec3 right = vec3(uView[0][0], uView[1][0], uView[2][0]);
    vec3 up = vec3(uView[0][1], uView[1][1], uView[2][1]);
    vec3 world = uCenter + (right * aPosition.x + up * aPosition.y) * uSize;
    vUv = aPosition.xy;
    gl_Position = uProjection * uView * vec4(world, 1.0);
    vLogZ = 1.0 + gl_Position.w;
}
