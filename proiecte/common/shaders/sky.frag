#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vDirection;

uniform samplerCube uSkyMap; // R = stele, G = nori (generate procedural in Sky::Init)
uniform vec3 uSkyTop;
uniform vec3 uSkyHorizon;
uniform float uCloudCover;

out vec4 fragColor;

vec3 RotateY(vec3 d, float a)
{
    float c = cos(a), s = sin(a);
    return vec3(c * d.x - s * d.z, d.y, s * d.x + c * d.z);
}

void main()
{
    vec3 dir = normalize(vDirection);
    float day = uSunDirection.w;
    float up = max(dir.y, 0.0);

    vec3 color = mix(uSkyHorizon, uSkyTop, pow(up, 0.6));
    if (dir.y < 0.0) {
        color = mix(uSkyHorizon, uSkyHorizon * 0.55, min(-dir.y * 4.0, 1.0));
    }

    // Soarele (ziua) sau luna (noaptea): disc + halou.
    float s = max(dot(dir, uSunDirection.xyz), 0.0);
    vec3 discColor = mix(vec3(0.85, 0.88, 1.0), vec3(1.0, 0.95, 0.8), day);
    color += discColor * (smoothstep(0.9994, 0.9997, s) * 3.0 + pow(s, 64.0) * 0.35 * (0.3 + day));

    // Stelele se vad doar noaptea si doar deasupra orizontului.
    vec4 map = texture(uSkyMap, RotateY(dir, FrameTime() * 0.004));
    color += vec3(map.r) * (1.0 - day) * smoothstep(0.0, 0.2, dir.y);

    // Norii: pragul depinde de cat de innorat e cerul.
    float cloud = smoothstep(1.0 - uCloudCover, 1.0 - uCloudCover + 0.3, map.g) * smoothstep(0.0, 0.12, dir.y);
    vec3 cloudColor = mix(vec3(0.08, 0.09, 0.12), vec3(1.0), day) * (0.75 + 0.25 * s);
    color = mix(color, cloudColor, cloud * 0.9);

    // Spre orizont cerul se amesteca cu ceata, ca terenul indepartat sa nu aiba o margine dura.
    float fog = clamp(uFogColor.w * 400.0, 0.0, 1.0);
    color = mix(color, uFogColor.rgb, fog * (1.0 - smoothstep(0.0, 0.25, abs(dir.y))));
    fragColor = vec4(color, 1.0);
}
