#version 300 es
precision mediump float;

in vec3 vNormal;

uniform vec4 uColor; // alpha < 1 pentru obiectele transparente

out vec4 fragColor;

void main()
{
    // O umbrire simpla, doar ca formele sa se distinga (iluminarea propriu-zisa este in Lab 9).
    float shade = 0.55 + 0.45 * max(dot(normalize(vNormal), normalize(vec3(0.4, 1.0, 0.3))), 0.0);
    fragColor = vec4(uColor.rgb * shade, uColor.a);
}
