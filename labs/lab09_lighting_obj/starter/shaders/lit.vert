#version 300 es

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
// TODO (cerinta 2): uniform mat3 uNormalMatrix;

out vec3 vNormal; // normala in spatiul lumii

void main()
{
    // TODO (cerinta 2): cu scalare neuniforma, mat3(uModel) strica normalele; folositi uNormalMatrix.
    vNormal = mat3(uModel) * aNormal;
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}
