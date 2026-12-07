#version 300 es
precision highp float;

#include "frame.glsl"

layout(location = 0) in vec3 aPosition;
uniform mat4 uModel;
out vec3 vWorldPosition;
out vec4 vClip;

void main()
{
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPosition = world.xyz;
    vClip = uProjection * uView * world;
    gl_Position = vClip;
}
