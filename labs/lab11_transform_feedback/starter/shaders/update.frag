#version 300 es
precision mediump float;

// Un program WebGL are nevoie si de fragment shader, chiar daca nu se deseneaza nimic
// (glEnable(GL_RASTERIZER_DISCARD) opreste rasterizarea).
out vec4 fragColor;

void main()
{
    fragColor = vec4(0.0);
}
