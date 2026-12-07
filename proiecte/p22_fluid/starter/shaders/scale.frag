#version 300 es
precision highp float;
precision highp sampler2D;

// Copiaza o textura inmultita cu un factor (0 = stergere, 0.8 = presiunea "uitata" partial).
in vec2 vUv;
uniform sampler2D uSource;
uniform float uScale;
out vec4 fragColor;

void main()
{
    fragColor = texture(uSource, vUv) * uScale;
}
