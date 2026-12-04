#version 300 es

layout(location = 0) in vec2 aPosition; // deja in unitati (y intre -1 si 1)
layout(location = 1) in vec2 aTexCoord; // [0, 1] pe fiecare dala
layout(location = 2) in float aLayer;   // numarul celulei din atlas (= stratul din texture array)

uniform vec4 uTransform; // xy = deplasare, zw = scalare
uniform float uAspect;

out vec2 vTexCoord;
flat out float vLayer; // aceeasi valoare pe toata dala, fara interpolare

void main()
{
    vTexCoord = aTexCoord;
    vLayer = aLayer;
    vec2 position = aPosition * uTransform.zw + uTransform.xy;
    gl_Position = vec4(position.x / uAspect, position.y, 0.0, 1.0);
}
