// Post-procesarea: tone mapping (HDR -> ecran). Extindere: bloom (pixelii foarte luminosi, estompati).

struct Post {
    texel: vec2f,     // 1 / dimensiunea texturii citite
    threshold: f32,   // pragul de la care o zona "straluceste"
    strength: f32,    // taria bloom-ului
    exposure: f32,
    horizontal: f32,  // directia blur-ului (1 orizontal, 0 vertical)
    pad0: f32,
    pad1: f32,
}

@group(0) @binding(0) var<uniform> post: Post;
@group(0) @binding(1) var source: texture_2d<f32>;
@group(0) @binding(2) var bloom: texture_2d<f32>;
@group(0) @binding(3) var linearSampler: sampler;

struct FullOut {
    @builtin(position) position: vec4f,
    @location(0) uv: vec2f,
}

@vertex
fn vs_full(@builtin(vertex_index) vi: u32) -> FullOut {
    let p = vec2f(f32((vi << 1u) & 2u), f32(vi & 2u));
    var out: FullOut;
    out.position = vec4f(p * 2.0 - 1.0, 0.0, 1.0);
    out.uv = vec2f(p.x, 1.0 - p.y);
    return out;
}

// ACES (aproximarea lui Narkowicz): comprima luminile foarte puternice fara sa le "arda" in alb plat.
fn aces(x: vec3f) -> vec3f {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), vec3f(0.0), vec3f(1.0));
}

@fragment
fn fs_compose(in: FullOut) -> @location(0) vec4f {
    let hdr = textureSample(source, linearSampler, in.uv).rgb + textureSample(bloom, linearSampler, in.uv).rgb * post.strength;
    let mapped = aces(hdr * post.exposure);
    return vec4f(pow(mapped, vec3f(1.0 / 2.2)), 1.0); // canvas-ul e BGRA8Unorm (fara sRGB): gamma manual
}
