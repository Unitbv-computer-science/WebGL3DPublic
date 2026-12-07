// Simularea stelelor (compute shader): un fir de executie pentru fiecare stea, grupuri de 256.
// Fiecare stea se misca in campul nucleelor (bulb Plummer + halo logaritmic; extindere: spirala care se roteste).
// Pasul citeste stelele din src si le scrie in dst; aplicatia alterneaza cele doua buffere ("ping-pong").

struct Core {
    pos: vec4f,    // xyz, masa bulbului
    halo: vec4f,   // raza bulbului^2, viteza haloului^2, raza nucleului haloului^2, amplitudinea spiralei
    basisX: vec4f, // axele discului (Y = normala)
    basisY: vec4f,
    basisZ: vec4f,
    spiral: vec4f, // brate m, m / tan(unghi), viteza modelului, raza de scadere
}

struct Sim {
    cores: array<Core, 2>,
    params: vec4f, // dt, timpul, numarul de nuclee, numarul de stele
    extra: vec4f,  // G * masa unei stele, softening^2, stele cu gravitatie proprie, 0
}

struct Star {
    pos: vec4f, // xyz, temperatura
    vel: vec4f, // xyz, tipul + 4 * galaxia
}

@group(0) @binding(0) var<uniform> sim: Sim;
@group(0) @binding(1) var<storage, read> src: array<Star>;
@group(0) @binding(2) var<storage, read_write> dst: array<Star>;

fn coreAccel(c: Core, p: vec3f, t: f32) -> vec3f {
    // TODO (cerinta 2): aceeasi formula ca CoreAccel din Galaxy.cpp (cerinta 1): bulbul Plummer
    // (masa c.pos.w, raza^2 c.halo.x) si haloul logaritmic (v0^2 = c.halo.y, rc^2 = c.halo.z).
    // Extindere: spirala (amplitudinea c.halo.w, parametrii in c.spiral, axele discului c.basisX / c.basisZ).
    return vec3f(0.0);
}

fn accel(p: vec3f) -> vec3f {
    var a = vec3f(0.0);
    let n = u32(sim.params.z);
    for (var k = 0u; k < n; k++) {
        a += coreAccel(sim.cores[k], p, sim.params.y);
    }
    return a;
}

@compute @workgroup_size(256)
fn cs_main(@builtin(global_invocation_id) id: vec3u) {
    let i = id.x;
    if (i >= u32(sim.params.w)) {
        return;
    }
    // TODO (cerinta 2): pasul de integrare (Euler semi-implicit, simplectic: energia nu "fuge" in timp):
    //   v = v + accel(p) * dt;   p = p + v * dt   (dt = sim.params.x)
    // Pastrati componentele w (temperatura, tipul stelei).
    dst[i] = src[i];
}

