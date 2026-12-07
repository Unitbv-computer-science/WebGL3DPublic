#version 300 es
precision highp float;
precision highp sampler2D;

// Adauga o "pata" gaussiana: cerneala, un impuls de viteza sau un valurel. Pe obstacole nu se schimba nimic.
in vec2 vUv;

uniform sampler2D uTarget;
uniform sampler2D uObstacles;
uniform vec2 uPoint;   // centrul (uv)
uniform float uRadius; // raza (uv)
uniform vec4 uValue;

out vec4 fragColor;

void main()
{
    vec4 base = texture(uTarget, vUv);
    // TODO (cerinta 3): pe obstacole se pastreaza base; altfel base + g * uValue, cu g = exp(-|d|^2 / r^2),
    // d = vUv - uPoint si r = uRadius (totul in coordonate uv).
    fragColor = base;
}
