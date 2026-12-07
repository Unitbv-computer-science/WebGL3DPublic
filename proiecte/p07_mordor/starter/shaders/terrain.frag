#version 300 es
precision highp float;
precision highp int;

#include "frame.glsl"
#include "relief.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;

out vec4 fragColor;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 albedo = vec3(0.3, 0.45, 0.16);
    // TODO (cerinta 2): culoarea pe zone: iarba in Comitat, iarba uscata in tinuturile salbatice,
    // cenusa in Mordor (MordorFactor), stanca pe pante (1 - n.y) si pe varfuri; detalii cu Noise.
    vec3 color = Lighting(albedo, n, vWorldPosition, 8.0, 0.04);
    color = ApplyFog(color, vWorldPosition);
    fragColor = vec4(color, 1.0);
}
