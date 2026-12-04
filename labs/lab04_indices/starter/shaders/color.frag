#version 300 es
precision mediump float;

in vec3 vColor;

uniform bool uUseOverride; // conturul se deseneaza cu o culoare fixa
uniform vec3 uOverrideColor;

out vec4 fragColor;

void main()
{
    fragColor = vec4(uUseOverride ? uOverrideColor : vColor, 1.0);
}
