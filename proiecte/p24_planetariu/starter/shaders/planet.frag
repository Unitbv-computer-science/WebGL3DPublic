#version 300 es
precision highp float;

#include "frame.glsl"
#include "logdepth.glsl"

// O planeta luminata de Soare. Soarele e o lumina punctuala (nu directionala): e la distanta finita, iar directia spre
// el difera de la o planeta la alta. Toate pozitiile sunt relative la camera (camera e in origine).
in vec3 vWorld;
in vec3 vNormal;
in vec2 vUv;
in float vLogZ;

uniform sampler2D uDay;
uniform sampler2D uNight;
uniform sampler2D uClouds;
uniform vec3 uSunPos;       // relativ la camera
uniform int uKind;          // 0 planeta, 1 Pamantul, 2 Luna
uniform vec3 uAtmosphere;   // culoarea marginii (0 = fara atmosfera)
uniform float uCloudShift;
uniform float uExposure;

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 albedo = texture(uDay, vUv).rgb;
    float shadow = ShadowFactor(vWorld, n); // 1 fara umbre (cerintele comune)

    // TODO (cerinta 4): lumina Soarelui: l = directia spre Soare (uSunPos - vWorld, normalizata), difuz max(dot(n, l), 0)
    // inmultit cu shadow, plus o lumina ambientala foarte mica (in spatiu nu e aproape nimic: ~0,01).
    // Pamantul (uKind == 1): norii (canalul alpha din uClouds, cu uv deplasat cu uCloudShift pe x), luminati la fel;
    // reflexia Soarelui pe apa (Blinn-Phong doar unde albedo e albastru, fara nori); luminile oraselor (uNight) doar pe
    // partea de noapte, cu trecere lina la terminator (smoothstep pe dot(n, l), de exemplu intre 0,08 si -0,12).
    // Planetele cu atmosfera (uAtmosphere != 0): marginea colorata, pow(1 - dot(n, v), 3), doar pe partea luminata.
    vec3 color = albedo;

    fragColor = vec4(color * uExposure * shadow, 1.0);
    WriteDepth(vLogZ);
}
