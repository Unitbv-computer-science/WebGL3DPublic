#version 300 es
precision highp float;

// Muntii din jurul Brasovului si pamantul (vazute din Piata Sfatului), luminate de cer.
in vec3 vWorld;
in vec3 vNormal;
in vec2 vUv;
in float vLogZ;

uniform sampler2D uTexture;
uniform vec3 uLight;     // lumina cerului (zi / apus / noapte)
uniform vec3 uHaze;      // culoarea orizontului (ceata de departare)

out vec4 fragColor;

void main()
{
    vec3 albedo = texture(uTexture, vUv).rgb;
    vec3 color = albedo * uLight;
    color = mix(color, uHaze, 0.35 * (1.0 - vUv.y));
    fragColor = vec4(color, 1.0);
}
