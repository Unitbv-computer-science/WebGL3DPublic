#version 300 es
precision highp float;

#include "frame.glsl"
#include "waves.glsl"

layout(location = 0) in vec3 aPosition;

uniform vec2 uGridOffset; // grila urmareste camera, cu pasul celulei (ca sa nu "alunece")

out vec3 vWorldPosition;
out vec3 vNormal;

void main()
{
    vec2 xz = aPosition.xz + uGridOffset;
    // TODO (cerinta 1): valurile Gerstner: p = (x, 0, z) + GerstnerOffset(xz, normal) (din waves.glsl;
    // uniformele le trimite WaveSet::Apply) si normala calculata acolo.
    vec3 p = vec3(xz.x, 0.0, xz.y);
    vWorldPosition = p;
    vNormal = vec3(0.0, 1.0, 0.0);
    gl_Position = uProjection * uView * vec4(p, 1.0);
}
