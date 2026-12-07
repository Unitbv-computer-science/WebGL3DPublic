// Stelele: cate un patrat (2 triunghiuri, 6 varfuri) pentru fiecare stea, citita direct din storage buffer-ul
// simularii (instance_index = indicele stelei). Lumina se aduna (blending aditiv) intr-o textura HDR.

struct Frame {
    view: mat4x4f,
    proj: mat4x4f,
    viewProj: mat4x4f,
    invViewProj: mat4x4f,
    lightViewProj: mat4x4f,
    camPos: vec4f,     // xyz, timpul
    lightDir: vec4f,   // directia spre lumina, intensitatea
    lightColor: vec4f, // culoarea, lumina ambientala
    screen: vec4f,     // latime, inaltime, raza minima a unei stele (pixeli), luminozitatea cerului
    kindSize: vec4f,   // marimea dupa tip: bulb, disc, stele tinere, nebuloase
    kindLight: vec4f,  // intensitatea dupa tip
    starParams: vec4f, // marimea, intensitatea (scalata cu numarul de stele), culoarea dupa viteza, 0
}

struct Star {
    pos: vec4f,
    vel: vec4f,
}

@group(0) @binding(0) var<uniform> frame: Frame;
@group(0) @binding(1) var<storage, read> stars: array<Star>;
@group(0) @binding(2) var colors: texture_2d<f32>;
@group(0) @binding(3) var colorSampler: sampler;

struct VertexOut {
    @builtin(position) position: vec4f,
    @location(0) corner: vec2f,
    @location(1) color: vec3f,
}

const corners = array<vec2f, 6>(vec2f(-1.0, -1.0), vec2f(1.0, -1.0), vec2f(1.0, 1.0),
                                vec2f(-1.0, -1.0), vec2f(1.0, 1.0), vec2f(-1.0, 1.0));

@vertex
fn vs_main(@builtin(vertex_index) vi: u32, @builtin(instance_index) ii: u32) -> VertexOut {
    let s = stars[ii];
    let kind = u32(s.vel.w) % 4u;
    var size = frame.kindSize[kind] * frame.starParams.x;
    var light = frame.kindLight[kind] * frame.starParams.y;
    let clip = frame.viewProj * vec4f(s.pos.xyz, 1.0);
    // TODO (cerinta 3): o stea mai mica decat un pixel ar "clipi" (aliasing). Calculati raza ei pe ecran, in
    // pixeli (size * proj[1][1] / clip.w * inaltimea / 2); daca e sub frame.screen.z, mariti sprite-ul pana la
    // raza minima si scadeti intensitatea cu patratul factorului (aceeasi lumina in total).
    // Deocamdata toate stelele au raza minima, oricat de departe ar fi.
    size = frame.screen.z * clip.w * 2.0 / (frame.proj[1][1] * frame.screen.y);
    let c = corners[vi];
    var out: VertexOut;
    // offset-ul in spatiul camerei, adus direct in clip space (proiectia e liniara in x si y)
    out.position = clip + vec4f(c.x * size * frame.proj[0][0], c.y * size * frame.proj[1][1], 0.0, 0.0);
    if (clip.w <= 0.01) {
        out.position = vec4f(0.0, 0.0, -2.0, 1.0); // in spatele camerei: taiat
    }
    out.corner = c;
    // TODO (cerinta 3): culoarea dupa temperatura (s.pos.w = coordonata u in textura colors, stele.png, cu
    // textureSampleLevel: in vertex shader nu exista derivate); nebuloasele (kind == 3) roz (H-alfa).
    let color = vec3f(1.0);
    out.color = color * light;
    return out;
}

@fragment
fn fs_main(in: VertexOut) -> @location(0) vec4f {
    // TODO (cerinta 3): un punct luminos rotund, nu un patrat: intensitatea scade cu distanta fata de centru
    // (in.corner e (0, 0) in centru si +-1 pe margini), de exemplu o gaussiana exp(-4 d^2).
    return vec4f(in.color, 1.0);
}
