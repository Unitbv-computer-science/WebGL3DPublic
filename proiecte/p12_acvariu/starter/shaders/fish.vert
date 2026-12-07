#version 300 es
precision highp float;

#include "frame.glsl"

// Pestele e modelat de-a lungul axei x locale (capul la x = +0.5, coada la x = -0.5, lungimea 1) si
// scalat la desenare (uModel).
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords;
layout(location = 4) in vec4 aColor;

uniform mat4 uModel;
uniform float uPhase; // faza undei (creste in timp, mai repede cand pestele inoata repede)

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vTexCoords;
out vec4 vColor;

void main()
{
    vec3 p = aPosition;
    // TODO (cerinta 5): inotul: o unda laterala (deplasare pe z) care trece de la cap spre coada,
    // sin(uPhase - p.x * k); amplitudinea creste spre coada (capul aproape nu se misca).
    vec4 world = uModel * vec4(p, 1.0);
    vWorldPosition = world.xyz;
    vNormal = mat3(uModel) * aNormal;
    vTexCoords = aTexCoords;
    vColor = aColor;
    gl_Position = uProjection * uView * world;
}
