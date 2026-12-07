#version 300 es
precision highp float;

#include "frame.glsl"

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords;
layout(location = 4) in vec4 aColor;
layout(location = 5) in mat4 aInstanceModel; // ocupa locatiile 5, 6, 7, 8
layout(location = 9) in vec4 aInstanceColor;

uniform mat4 uModel;
uniform bool uInstanced;
uniform vec2 uUvScale;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vTexCoords;
out vec4 vColor;

void main()
{
    mat4 model = uInstanced ? aInstanceModel * uModel : uModel;
    vec4 world = model * vec4(aPosition, 1.0);
    vWorldPosition = world.xyz;
    vNormal = mat3(model) * aNormal; // scalare uniforma (sau aproape) in proiecte
    vTexCoords = aTexCoords * uUvScale;
    vColor = uInstanced ? aColor * aInstanceColor : aColor;
    gl_Position = uProjection * uView * world;
}
