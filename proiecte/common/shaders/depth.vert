#version 300 es
precision highp float;

// Pasul de adancime pentru umbre: doar pozitia, in spatiul luminii.
layout(location = 0) in vec3 aPosition;
layout(location = 5) in mat4 aInstanceModel;

uniform mat4 uLightViewProjection;
uniform mat4 uModel;
uniform bool uInstanced;

void main()
{
    mat4 model = uInstanced ? aInstanceModel * uModel : uModel;
    gl_Position = uLightViewProjection * model * vec4(aPosition, 1.0);
}
