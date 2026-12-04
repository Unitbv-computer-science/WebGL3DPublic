#version 300 es

layout(location = 0) in vec2 aPosition; // patrat unitate, [-0.5, 0.5]
layout(location = 1) in vec2 aTexCoord; // [0, 1]

uniform vec4 uTransform; // xy = centrul, zw = marimea (in unitati: y intre -1 si 1)
uniform float uAspect;   // latime / inaltime, ca patratele sa ramana patrate
uniform vec4 uUvRect;    // xy = coltul din stanga jos in atlas, zw = marimea in atlas

out vec2 vTexCoord;

void main()
{
    vTexCoord = uUvRect.xy + aTexCoord * uUvRect.zw;
    vec2 position = aPosition * uTransform.zw + uTransform.xy;
    gl_Position = vec4(position.x / uAspect, position.y, 0.0, 1.0);
}
