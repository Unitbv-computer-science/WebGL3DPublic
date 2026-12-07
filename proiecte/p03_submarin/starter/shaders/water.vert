#version 300 es
precision highp float;

#include "frame.glsl"
#include "waves.glsl"

layout(location = 0) in vec3 aPosition;

out vec3 vWorldPosition;
out vec3 vNormal;

void main()
{
    // TODO (cerinta 2): valurile. Deplasati varful cu GerstnerOffset(aPosition.xz, normal) din
    // waves.glsl (uniformele le trimite WaveSet::Apply) si folositi normala calculata acolo.
    vec3 p = aPosition;
    vWorldPosition = p;
    vNormal = vec3(0.0, 1.0, 0.0);
    gl_Position = uProjection * uView * vec4(p, 1.0);
}
