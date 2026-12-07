#version 300 es
precision highp float;

#include "frame.glsl"

// Masina, cu iluminarea Blinn-Phong din frame.glsl. Atlasul uAlbedo da culoarea de baza; atlasul uMaterial
// (aceleasi coordonate) da pentru fiecare texel: R metalic, G rugozitate, B ce culoare aleasa se aplica
// (255 vopseaua, 170 janta, 85 etrierul, 40 tapiteria), A emisia (farurile, stopurile).
in vec3 vWorld;
in vec3 vNormal;
in vec2 vUV;

uniform sampler2D uAlbedo;
uniform sampler2D uMaterial;
uniform vec3 uPaint;
uniform vec3 uRimColor;
uniform vec3 uCaliper;
uniform vec3 uTrim;
uniform float uLights;   // 0 = doar luminile de zi, 1 = farurile aprinse
uniform int uPass;       // 0 = piesele opace, 1 = geamurile
uniform vec3 uHighlight; // piesa de sub mouse

out vec4 fragColor;

void main()
{
    vec4 base = texture(uAlbedo, vUV);
    vec4 m = texture(uMaterial, vUV);
    bool glass = m.g < 0.05; // geamurile au rugozitatea aproape 0
    if ((uPass == 0) == glass) discard;

    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing) n = -n;
    float select = m.b * 255.0;
    vec3 albedo = base.rgb;
    if (!gl_FrontFacing) albedo = vec3(0.06);  // fata din spate a tablei: interiorul
    else if (select > 200.0) albedo = uPaint;
    else if (select > 150.0) albedo = uRimColor * base.rgb;
    else if (select > 60.0) albedo = uCaliper;
    else if (select > 20.0) albedo = uTrim * base.rgb;

    // rugozitatea mica => luciu mai concentrat si mai puternic
    float shininess = mix(8.0, 160.0, 1.0 - m.g);
    float specular = mix(0.05, 0.9, 1.0 - m.g);
    vec3 color = Lighting(albedo, n, vWorld, shininess, specular);
    if (gl_FrontFacing) color += base.rgb * m.a * (0.25 + 2.0 * uLights);
    color += uHighlight;
    fragColor = vec4(color, glass ? 0.6 : 1.0);
}
