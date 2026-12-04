// Scena 3D: cuburi texturate si o podea, cu lumina directionala.
//
// Codul de baza afiseaza cubul fara transformari (se vede doar fata din fata, ca un patrat),
// colorat cu normala. Completati shader-ul pe masura ce rezolvati cerintele.

// TODO (cerinta 1): struct FrameUniforms { viewProjection: mat4x4f, ... } la @group(0) @binding(0)
// TODO (cerinta 1): struct ObjectUniforms { model: mat4x4f, ... } la @group(1) @binding(0)
// TODO (cerinta 3): var textureSampler: sampler si var diffuseTexture: texture_2d<f32> in grupul 0

struct VertexInput {
    @location(0) position: vec3f,
    @location(1) normal: vec3f,
    @location(2) texCoords: vec2f,
};

struct VertexOutput {
    @builtin(position) position: vec4f,
    @location(0) normal: vec3f,
    @location(1) texCoords: vec2f,
};

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    // TODO (cerinta 1): frame.viewProjection * object.model * vec4f(in.position, 1.0)
    out.position = vec4f(in.position.xy, 0.5, 1.0);
    // TODO (cerinta 5): normala transformata cu object.normalMatrix
    out.normal = in.normal;
    out.texCoords = in.texCoords;
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    // TODO (cerinta 3): culoarea din textura, textureSample(diffuseTexture, textureSampler, in.texCoords)
    // TODO (cerinta 5): lumina ambientala + difuza (Lambert)
    return vec4f(normalize(in.normal) * 0.5 + 0.5, 1.0);
}
