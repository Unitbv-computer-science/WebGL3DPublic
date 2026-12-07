#version 300 es
precision highp float;

// Cerul vazut din Brasov: gradientul atmosferei (zi, apus, noapte) dupa inaltimea Soarelui si, peste el (uMode 1),
// norii: un strat la 2 km, zgomot fBm care se misca cu vantul, luminat de Soare (alb ziua, portocaliu la apus).
in vec2 vUv;

uniform mat4 uInvViewProj;  // fara translatie
uniform mat3 uLocal;        // scena -> sistemul local (x est, y sus, -z nord)
uniform vec3 uSunDir;       // in sistemul local
uniform vec3 uMoonDir;
uniform float uMoonLight;   // faza Lunii (0..1)
uniform int uMode;          // 0 cerul, 1 norii
uniform float uCloudCover;
uniform float uTime;

out vec4 fragColor;

float Hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float Noise(vec2 p)
{
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(Hash(i), Hash(i + vec2(1, 0)), f.x), mix(Hash(i + vec2(0, 1)), Hash(i + vec2(1, 1)), f.x), f.y);
}
float Fbm(vec2 p)
{
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 5; ++i) {
        s += a * Noise(p);
        p = p * 2.03 + 17.0;
        a *= 0.5;
    }
    return s;
}

void main()
{
    vec4 w = uInvViewProj * vec4(vUv * 2.0 - 1.0, 1.0, 1.0);
    vec3 dir = normalize(uLocal * normalize(w.xyz / w.w));
    float h = dir.y;
    float sunAlt = uSunDir.y;
    float day = smoothstep(-0.16, 0.10, sunAlt);
    float s = max(dot(dir, uSunDir), 0.0);

    if (uMode == 0) {
        vec3 zenith = mix(vec3(0.003, 0.005, 0.014), vec3(0.16, 0.36, 0.78), day);
        vec3 horizon = mix(vec3(0.015, 0.02, 0.035), vec3(0.64, 0.76, 0.92), day);
        vec3 sky = mix(horizon, zenith, pow(clamp(h, 0.0, 1.0), 0.45));
        float twilight = smoothstep(-0.22, -0.02, sunAlt) * (1.0 - smoothstep(0.02, 0.3, sunAlt));
        sky += vec3(1.0, 0.42, 0.12) * twilight * pow(s, 3.0) * (1.0 - clamp(h * 2.5, 0.0, 1.0)) * 0.9;
        sky += vec3(1.0, 0.92, 0.75) * day * (pow(s, 300.0) * 2.0 + pow(s, 12.0) * 0.12);
        // lumina Lunii pe cer (noaptea, cu Luna sus)
        sky += vec3(0.05, 0.06, 0.08) * uMoonLight * smoothstep(0.0, 0.3, uMoonDir.y) * (1.0 - day);
        fragColor = vec4(sky, 1.0);
        return;
    }
    if (h < 0.01 || uCloudCover <= 0.0) discard;
    vec2 p = dir.xz / h * 2.0 + vec2(uTime * 0.02, uTime * 0.008);
    float d = Fbm(p * 0.6);
    float a = smoothstep(1.0 - uCloudCover, 1.12 - uCloudCover * 0.6, d) * smoothstep(0.01, 0.15, h);
    float lightDay = 0.35 + 0.65 * day;
    vec3 sunset = mix(vec3(1.0, 0.55, 0.3), vec3(1.0), smoothstep(0.05, 0.35, sunAlt));
    vec3 c = mix(vec3(0.03, 0.035, 0.045) + vec3(0.05) * uMoonLight, sunset * lightDay, day);
    c *= 0.75 + 0.35 * (1.0 - d) + 0.3 * pow(s, 6.0) * day;
    fragColor = vec4(c, a * 0.92);
}
