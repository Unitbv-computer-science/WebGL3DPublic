#version 300 es
precision mediump float;

in float vT;

out vec4 fragColor;

void main()
{
    // TODO (cerinta 4): particule rotunde si moi (gl_PointCoord), transparenta dupa varsta.
    vec3 color = mix(vec3(1.0, 0.9, 0.3), vec3(0.9, 0.2, 0.05), vT);
    fragColor = vec4(color, 1.0);
}
