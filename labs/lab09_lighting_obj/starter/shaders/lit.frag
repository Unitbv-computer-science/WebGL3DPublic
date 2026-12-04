#version 300 es
precision mediump float;

in vec3 vNormal;

uniform vec3 uObjectColor;
// TODO (cerinta 1): uToLight (directia spre lumina, normalizata), uLightColor, uAmbient.
// TODO (cerinta 5): uShowNormals.

out vec4 fragColor;

void main()
{
    // TODO (cerinta 1): lumina difuza (Lambert): max(dot(N, L), 0).
    fragColor = vec4(uObjectColor, 1.0);
}
