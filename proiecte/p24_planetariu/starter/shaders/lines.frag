#version 300 es
precision highp float;

#include "logdepth.glsl"

in float vLogZ;
uniform vec4 uColor;
uniform bool uSky;
out vec4 fragColor;

void main()
{
    fragColor = uColor;
    if (uSky) gl_FragDepth = 1.0;
    else WriteDepth(vLogZ);
}
