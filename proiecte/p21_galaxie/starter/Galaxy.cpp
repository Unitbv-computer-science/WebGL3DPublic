#include "Galaxy.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <random>

namespace galaxie {

namespace {

// Campul unui singur nucleu (acceleratia unei stele aflate in p). Aceeasi formula trebuie scrisa si in
// galaxie.wgsl (coreAccel), pentru GPU.
glm::vec3 CoreAccel(const Core& c, const glm::vec3& p, double time, bool spiral)
{
    (void)c;
    (void)p;
    (void)time;
    (void)spiral;
    // TODO (cerinta 1): d = p - c.pos, r2 = |d|^2.
    //  - bulbul, potential Plummer: a = -M d / (r2 + b^2)^(3/2), cu M = c.p.bulgeMass, b = c.p.bulgeRadius;
    //  - haloul, potential logaritmic: a = -v0^2 d / (r2 + rc^2), cu v0 = c.p.haloSpeed, rc = c.p.haloCore
    //    (departe de centru viteza de rotatie tinde spre v0: curba de rotatie plata a galaxiilor reale).
    //  Extindere: perturbatia spirala (spiral = true), in planul discului (axele c.basis[0] si c.basis[2]).
    return glm::vec3(0.0f);
}

} // namespace

glm::vec3 Model::Accel(const glm::vec3& p, int skip, bool spiral) const
{
    glm::vec3 a(0.0f);
    for (std::size_t i = 0; i < cores.size(); ++i)
        if (static_cast<int>(i) != skip) a += CoreAccel(cores[i], p, time, spiral);
    return a;
}

glm::vec3 Model::Center() const
{
    glm::vec3 c(0.0f);
    float w = 0.0f;
    for (const Core& k : cores) {
        c += k.pos * k.weight;
        w += k.weight;
    }
    return w > 0.0f ? c / w : c;
}

std::vector<Star> Model::Build(const Scenario& s, const GalaxyParams& params, int count, std::uint32_t seed)
{
    cores.clear();
    time = 0.0;
    nbodyCount = s.nbody ? count : 0;
    gm = s.nbody ? s.diskMass / static_cast<float>(std::max(count, 1)) : 0.0f;
    std::vector<Star> stars;
    stars.reserve(static_cast<std::size_t>(count));

    Core a;
    a.p = params;
    // Extindere: a doua galaxie (ciocnirea), cu pozitia si viteza fata de centrul de masa, inclinata.
    cores.push_back(a);
    AddGalaxy(stars, 0, count, seed, s);
    return stars;
}

void Model::AddGalaxy(std::vector<Star>& stars, int index, int count, std::uint32_t seed, const Scenario& s)
{
    const Core& c = cores[static_cast<std::size_t>(index)];
    const GalaxyParams& p = c.p;
    std::mt19937 rng(seed * 7919u + 13u);
    std::uniform_real_distribution<float> U(0.0f, 1.0f);
    std::normal_distribution<float> N(0.0f, 1.0f);
    const float m = static_cast<float>(p.arms);
    const float k = m / std::tan(glm::radians(p.pitchDegrees));
    (void)s;

    for (int i = 0; i < count; ++i) {
        const float pick = U(rng);
        const Kind kind = pick < 0.14f ? kBulge : pick < 0.82f ? kDisk : pick < 0.985f ? kYoung : kNebula;
        glm::vec3 pos, vel;
        float temp;
        if (kind == kBulge) {
            // distributia Plummer: masa din interiorul razei r este u -> r = b / sqrt(u^(-2/3) - 1)
            const float u = 0.01f + 0.9f * U(rng);
            const float r = std::min(p.bulgeRadius / std::sqrt(std::pow(u, -2.0f / 3.0f) - 1.0f), 6.0f * p.bulgeRadius);
            const float z = 2.0f * U(rng) - 1.0f, ph = glm::two_pi<float>() * U(rng);
            const float q = std::sqrt(1.0f - z * z);
            pos = r * glm::vec3(q * std::cos(ph), z * 0.7f, q * std::sin(ph));
            // TODO (cerinta 1): bulbul e "fierbinte": viteze aproape aleatoare (dispersia ~ jumatate din viteza
            // circulara la raza r, pe fiecare axa) si o rotatie mica in jurul axei Y.
            vel = glm::vec3(0.0f);
            temp = 0.04f + 0.25f * U(rng);
        } else {
            // discul exponential: densitatea pe raza ~ R e^(-R/Rd) (distributia gamma cu k = 2)
            float R = 0.0f, th = 0.0f;
            for (int tries = 0; tries < 64; ++tries) {
                R = -p.diskScale * std::log(std::max(U(rng) * U(rng), 1e-9f));
                th = glm::two_pi<float>() * U(rng);
                if (R < 0.3f || R > p.diskRadius) continue;
                if (kind != kDisk && (R < 0.15f * p.diskRadius || R > 0.85f * p.diskRadius)) continue;
                // mai multe stele in brate (aceeasi spirala ca perturbatia, la t = 0)
                const float wave = 0.5f + 0.5f * std::cos(m * th + k * std::log(R));
                const float w = kind == kDisk ? (1.0f - p.armContrast) + p.armContrast * wave : std::pow(wave, 6.0f);
                if (U(rng) < w) break;
            }
            const float flat = kind == kDisk ? 1.0f : kind == kYoung ? 0.4f : 0.3f;
            pos = glm::vec3(R * std::cos(th), N(rng) * p.thickness * flat * (1.0f + R / p.diskRadius), R * std::sin(th));
            // TODO (cerinta 1): viteza circulara la raza R: v^2 / R = acceleratia spre centru, adica
            // v = sqrt(R * |CoreAccel(c, punctul de la raza R, 0, false)|), pe directia tangenta
            // (-sin th, 0, cos th); plus o dispersie mica (p.dispersion * v * flat, aleatoare, cu N(rng)).
            // Fara viteze, stelele cad spre centru; cu viteze prea mari, scapa din galaxie.
            vel = glm::vec3(0.0f);
            (void)flat;
            temp = kind == kDisk ? 0.2f + 0.4f * U(rng) : kind == kYoung ? 0.65f + 0.35f * U(rng) : 0.5f;
        }
        const glm::vec3 wp = c.pos + c.basis * pos, wv = c.vel + c.basis * vel;
        stars.push_back({glm::vec4(wp, temp), glm::vec4(wv, static_cast<float>(kind + 4 * index))});
    }
}

void Model::Step(float dt)
{
    // Extindere (ciocnirea): cu doua nuclee, fiecare simte campul celuilalt (CoreAccel), plus frecarea dinamica
    // la apropiere; viteza si pozitia nucleelor se actualizeaza aici, pe CPU, cu acelasi pas ca stelele.
    time += dt;
}

GpuSim Model::Gpu(float dt, int starCount) const
{
    GpuSim g{};
    for (std::size_t i = 0; i < cores.size() && i < 2; ++i) {
        const Core& c = cores[i];
        const float m = static_cast<float>(c.p.arms);
        g.cores[i].pos = glm::vec4(c.pos, c.p.bulgeMass);
        g.cores[i].halo = glm::vec4(c.p.bulgeRadius * c.p.bulgeRadius, c.p.haloSpeed * c.p.haloSpeed, c.p.haloCore * c.p.haloCore,
                                    c.p.spiralAmplitude);
        g.cores[i].basisX = glm::vec4(c.basis[0], 0.0f);
        g.cores[i].basisY = glm::vec4(c.basis[1], 0.0f);
        g.cores[i].basisZ = glm::vec4(c.basis[2], 0.0f);
        g.cores[i].spiral = glm::vec4(m, m / std::tan(glm::radians(c.p.pitchDegrees)), c.p.patternSpeed, c.p.spiralScale);
    }
    g.params = glm::vec4(dt, static_cast<float>(time), static_cast<float>(cores.size()), static_cast<float>(starCount));
    g.extra = glm::vec4(gm, softening * softening, static_cast<float>(nbodyCount), 0.0f);
    return g;
}

} // namespace galaxie
