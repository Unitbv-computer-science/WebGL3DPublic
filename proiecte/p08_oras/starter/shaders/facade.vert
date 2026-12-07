#version 300 es
precision highp float;

#include "frame.glsl"

// Peretii cladirilor sunt deja in coordonatele lumii (un singur mesh pentru tot orasul).
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords; // u = travee, v = etaje (de la sol)
layout(location = 4) in vec4 aColor;     // rgb = culoarea fatadei, a = numar aleator al cladirii

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vTexCoords;
out vec4 vColor;

void main()
{
    vWorldPosition = aPosition;
    vNormal = aNormal;
    vTexCoords = aTexCoords;
    vColor = aColor;
    gl_Position = uProjection * uView * vec4(aPosition, 1.0);
}
