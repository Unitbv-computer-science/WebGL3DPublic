// Obiecte 2D cu varfuri din vertex buffer si transformare din uniform buffer.

// TODO (cerinta 4): structura ObjectUniforms (transform: mat4x4f, tint: vec4f) si variabila
//   @group(0) @binding(0) var<uniform> object: ObjectUniforms;

// TODO (cerinta 2): atributele din vertex buffer; @location(n) = shaderLocation din C++.
struct VertexInput {
    @location(0) position: vec2f,
    @location(1) color: vec3f,
};

struct VertexOutput {
    @builtin(position) position: vec4f,
    @location(0) color: vec3f,
};

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    // TODO (cerinta 4): object.transform * ...
    out.position = vec4f(in.position, 0.0, 1.0);
    out.color = in.color;
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    // TODO (cerinta 4): inmultiti culoarea cu object.tint.rgb
    return vec4f(in.color, 1.0);
}
