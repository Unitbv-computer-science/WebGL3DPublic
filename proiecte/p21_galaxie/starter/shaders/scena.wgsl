// Fundalul (cerul instelat, textura echirectangulara), planeta cu inele din prim-plan, umbrele ei.

struct Frame {
    view: mat4x4f,
    proj: mat4x4f,
    viewProj: mat4x4f,
    invViewProj: mat4x4f,
    lightViewProj: mat4x4f,
    camPos: vec4f,
    lightDir: vec4f,
    lightColor: vec4f,
    screen: vec4f,
    kindSize: vec4f,
    kindLight: vec4f,
    starParams: vec4f,
}

struct Object {
    model: mat4x4f,
    params: vec4f, // tipul (0 planeta, 1 inel), 0, 0, 0
}

@group(0) @binding(0) var<uniform> frame: Frame;
@group(0) @binding(1) var skyTexture: texture_2d<f32>;
@group(0) @binding(2) var shadowMap: texture_depth_2d;
@group(0) @binding(3) var shadowSampler: sampler_comparison;
@group(0) @binding(4) var linearSampler: sampler;

@group(1) @binding(0) var<uniform> object: Object;
@group(1) @binding(1) var objectTexture: texture_2d<f32>;
@group(1) @binding(2) var objectSampler: sampler;

const PI = 3.14159265;

// ---------------------------------------------------------------------------------------------
// Cerul: un triunghi care acopera ecranul; directia fiecarui pixel din inversa matricei view-projection.

struct SkyOut {
    @builtin(position) position: vec4f,
    @location(0) ndc: vec2f,
}

@vertex
fn vs_sky(@builtin(vertex_index) vi: u32) -> SkyOut {
    let p = vec2f(f32((vi << 1u) & 2u), f32(vi & 2u)) * 2.0 - 1.0;
    var out: SkyOut;
    out.position = vec4f(p, 0.0, 1.0);
    out.ndc = p;
    return out;
}

@fragment
fn fs_sky(in: SkyOut) -> @location(0) vec4f {
    let far = frame.invViewProj * vec4f(in.ndc, 1.0, 1.0);
    let dir = normalize(far.xyz / far.w - frame.camPos.xyz);
    let uv = vec2f(atan2(dir.z, dir.x) / (2.0 * PI) + 0.5, acos(clamp(dir.y, -1.0, 1.0)) / PI);
    return vec4f(textureSampleLevel(skyTexture, linearSampler, uv, 0.0).rgb * frame.screen.w, 1.0);
}

// ---------------------------------------------------------------------------------------------
// Planeta si inelele

struct ObjectOut {
    @builtin(position) position: vec4f,
    @location(0) world: vec3f,
    @location(1) normal: vec3f,
    @location(2) uv: vec2f,
}

@vertex
fn vs_object(@location(0) position: vec3f, @location(1) normal: vec3f, @location(2) uv: vec2f) -> ObjectOut {
    let world = object.model * vec4f(position, 1.0);
    var out: ObjectOut;
    out.position = frame.viewProj * world;
    out.world = world.xyz;
    out.normal = (object.model * vec4f(normal, 0.0)).xyz;
    out.uv = uv;
    return out;
}

// Umbra: 1 = luminat, 0 = in umbra.
fn shadow(world: vec3f) -> f32 {
    // TODO (cerintele comune): punctul adus in spatiul luminii (frame.lightViewProj), adancimea lui comparata cu
    // harta de umbre (textureSampleCompareLevel, cu o mica toleranta), eventual media mai multor esantioane (PCF).
    return 1.0;
}

@fragment
fn fs_planet(in: ObjectOut) -> @location(0) vec4f {
    let albedo = textureSample(objectTexture, objectSampler, in.uv).rgb;
    let n = normalize(in.normal);
    let l = frame.lightDir.xyz;
    let v = normalize(frame.camPos.xyz - in.world);
    let ndl = dot(n, l);
    let sh = shadow(in.world);
    let direct = frame.lightColor.rgb * frame.lightDir.w * max(ndl, 0.0) * sh;
    // atmosfera: o margine luminata, doar pe partea spre lumina
    let rim = pow(1.0 - max(dot(n, v), 0.0), 3.0) * smoothstep(-0.2, 0.4, ndl) * sh;
    let color = albedo * (direct + frame.lightColor.w) + vec3f(0.9, 0.7, 0.5) * rim * 0.35 * frame.lightDir.w;
    return vec4f(color, 1.0);
}

@fragment
fn fs_ring(in: ObjectOut) -> @location(0) vec4f {
    let t = textureSample(objectTexture, objectSampler, vec2f(in.uv.x, 0.5));
    let n = normalize(in.normal);
    let l = frame.lightDir.xyz;
    // inelele sunt subtiri: lumina trece si prin ele (fata din spate e luminata si ea, putin mai slab)
    let lit = 0.25 + 0.75 * abs(dot(n, l));
    let color = t.rgb * (frame.lightColor.rgb * frame.lightDir.w * lit * shadow(in.world) + frame.lightColor.w);
    return vec4f(color, t.a);
}

// ---------------------------------------------------------------------------------------------
// TODO (cerintele comune): harta de umbre: vs_shadow (pozitia = frame.lightViewProj * object.model * pozitia) si
// fs_shadow (fara culoare; la inele, discard unde textura e aproape transparenta, ca lumina sa treaca prin goluri).
