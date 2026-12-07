#version 300 es
precision highp float;

in vec2 vUv;
in vec4 vColor;
uniform float uFade;   // 0 ziua (cerul albastru acopera stelele), 1 noaptea
out vec4 fragColor;

void main()
{
    float r = length(vUv);
    float a = exp(-r * r * 4.0) * vColor.a * uFade;
    if (a < 0.003) discard;
    fragColor = vec4(vColor.rgb * a, 1.0); // amestec aditiv
}
