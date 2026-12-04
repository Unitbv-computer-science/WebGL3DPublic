#version 300 es
precision mediump float;

in vec2 vTexCoord;

uniform sampler2D uScene; // imaginea scenei, randata in framebuffer (cerinta 1)
// TODO (cerinta 1): uniform int uEffect;  0 fara efect, 1 tonuri de gri, 2 negativ
// TODO (cerinta 2): uniform vec2 uTexelSize; efecte cu nucleu 3x3: blur, sharpen, contur (Sobel)
// TODO (cerinta 5): uniform sampler2D uBloom; uniform float uBloomStrength;

out vec4 fragColor;

void main()
{
    fragColor = texture(uScene, vTexCoord);
}
