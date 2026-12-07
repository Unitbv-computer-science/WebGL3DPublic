#version 300 es
precision highp float;

#include "frame.glsl"

// Orbitele (in scena, relative la camera) si liniile constelatiilor (directii, "la infinit": uSky = true).
layout(location = 0) in vec3 aPosition;
uniform mat4 uModel;
uniform bool uSky;
out float vLogZ;

void main()
{
    if (uSky) {
        vec4 p = uProjection * vec4(mat3(uView) * aPosition, 1.0);
        gl_Position = p.xyww;
        vLogZ = 1.0;
    } else {
        gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
        vLogZ = 1.0 + gl_Position.w;
    }
}
