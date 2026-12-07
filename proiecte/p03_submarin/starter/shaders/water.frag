#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;

uniform bool uUnderwater;

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 v = normalize(uCameraPosition.xyz - vWorldPosition);
    // Apa semitransparenta: culoarea marii + stralucirea soarelui.
    vec3 color = vec3(0.05, 0.25, 0.32) * (uAmbient.rgb + uSunColor.rgb * max(n.y, 0.0) * 0.6);
    vec3 h = normalize(uSunDirection.xyz + v);
    color += uSunColor.rgb * pow(max(dot(n, h), 0.0), 256.0) * 2.0 * uSunDirection.w;
    // TODO (cerinta 3): privita de sub apa (uUnderwater), suprafata arata altfel (vezi README).
    // Bonus: reflexie si refractie cu doua framebuffere + Fresnel in loc de transparenta.
    fragColor = vec4(ApplyFog(color, vWorldPosition), 0.75);
}
