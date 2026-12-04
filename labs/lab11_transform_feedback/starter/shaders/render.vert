#version 300 es

layout(location = 0) in vec3 aPosition;
layout(location = 2) in float aAge;  // secunde de la nastere (negativ: inca asteapta sa apara)
layout(location = 3) in float aLife; // durata de viata

uniform mat4 uView;
uniform mat4 uProjection;
uniform float uPointSize;     // marimea la 1 unitate de camera, in pixeli

out float vT; // 0 la nastere, 1 la moarte

void main()
{
    vT = clamp(aAge / aLife, 0.0, 1.0);
    vec4 viewPosition = uView * vec4(aPosition, 1.0);
    gl_Position = uProjection * viewPosition;
    // Particulele moarte sau care inca asteapta au marimea 0 (nu se deseneaza).
    bool alive = aAge >= 0.0 && aAge < aLife;
    gl_PointSize = alive ? uPointSize * (1.0 - 0.7 * vT) / max(-viewPosition.z, 0.1) : 0.0;
}
