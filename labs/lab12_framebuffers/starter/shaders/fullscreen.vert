#version 300 es

// Patratul geometry::Quad() acopera tot ecranul: pozitiile sunt deja in [-1, 1].
layout(location = 0) in vec3 aPosition;
layout(location = 2) in vec2 aTexCoords;

out vec2 vTexCoord;

void main()
{
    vTexCoord = aTexCoords;
    gl_Position = vec4(aPosition.xy, 0.0, 1.0);
}
