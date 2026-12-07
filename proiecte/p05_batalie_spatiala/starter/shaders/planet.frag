#version 300 es
precision highp float;

#include "frame.glsl"
#include "noise3.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;
in vec3 vLocal; // pozitia pe sfera unitate (fara cusaturi, ca si coordonate pentru zgomot)

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    // TODO (cerinta 3): suprafata planetei din zgomot 3D (Fbm3(vLocal * frecventa, octave) din
    // noise3.glsl): oceane si continente dupa un prag, calote polare dupa abs(vLocal.y), nori
    // care se rotesc incet (FrameTime()). Apoi atmosfera: o sfera putin mai mare, desenata aditiv,
    // groasa la margine (1 - dot(n, v)) si doar pe partea luminata.
    vec3 albedo = vec3(0.2, 0.35, 0.6);
    float diffuse = max(dot(n, uSunDirection.xyz), 0.0);
    fragColor = vec4(albedo * (uSunColor.rgb * diffuse + 0.02), 1.0);
}
