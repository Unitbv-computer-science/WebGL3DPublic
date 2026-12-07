#pragma once

// Modelul galaxiilor (comun pentru varianta WebGPU si pentru cea WebGL2): conditiile initiale ale stelelor,
// miscarea nucleelor si parametrii trimisi la GPU.
//
// Stelele nu se atrag intre ele (ar fi N^2 = 10^12 interactiuni pe pas pentru 1 milion de stele): fiecare stea
// se misca in campul gravitational al nucleelor (metoda lui Toomre & Toomre, 1972, pentru galaxiile care se
// ciocnesc). Campul unei galaxii = bulbul (potential Plummer) + haloul de materie intunecata (potential
// logaritmic, care da curba de rotatie plata) + o perturbatie spirala care se roteste (unda de densitate), in
// care stelele formeaza bratele (extindere). Ciocnirea a doua galaxii si modul "N-body direct" (stelele se atrag
// si intre ele) sunt tot extinderi: structurile de mai jos au deja campurile pentru ele.

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace galaxie {

// O stea pe GPU (32 de octeti): pos.w = temperatura (0..1, coordonata u in stele.png), vel.w = tipul + 4 * galaxia.
struct Star {
    glm::vec4 pos;
    glm::vec4 vel;
};

enum Kind { kBulge = 0, kDisk = 1, kYoung = 2, kNebula = 3 };

struct GalaxyParams {
    float bulgeMass = 20.0f;   // masa bulbului (unitati cu G = 1)
    float bulgeRadius = 1.0f;  // raza Plummer
    float haloSpeed = 1.6f;    // viteza de rotatie asimptotica a haloului
    float haloCore = 2.5f;     // raza nucleului haloului
    float diskScale = 3.5f;    // lungimea de scala a discului exponential
    float diskRadius = 15.0f;  // raza maxima
    float thickness = 0.22f;   // grosimea discului
    float dispersion = 0.08f;  // dispersia vitezelor (fata de viteza circulara)
    int arms = 2;
    float pitchDegrees = 18.0f;   // unghiul de deschidere al bratelor
    float spiralAmplitude = 0.06f; // amplitudinea perturbatiei spirale
    float patternSpeed = 0.12f;   // viteza unghiulara a modelului spiral
    float spiralScale = 5.0f;     // raza de scadere a perturbatiei
    float armContrast = 0.6f;     // cat de concentrate sunt stelele in brate la inceput
};

struct Scenario {
    int galaxies = 1;          // 1 sau 2 (ciocnirea)
    float massRatio = 0.5f;    // masa galaxiei a doua / prima
    float distance = 42.0f;    // distanta initiala
    float impact = 9.0f;       // parametrul de impact
    float speed = 1.0f;        // viteza de apropiere
    float tiltDegrees = 50.0f; // inclinarea discului al doilea
    bool retrograde = false;   // galaxia a doua se roteste invers
    bool nbody = false;        // gravitatia stelelor intre ele (N-body direct)
    float diskMass = 25.0f;    // masa discului (doar N-body direct)
};

// Nucleul unei galaxii pe GPU: 6 x vec4 (96 de octeti).
struct GpuCore {
    glm::vec4 pos;    // xyz, masa bulbului
    glm::vec4 halo;   // raza bulbului^2, viteza haloului^2, raza nucleului haloului^2, amplitudinea spiralei
    glm::vec4 basisX; // axele discului (Y = normala)
    glm::vec4 basisY;
    glm::vec4 basisZ;
    glm::vec4 spiral; // numarul de brate m, m / tan(unghi), viteza modelului, raza de scadere
};

// Uniformele unui pas de simulare (224 de octeti; in buffer, la offset-uri de 256).
struct GpuSim {
    GpuCore cores[2];
    glm::vec4 params; // pasul dt, timpul, numarul de nuclee, numarul de stele
    glm::vec4 extra;  // G * masa unei stele, softening^2, numarul de stele cu gravitatie proprie, 0
};

struct Core {
    glm::vec3 pos{0.0f}, vel{0.0f};
    glm::mat3 basis{1.0f};
    GalaxyParams p;
    float weight = 1.0f; // pentru centrul de masa
};

class Model {
public:
    std::vector<Core> cores;
    double time = 0.0;
    float friction = 0.6f; // frecarea dinamica intre nuclee (ca sa fuzioneze)
    float gm = 0.0f, softening = 0.3f;
    int nbodyCount = 0;

    // Construieste galaxiile si stelele (count stele in total).
    std::vector<Star> Build(const Scenario& scenario, const GalaxyParams& params, int count, std::uint32_t seed);
    // Un pas pentru nuclee (CPU); stelele fac acelasi pas pe GPU.
    void Step(float dt);
    GpuSim Gpu(float dt, int starCount) const;
    // Acceleratia data de nuclee (aceeasi formula ca in shader); skip = nucleul ignorat (-1: niciunul).
    glm::vec3 Accel(const glm::vec3& p, int skip = -1, bool spiral = true) const;
    glm::vec3 Center() const;

private:
    void AddGalaxy(std::vector<Star>& stars, int index, int count, std::uint32_t seed, const Scenario& s);
};

} // namespace galaxie
