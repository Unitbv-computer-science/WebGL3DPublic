#version 300 es
precision highp float;
precision highp sampler2D;

#include "frame.glsl"

// Suprafata iazului: cerneala transportata de fluid, valurelele (normala din gradientul inaltimii),
// fundul vazut prin apa (mai inchis unde e adanc), reflexia cerului cu Fresnel, umbrele.
in vec3 vWorldPosition;
in vec4 vClip; // pozitia pe ecran (pentru o reflexie planara, extindere)

uniform sampler2D uDye;        // rgb = culoarea * cantitatea, a = cantitatea
uniform sampler2D uRipple;     // r = inaltimea valurelelor
uniform sampler2D uBottom;     // pietrisul de pe fund
uniform sampler2D uDebug;      // campul afisat in modurile de depanare
uniform samplerCube uSkyMap;
uniform vec3 uSkyTop;
uniform vec3 uSkyHorizon;
uniform float uCloudCover;
uniform float uDomain;
uniform int uViewMode;         // 0 normal, 1 viteza, 2 presiune, 3 vorticitate, 4 obstacole

out vec4 fragColor;

const float kPi = 3.14159265;

float PondRadius(float theta)
{
    return 6.0 + 0.8 * sin(2.0 * theta + 0.5) + 0.45 * sin(3.0 * theta + 1.7) + 0.25 * sin(5.0 * theta + 0.3);
}

vec3 SkyColor(vec3 dir)
{
    float up = max(dir.y, 0.0);
    vec3 color = mix(uSkyHorizon, uSkyTop, pow(up, 0.6));
    float s = max(dot(dir, uSunDirection.xyz), 0.0);
    color += vec3(1.0, 0.95, 0.8) * pow(s, 64.0) * 0.35 * uSunDirection.w;
    vec4 map = texture(uSkyMap, dir);
    float cloud = smoothstep(1.0 - uCloudCover, 1.0 - uCloudCover + 0.3, map.g) * smoothstep(0.0, 0.12, dir.y);
    color = mix(color, mix(vec3(0.08, 0.09, 0.12), vec3(1.0), uSunDirection.w), cloud * 0.9);
    color += vec3(map.r) * (1.0 - uSunDirection.w) * smoothstep(0.0, 0.2, dir.y);
    return color;
}

vec3 Debug(vec2 uv)
{
    vec4 d = texture(uDebug, uv);
    if (uViewMode == 1) {
        return vec3(0.5 + d.xy * 0.6, 0.5) * min(length(d.xy) * 2.0, 1.0); // directia in culoare
    }
    if (uViewMode == 2) {
        return d.r > 0.0 ? vec3(1.0, 0.3, 0.1) * min(d.r * 4.0, 1.0) : vec3(0.1, 0.4, 1.0) * min(-d.r * 4.0, 1.0);
    }
    if (uViewMode == 3) {
        return d.r > 0.0 ? vec3(1.0, 0.85, 0.1) * min(d.r * 1.5, 1.0) : vec3(0.2, 0.9, 1.0) * min(-d.r * 1.5, 1.0);
    }
    return d.r > 0.5 ? vec3(0.8, 0.2, 0.2) : vec3(0.05, 0.1, 0.12);
}

void main()
{
    ClipTest(vWorldPosition);
    vec2 uv = vWorldPosition.xz / uDomain + 0.5;
    vec2 texel = 1.0 / vec2(textureSize(uRipple, 0));

    // normala: valurelele simulate + unde mici procedurale (vantul usor)
    float hL = texture(uRipple, uv - vec2(texel.x, 0.0)).r;
    float hR = texture(uRipple, uv + vec2(texel.x, 0.0)).r;
    float hB = texture(uRipple, uv - vec2(0.0, texel.y)).r;
    float hT = texture(uRipple, uv + vec2(0.0, texel.y)).r;
    float cell = uDomain * texel.x;
    vec3 n = vec3(-(hR - hL) / (2.0 * cell), 1.0, -(hT - hB) / (2.0 * cell));
    float t = FrameTime();
    vec2 p = vWorldPosition.xz;
    n.x += 0.025 * sin(p.x * 3.1 + t * 1.7) * cos(p.y * 2.3 - t * 1.3);
    n.z += 0.025 * cos(p.x * 2.7 - t * 1.1) * sin(p.y * 3.4 + t * 1.9);
    n = normalize(n);

    if (uViewMode != 0) {
        fragColor = vec4(Debug(uv) + 0.15 * vec3(max(dot(n, uSunDirection.xyz), 0.0)), 1.0);
        return;
    }

    vec3 v = normalize(uCameraPosition.xyz - vWorldPosition);

    // fundul: adancimea dupa distanta pana la mal (acelasi contur ca in make_assets.py)
    float r = length(p);
    float R = PondRadius(atan(p.y, p.x));
    float depth = mix(0.9, 0.05, smoothstep(0.3 * R, R, r));
    vec2 refractUv = (p + n.xz * depth * 0.6 - v.xz / max(v.y, 0.2) * depth * 0.5) * 0.5;
    vec3 pebbles = texture(uBottom, refractUv).rgb;
    vec3 tint = exp(-vec3(1.6, 0.75, 0.9) * depth * 2.2);
    vec3 bottom = Lighting(pebbles * tint * 0.9, vec3(0.0, 1.0, 0.0), vWorldPosition, 8.0, 0.0);
    bottom += vec3(0.01, 0.03, 0.03) * (1.0 - tint);

    // TODO (cerinta 4): cerneala si reflexia.
    //  - dye = texture(uDye, uv): rgb = culoarea * cantitatea, a = cantitatea; pigmentul = dye.rgb / dye.a
    //    (atentie la impartirea la 0), acoperirea = 1 - exp(-2.2 * cantitatea);
    //  - culoarea cernelii luminata cu Lighting(pigment, n, vWorldPosition, 24.0, 0.05);
    //  - suprafata = mix(bottom, cerneala, acoperirea);
    //  - Fresnel (Schlick): F = 0.02 + 0.98 * (1 - max(dot(n, v), 0))^5; reflexia cerului: SkyColor(reflect(-v, n));
    //  - color = mix(suprafata, reflexia, F) (cerneala groasa reflecta mai putin).
    vec3 color = bottom;
    float cover = 0.0;

    // stralucirea soarelui pe apa (doar unde nu e umbra)
    vec3 h = normalize(uSunDirection.xyz + v);
    float shadow = ShadowFactor(vWorldPosition, n);
    color += uSunColor.rgb * pow(max(dot(n, h), 0.0), 400.0) * 3.0 * shadow * uSunDirection.w * (1.0 - cover * 0.5);
    fragColor = vec4(ApplyFog(color, vWorldPosition), 1.0);
}
