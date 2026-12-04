#version 300 es

// Actualizarea unei particule pe GPU. Rezultatul nu se deseneaza: iesirile (out) sunt scrise
// de transform feedback intr-un buffer, in ordinea data la glTransformFeedbackVaryings.
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aVelocity;
layout(location = 2) in float aAge;
layout(location = 3) in float aLife;

uniform float uDeltaTime;
// TODO (cerinta 3): uTime, uEmitter.  TODO (cerinta 5): uGravity, uWind.

out vec3 vPosition;
out vec3 vVelocity;
out float vAge;
out float vLife;

void main()
{
    // TODO (cerinta 1): integrare Euler (viteza += acceleratie * dt; pozitia += viteza * dt; varsta += dt).
    // TODO (cerinta 3): cand varsta >= viata, particula renaste in emitter, cu viteza aleatoare.
    vPosition = aPosition;
    vVelocity = aVelocity;
    vAge = aAge + uDeltaTime;
    vLife = aLife;
}
