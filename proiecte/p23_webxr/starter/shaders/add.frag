#version 300 es
precision highp float;

// uMode 0: textura (razele de lumina, la jumatate de rezolutie) netezita cu 5 esantioane, adunata peste scena.
// uMode 1: negru cu transparenta uAlpha (trecerea la teleportare).
in vec2 vUv;
uniform sampler2D uTexture;
uniform int uMode;
uniform float uAlpha;
out vec4 fragColor;

void main()
{
    if (uMode == 1) {
        fragColor = vec4(0.0, 0.0, 0.0, clamp(uAlpha, 0.0, 1.0));
        return;
    }
    vec2 texel = 1.0 / vec2(textureSize(uTexture, 0));
    vec3 c = texture(uTexture, vUv).rgb * 0.4;
    c += texture(uTexture, vUv + vec2(1.5, 0.5) * texel).rgb * 0.15;
    c += texture(uTexture, vUv + vec2(-1.5, -0.5) * texel).rgb * 0.15;
    c += texture(uTexture, vUv + vec2(-0.5, 1.5) * texel).rgb * 0.15;
    c += texture(uTexture, vUv + vec2(0.5, -1.5) * texel).rgb * 0.15;
    fragColor = vec4(c, 1.0);
}
