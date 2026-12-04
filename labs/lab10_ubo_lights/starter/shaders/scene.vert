#version 300 es

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

// TODO (cerinta 1): inlocuiti uView si uProjection cu un uniform block comun tuturor shaderelor:
//   layout(std140) uniform Camera { mat4 uView; mat4 uProjection; vec3 uCameraPosition; };
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat4 uModel;
uniform mat3 uNormalMatrix;

out vec3 vWorldPosition;
out vec3 vNormal;

void main()
{
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPosition = world.xyz;
    vNormal = uNormalMatrix * aNormal;
    gl_Position = uProjection * uView * world;
}
