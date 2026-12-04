#version 300 es

// Atributele varfului. Locatiile trebuie sa corespunda cu glVertexAttribPointer din C++.
layout(location = 0) in vec2 aPosition;
// TODO (cerinta 1): adaugati atributele
//   layout(location = 1) in float aPointSize;
//   layout(location = 2) in vec4 aColor;
// si o iesire 'out vec4 vColor' catre fragment shader.

void main()
{
    gl_PointSize = 20.0;
    gl_Position = vec4(aPosition, 0.0, 1.0);
}
