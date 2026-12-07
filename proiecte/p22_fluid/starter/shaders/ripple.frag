#version 300 es
precision highp float;
precision highp sampler2D;

// Valurelele: ecuatia undelor pe grila. r = inaltimea acum, g = inaltimea la pasul anterior.
// h_nou = (suma celor 4 vecini) / 2 - h_vechi, amortizat. Obstacolele reflecta undele.
in vec2 vUv;
uniform sampler2D uRipple;
uniform sampler2D uObstacles;
uniform vec2 uTexel;
uniform float uDamping;
out vec4 fragColor;

float H(vec2 uv, float center)
{
    if (texture(uObstacles, uv).r > 0.5) {
        return center;
    }
    return texture(uRipple, uv).r;
}

void main()
{
    vec2 c = texture(uRipple, vUv).rg;
    if (texture(uObstacles, vUv).r > 0.5) {
        fragColor = vec4(0.0);
        return;
    }
    float sum = H(vUv - vec2(uTexel.x, 0.0), c.r) + H(vUv + vec2(uTexel.x, 0.0), c.r) +
                H(vUv - vec2(0.0, uTexel.y), c.r) + H(vUv + vec2(0.0, uTexel.y), c.r);
    float h = (sum * 0.5 - c.g) * uDamping;
    fragColor = vec4(h, c.r, 0.0, 1.0);
}
