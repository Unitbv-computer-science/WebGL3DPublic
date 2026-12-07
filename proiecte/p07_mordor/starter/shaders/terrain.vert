#version 300 es
precision highp float;
precision highp int;

#include "frame.glsl"
#include "relief.glsl"

// Grila plata (x, z); inaltimea si normala se calculeaza aici, din zgomot.
layout(location = 0) in vec3 aPosition;

out vec3 vWorldPosition;
out vec3 vNormal;

void main()
{
    vec2 p = aPosition.xz;
    float h = Height(p);
    vec3 world = vec3(p.x, h, p.y);
    vWorldPosition = world;
    vNormal = HeightNormal(p, h);
    gl_Position = uProjection * uView * vec4(world, 1.0);
}
