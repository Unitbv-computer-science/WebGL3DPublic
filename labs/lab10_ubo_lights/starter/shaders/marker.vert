#version 300 es

// Sferele mici care arata pozitia luminilor.
layout(location = 0) in vec3 aPosition;

// TODO (cerinta 1): acelasi uniform block Camera ca in scene.vert.
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat4 uModel;

void main()
{
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}
