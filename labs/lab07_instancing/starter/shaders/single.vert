#version 300 es

// Un obiect pe draw call: matricea si culoarea vin din uniforme.
layout(location = 0) in vec2 aPosition;

uniform mat4 uProjection;
uniform mat4 uModel;
uniform vec4 uColor;

out vec4 vColor;

void main()
{
    vColor = uColor;
    gl_Position = uProjection * uModel * vec4(aPosition, 0.0, 1.0);
}
