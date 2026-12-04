#version 300 es
// In fragment shader precizia float nu are valoare implicita in GLSL ES: trebuie declarata.
precision mediump float;

// TODO (cerinta 3): adaugati 'uniform vec3 uColor;' si folositi-o in locul culorii rosii.

out vec4 fragColor;

void main()
{
    fragColor = vec4(1.0, 0.0, 0.0, 1.0);
}
