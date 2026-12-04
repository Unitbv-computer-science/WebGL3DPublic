#version 300 es

layout(location = 0) in vec2 aPosition;
layout(location = 1) in vec3 aColor;

uniform vec2 uOffset;   // deplasarea obiectului (fiecare obiect are pozitia lui)
uniform float uScale;

out vec3 vColor;

void main()
{
    vColor = aColor;
    gl_Position = vec4(aPosition * uScale + uOffset, 0.0, 1.0);
}
