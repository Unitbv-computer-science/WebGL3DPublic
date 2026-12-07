// Blocul uniform comun tuturor shaderelor proiectelor (vezi FrameUniforms in Common.h).
// Se include cu: #include "frame.glsl"  (LoadShader inlocuieste linia cu acest fisier).

precision highp int; // blocul uniform trebuie sa aiba aceeasi precizie in ambele etape

const int kMaxPointLights = 32;
const int kMaxSpotLights = 8;

layout(std140) uniform Frame {
    mat4 uView;
    mat4 uProjection;
    mat4 uShadowMatrix;      // lume -> [0,1]^3 in harta de umbre
    vec4 uCameraPosition;    // xyz, w = timpul in secunde
    vec4 uSunDirection;      // xyz = directia spre soare, w = factorul de zi (1 zi, 0 noapte)
    vec4 uSunColor;          // rgb, w = 1 daca umbrele sunt active
    vec4 uAmbient;           // rgb, w = bias-ul umbrelor
    vec4 uFogColor;          // rgb, w = densitatea cetii
    vec4 uClipPlane;         // planul de taiere (0 = dezactivat)
    ivec4 uLightCounts;      // x = lumini punctuale, y = spot-uri
    vec4 uPointPosRadius[kMaxPointLights];
    vec4 uPointColor[kMaxPointLights];        // rgb * intensitate
    vec4 uSpotPosRange[kMaxSpotLights];
    vec4 uSpotDirOuter[kMaxSpotLights];       // xyz directia, w = cos(unghi exterior)
    vec4 uSpotColorInner[kMaxSpotLights];     // rgb * intensitate, w = cos(unghi interior)
};

float FrameTime() { return uCameraPosition.w; }

#ifdef FRAGMENT
uniform highp sampler2D uShadowMap;

// Pastreaza doar fragmentele din fata planului de taiere (reflexia/refractia apei).
void ClipTest(vec3 p)
{
    if (any(notEqual(uClipPlane, vec4(0.0))) && dot(uClipPlane, vec4(p, 1.0)) < 0.0) {
        discard;
    }
}

// 1 = luminat, 0 = in umbra. PCF 3x3: media a 9 comparatii vecine (margini mai moi).
float ShadowFactor(vec3 p, vec3 n)
{
    if (uSunColor.w < 0.5) {
        return 1.0;
    }
    vec4 s = uShadowMatrix * vec4(p, 1.0);
    s.xyz /= s.w;
    if (s.x < 0.0 || s.x > 1.0 || s.y < 0.0 || s.y > 1.0 || s.z > 1.0) {
        return 1.0;
    }
    float bias = uAmbient.w * (1.0 + 2.0 * (1.0 - max(dot(n, uSunDirection.xyz), 0.0)));
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float lit = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float depth = texture(uShadowMap, s.xy + vec2(x, y) * texel).r;
            lit += (s.z - bias) <= depth ? 1.0 : 0.0;
        }
    }
    return lit / 9.0;
}

// Blinn-Phong pentru o lumina cu directia l (spre lumina) si culoarea c.
vec3 ShadeLight(vec3 albedo, vec3 n, vec3 v, vec3 l, vec3 c, float shininess, float specular)
{
    float diffuse = max(dot(n, l), 0.0);
    vec3 h = normalize(l + v);
    float spec = diffuse > 0.0 ? pow(max(dot(n, h), 0.0), shininess) * specular : 0.0;
    return c * (diffuse * albedo + spec);
}

// Iluminarea completa: ambient + soare (cu umbre) + lumini punctuale + spot-uri.
vec3 Lighting(vec3 albedo, vec3 n, vec3 p, float shininess, float specular)
{
    vec3 v = normalize(uCameraPosition.xyz - p);
    vec3 color = uAmbient.rgb * albedo;
    color += ShadowFactor(p, n) * ShadeLight(albedo, n, v, uSunDirection.xyz, uSunColor.rgb, shininess, specular);

    for (int i = 0; i < kMaxPointLights; ++i) {
        if (i >= uLightCounts.x) break;
        vec3 toLight = uPointPosRadius[i].xyz - p;
        float d = length(toLight);
        float falloff = clamp(1.0 - pow(d / uPointPosRadius[i].w, 2.0), 0.0, 1.0);
        float attenuation = falloff * falloff / (1.0 + 0.1 * d * d);
        color += ShadeLight(albedo, n, v, toLight / max(d, 1e-4), uPointColor[i].rgb * attenuation, shininess, specular);
    }
    for (int i = 0; i < kMaxSpotLights; ++i) {
        if (i >= uLightCounts.y) break;
        vec3 toLight = uSpotPosRange[i].xyz - p;
        float d = length(toLight);
        vec3 l = toLight / max(d, 1e-4);
        float cosAngle = dot(-l, uSpotDirOuter[i].xyz);
        float cone = smoothstep(uSpotDirOuter[i].w, uSpotColorInner[i].w, cosAngle);
        float falloff = clamp(1.0 - pow(d / uSpotPosRange[i].w, 2.0), 0.0, 1.0);
        color += ShadeLight(albedo, n, v, l, uSpotColorInner[i].rgb * cone * falloff * falloff, shininess, specular);
    }
    return color;
}

// Ceata exponentiala patratica, cu culoarea din Frame.
vec3 ApplyFog(vec3 color, vec3 p)
{
    float d = length(uCameraPosition.xyz - p) * uFogColor.w;
    return mix(uFogColor.rgb, color, exp(-d * d));
}
#endif
