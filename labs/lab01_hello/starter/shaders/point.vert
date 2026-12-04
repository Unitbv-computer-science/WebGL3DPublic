#version 300 es
// GLSL ES 3.00 (WebGL2). Prima linie trebuie sa fie exact "#version 300 es".

// TODO (cerinta 3): adaugati 'uniform float uPointSize;' si folositi-o in locul lui 150.0.
// TODO (cerinta 4): pozitiile celor 5 puncte ale X-ului intr-un tablou constant
//                   (const vec2 positions[5] = vec2[5](...)), alese dupa gl_VertexID.
// TODO (cerinta 5): adaugati 'uniform float uTime;' si miscati punctul pe un cerc.

void main()
{
    // In OpenGL ES, gl_PointSize trebuie scris mereu cand desenam GL_POINTS
    // (nu exista glEnable(GL_PROGRAM_POINT_SIZE) ca in OpenGL 4.6).
    gl_PointSize = 150.0;
    gl_Position = vec4(0.0, 0.0, 0.0, 1.0);
}
