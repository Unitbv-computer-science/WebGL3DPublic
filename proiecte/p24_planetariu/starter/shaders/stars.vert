#version 300 es
precision highp float;

#include "frame.glsl"

// Stelele: un dreptunghi mic pentru fiecare instanta. Instanta are directia stelei (coloana 3 a matricei), marimea in
// pixeli (elementul [0][0]) si culoarea (rgb = temperatura, a = stralucirea, din magnitudine).
layout(location = 0) in vec3 aPosition;
layout(location = 5) in mat4 aInstanceModel;
layout(location = 9) in vec4 aInstanceColor;

uniform vec2 uViewport;
uniform float uSizeScale;

out vec2 vUv;
out vec4 vColor;

void main()
{
    vec3 dir = aInstanceModel[3].xyz;
    vec4 clip = uProjection * vec4(mat3(uView) * dir, 1.0);
    float size = aInstanceModel[0][0] * uSizeScale;
    clip.xy += aPosition.xy * size / uViewport * clip.w;
    gl_Position = clip.xyww; // pe planul indepartat (in spatele tuturor obiectelor)
    vUv = aPosition.xy;
    vColor = aInstanceColor;
}
