#version 300 es
precision mediump float;

// TODO (cerinta 3): un tablou de culori si indicele culorii curente:
//   uniform vec4 uColors[3];
//   uniform int uIndex;

out vec4 fragColor;

void main()
{
    fragColor = vec4(0.0, 0.0, 1.0, 1.0);
}
