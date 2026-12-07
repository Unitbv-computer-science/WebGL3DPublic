#version 300 es
precision highp float;

#include "frame.glsl"

// Senila: ca lit.vert, plus uScroll = distanta parcursa de senila (in lungimi de textura, 1.36 m).
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords;
layout(location = 4) in vec4 aColor;

uniform mat4 uModel;
uniform float uScroll;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vTexCoords;
out vec4 vColor;

void main()
{
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPosition = world.xyz;
    vNormal = mat3(uModel) * aNormal;
    // TODO (cerinta 2): textura se deruleaza in jurul rotilor: deplasati coordonata v (de-a lungul
    // buclei) cu uScroll. Verificati sensul: deasupra, zalele merg spre fata cand tancul inainteaza.
    vTexCoords = aTexCoords;
    vColor = aColor;
    gl_Position = uProjection * uView * world;
}
