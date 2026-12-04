#version 300 es

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vNormal;

void main()
{
    vNormal = mat3(uModel) * aNormal; // scalarile sunt uniforme sau pe axe; lumina corecta vine in Lab 9
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}
