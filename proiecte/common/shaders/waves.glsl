// Valuri Gerstner (GPU Gems 1, cap. 1): fiecare val deplaseaza punctul si pe orizontala,
// spre creasta, de aceea crestele sunt ascutite si vaile late.
// Aceeasi formula exista in C++ (proiect::GerstnerHeight), ca obiectele sa pluteasca pe valuri.

struct Wave {
    vec2 direction;
    float amplitude;
    float wavelength;
    float steepness;
    float speed;
};

const int kWaveCount = 4;

uniform vec4 uWaveA[kWaveCount]; // xy directia, z amplitudinea, w lungimea de unda
uniform vec2 uWaveB[kWaveCount]; // x abruptul (0..1), y viteza
uniform float uWaveTime;

vec3 GerstnerOffset(vec2 xz, out vec3 normal)
{
    vec3 offset = vec3(0.0);
    vec3 tx = vec3(1.0, 0.0, 0.0);
    vec3 tz = vec3(0.0, 0.0, 1.0);
    for (int i = 0; i < kWaveCount; ++i) {
        vec2 d = normalize(uWaveA[i].xy);
        float a = uWaveA[i].z;
        float k = 6.2831853 / uWaveA[i].w;
        float q = uWaveB[i].x / (k * a * float(kWaveCount) + 1e-4);
        float f = k * dot(d, xz) - uWaveB[i].y * k * uWaveTime;
        float c = cos(f), s = sin(f);
        offset += vec3(q * a * d.x * c, a * s, q * a * d.y * c);
        tx += vec3(-q * d.x * d.x * k * a * s, d.x * k * a * c, -q * d.x * d.y * k * a * s);
        tz += vec3(-q * d.x * d.y * k * a * s, d.y * k * a * c, -q * d.y * d.y * k * a * s);
    }
    normal = normalize(cross(tz, tx));
    return offset;
}
