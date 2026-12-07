#version 300 es
precision highp float;

#include "frame.glsl"

layout(location = 0) in vec3 aPosition;

out vec3 vDirection;

void main()
{
    vDirection = aPosition;
    // Doar rotatia camerei (fara translatie): cerul e "la infinit".
    vec4 p = uProjection * mat4(mat3(uView)) * vec4(aPosition, 1.0);
    gl_Position = p.xyww; // z = w => adancimea 1.0, in spatele tuturor obiectelor
}
