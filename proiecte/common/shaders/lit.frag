#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vTexCoords;
in vec4 vColor;

uniform vec4 uColor;
uniform sampler2D uTexture;
uniform vec3 uEmissive;
uniform float uShininess;
uniform float uSpecular;
uniform bool uVertexColor;
uniform bool uUnlit;
uniform bool uFog;

out vec4 fragColor;

void main()
{
    ClipTest(vWorldPosition);
    vec4 base = uColor * texture(uTexture, vTexCoords);
    if (uVertexColor) {
        base *= vColor;
    }
    if (base.a < 0.02) {
        discard;
    }
    vec3 color = base.rgb;
    if (!uUnlit) {
        vec3 n = normalize(vNormal);
        if (!gl_FrontFacing) n = -n; // fete vazute din spate (frunze, pereti subtiri)
        color = Lighting(base.rgb, n, vWorldPosition, uShininess, uSpecular);
    }
    color += uEmissive;
    if (uFog) {
        color = ApplyFog(color, vWorldPosition);
    }
    fragColor = vec4(color, base.a);
}
