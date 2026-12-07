#version 300 es
precision highp float;

#include "frame.glsl"

// Frunzele plantelor. Fiecare varf stie cat de sus e pe frunza (aTexCoords.y: 0 la baza, 1 in varf) si
// unde e radacina frunzei (aTangent, folosit aici ca date, nu ca tangenta).
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords;
layout(location = 3) in vec3 aTangent;
layout(location = 4) in vec4 aColor;

uniform mat4 uModel;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vTexCoords;
out vec4 vColor;

void main()
{
    float t = FrameTime(); // timpul in secunde, din blocul Frame
    float h = aTexCoords.y;
    vec3 root = aTangent;
    vec3 offset = vec3(0.0);
    // TODO (cerinta 2): unduirea in curent: offset pe x si z care creste cu h (baza sta pe loc), cu o faza
    // care depinde de radacina (frunzele vecine se misca aproape la fel, cele departate diferit).
    vec4 world = uModel * vec4(aPosition + offset, 1.0);
    vWorldPosition = world.xyz;
    vNormal = mat3(uModel) * aNormal;
    vTexCoords = aTexCoords;
    vColor = aColor;
    gl_Position = uProjection * uView * world;
}
