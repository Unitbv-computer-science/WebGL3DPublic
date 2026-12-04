// Primul triunghi: pozitiile si culorile sunt chiar in shader, alese dupa indexul varfului.
// Nu este nevoie de niciun buffer: pass.Draw(3) ruleaza vertex shader-ul de 3 ori.

struct VertexOutput {
    @builtin(position) position: vec4f,
    @location(0) color: vec3f,
};

@vertex
fn vs_main(@builtin(vertex_index) index: u32) -> VertexOutput {
    var positions = array<vec2f, 3>(
        vec2f( 0.0,  0.5),
        vec2f(-0.5, -0.5),
        vec2f( 0.5, -0.5),
    );
    var colors = array<vec3f, 3>(
        vec3f(1.0, 0.3, 0.2),
        vec3f(0.2, 0.9, 0.3),
        vec3f(0.2, 0.4, 1.0),
    );
    var out: VertexOutput;
    out.position = vec4f(positions[index], 0.0, 1.0);
    out.color = colors[index];
    return out;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    return vec4f(in.color, 1.0);
}
