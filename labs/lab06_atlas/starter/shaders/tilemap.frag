#version 300 es
precision mediump float;

in vec2 vTexCoord;
flat in float vLayer;

uniform sampler2D uAtlas;

// TODO (cerinta 3): uniform float uInset (marginea, in texeli).
// TODO (cerinta 4): uniform mediump sampler2DArray uTiles; uniform bool uUseArray;
// TODO (cerinta 5): uniform float uTiling.

out vec4 fragColor;

const float kGrid = 4.0; // atlasul are 4x4 celule

void main()
{
    // Celula 'vLayer' din atlas: coloana = vLayer % 4, randul numarat de sus in jos = vLayer / 4.
    // In coordonatele de textura (v = 0 jos), randul de sus are v intre 0.75 si 1.
    vec2 cell = vec2(mod(vLayer, kGrid), kGrid - 1.0 - floor(vLayer / kGrid));
    vec2 uv = (cell + vTexCoord) / kGrid;
    fragColor = texture(uAtlas, uv);
}
