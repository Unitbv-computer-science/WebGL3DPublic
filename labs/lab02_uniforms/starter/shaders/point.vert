#version 300 es

// TODO (cerinta 2): inlocuiti valorile fixe cu doua variabile uniforme:
//   uniform vec2 uPosition;    // pozitia punctului in NDC
//   uniform float uPointSize;  // dimensiunea in pixeli

void main()
{
    gl_PointSize = 100.0;
    gl_Position = vec4(0.0, -0.2, 0.0, 1.0);
}
