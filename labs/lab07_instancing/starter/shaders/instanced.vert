#version 300 es

// Toate obiectele intr-un singur draw call: datele fiecarei instante vin din atribute
// cu glVertexAttribDivisor(location, 1).
layout(location = 0) in vec2 aPosition;   // varful formei (acelasi pentru toate instantele)
// TODO (cerinta 1): layout(location = 1) in vec2 aOffset;
// TODO (cerinta 2): layout(location = 2) in vec4 aColor;
// TODO (cerinta 3): layout(location = 3) in mat4 aModel;  (ocupa locatiile 3, 4, 5 si 6)

uniform mat4 uProjection;
// TODO (cerinta 5): uniform bool uColorById; uniform float uInstanceCount;

out vec4 vColor;

void main()
{
    vColor = vec4(1.0);
    gl_Position = uProjection * vec4(aPosition * 0.02, 0.0, 1.0);
}
