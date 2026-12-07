#version 300 es
precision highp float;

#include "frame.glsl"

// Globul (si stratul de nori): varfurile sunt deja pe sfera (cu relieful), centrul in origine.
layout(location = 0) in vec3 aPosition;
layout(location = 2) in vec2 aTexCoords; // u = longitudinea, v = latitudinea

uniform float uScale; // 1 pentru glob, putin peste 1 pentru nori

out vec3 vWorld;
out vec2 vUv;

void main()
{
    vWorld = aPosition * uScale;
    vUv = aTexCoords;
    gl_Position = uProjection * uView * vec4(vWorld, 1.0);
}
