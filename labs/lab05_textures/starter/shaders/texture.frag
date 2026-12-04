#version 300 es
precision mediump float;

in vec2 vTexCoord;
in vec3 vColor;

uniform sampler2D uTexture0; // unitatea de texturare 0

// TODO (cerinta 2): uTexture1 (unitatea 1) si factorul de amestec uMix.
// TODO (cerinta 5): uUseVertexColor.

out vec4 fragColor;

void main()
{
    fragColor = texture(uTexture0, vTexCoord);
}
