// Relieful procedural, comun pentru terrain.vert si terrain.frag. Aceleasi functii sunt scrise si in
// C++ (main.cpp), ca personajul, copacii si casele sa stea pe teren: zgomotul foloseste doar operatii
// pe intregi fara semn si float-uri obisnuite, ca rezultatul sa fie (aproape) identic pe CPU si pe GPU.

uint HashU(uint x)
{
    x ^= x >> 16u;
    x *= 0x7feb352du;
    x ^= x >> 15u;
    x *= 0x846ca68bu;
    x ^= x >> 16u;
    return x;
}

// Valoarea aleatoare (in [0, 1]) din coltul de grila c.
float Lattice(ivec2 c)
{
    uvec2 u = uvec2(c + ivec2(4096));
    return float(HashU(u.x * 1597334677u ^ HashU(u.y + 0x9e3779b9u)) & 0xffffffu) / 16777215.0;
}

// Zgomot "value noise": interpolare neteda intre valorile aleatoare din colturi.
float Noise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = p - i;
    vec2 w = f * f * (3.0 - 2.0 * f);
    ivec2 c = ivec2(i);
    float a = Lattice(c);
    float b = Lattice(c + ivec2(1, 0));
    float d = Lattice(c + ivec2(0, 1));
    float e = Lattice(c + ivec2(1, 1));
    return mix(mix(a, b, w.x), mix(d, e, w.x), w.y);
}

// Fractal Brownian motion: suma de octave (frecventa x2, amplitudine /2), normalizata la [0, 1].
float Fbm(vec2 p, int octaves)
{
    float sum = 0.0, amplitude = 0.5, norm = 0.0;
    for (int i = 0; i < 8; ++i) {
        if (i >= octaves) break;
        sum += amplitude * Noise(p);
        norm += amplitude;
        amplitude *= 0.5;
        p = p * 2.03 + vec2(17.1, 9.3);
    }
    return sum / norm;
}

// Harta lumii (metri): Comitatul la vest (x < -500), Mordorul la est, inconjurat de munti
// (centrul kMordor, raza kMordorRadius) cu o trecatoare spre vest; vulcanul in interior.
const vec2 kMordor = vec2(850.0, 0.0);
const float kMordorRadius = 480.0;
const vec2 kVolcano = vec2(1000.0, -180.0);

// 1 in interiorul Mordorului, 0 in afara (tranzitie pe ~80 m).
float MordorFactor(vec2 p)
{
    return 1.0 - smoothstep(kMordorRadius - 60.0, kMordorRadius + 20.0, length(p - kMordor));
}

float Height(vec2 p)
{
    // TODO (cerinta 1): relieful din zgomot: dealuri (Fbm cu frecventa mica) mai blande in Comitat,
    // campia joasa a Mordorului, muntii din jurul lui (o creasta in jurul cercului, cu o trecatoare
    // spre vest, pe unde intra drumul) si vulcanul (un con cu crater). Aceeasi functie in main.cpp!
    return 0.0;
}

// Normala din diferente finite inainte (doua evaluari in plus fata de inaltimea h din p).
vec3 HeightNormal(vec2 p, float h)
{
    const float e = 3.0;
    float hx = Height(p + vec2(e, 0.0)) - h;
    float hz = Height(p + vec2(0.0, e)) - h;
    return normalize(vec3(-hx, e, -hz));
}
