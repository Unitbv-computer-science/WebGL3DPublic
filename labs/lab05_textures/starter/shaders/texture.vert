#version 300 es

layout(location = 0) in vec2 aPosition;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in vec3 aColor;

uniform float uScale;   // marimea patratului pe ecran
uniform float uTiling;  // de cate ori se repeta textura pe patrat

out vec2 vTexCoord;
out vec3 vColor;

void main()
{
    vTexCoord = aTexCoord * uTiling;
    vColor = aColor;
    gl_Position = vec4(aPosition * uScale, 0.0, 1.0);
}
