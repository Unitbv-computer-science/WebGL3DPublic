#version 300 es
precision highp float;

#include "frame.glsl"

// Globul: harta fizica luminata de soare, cu umbrele norilor.
in vec3 vWorld;
in vec2 vUv;

uniform sampler2D uDay;
uniform sampler2D uNormals;   // rgb = normala in spatiul tangent (est, nord, sus), a = apa
uniform sampler2D uClouds;    // a = acoperirea cu nori
uniform float uRelief;        // cat de tare se vede normal map-ul
uniform float uCloudOffset;   // norii se misca pe longitudine
uniform float uCloudShadow;

out vec4 fragColor;

void main()
{
    vec3 N = normalize(vWorld);
    vec3 n = N;
    // TODO (cerinta 2): relieful prin normal map: baza tangenta din longitudine si latitudine (T = est =
    // (cos lon, 0, -sin lon), B = nord = (-sin lat sin lon, cos lat, -sin lat cos lon)), normala din textura
    // (rgb * 2 - 1, cu x si y inmultite cu uRelief), n = normalize(T * x + B * y + N * z).

    vec3 albedo = texture(uDay, vUv).rgb;
    vec3 L = uSunDirection.xyz;
    float shadow = ShadowFactor(vWorld, N);
    float clouds = texture(uClouds, vUv + vec2(uCloudOffset, 0.0)).a * uCloudShadow;
    float light = max(dot(n, L), 0.0) * shadow * (1.0 - 0.55 * clouds);
    fragColor = vec4(albedo * (uAmbient.rgb + uSunColor.rgb * light), 1.0);
}
