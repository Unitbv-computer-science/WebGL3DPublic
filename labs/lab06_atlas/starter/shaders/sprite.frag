#version 300 es
precision mediump float;

in vec2 vTexCoord;

uniform sampler2D uAtlas;

out vec4 fragColor;

void main()
{
    vec4 color = texture(uAtlas, vTexCoord);
    if (color.a < 0.5) {
        discard; // fundalul transparent al monedei (blending-ul vine in Lab 8)
    }
    fragColor = color;
}
