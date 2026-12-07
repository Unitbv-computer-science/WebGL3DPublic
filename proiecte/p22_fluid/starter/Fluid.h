#pragma once

// Fluidul 2D de pe suprafata iazului: "stable fluids" (Jos Stam, 1999) pe texturi ping-pong.
//
// Toate campurile sunt texturi RGBA16F de N x N; un pas de simulare = o serie de treceri pe tot ecranul
// (un triunghi mare), fiecare citind din textura "read" si scriind in "write":
//   1. advectia vitezei (semi-Lagrange: de unde a venit fluidul care ajunge acum in celula?)
//   2. fortele: vopseaua si impulsurile date cu mouse-ul (splat-uri gaussiene), vantul, vorticitatea
//   3. proiectia: divergenta -> presiunea (Jacobi) -> se scade gradientul presiunii (viteza fara divergenta)
//   4. advectia vopselei cu viteza noua
// In plus, o grila de unde (ecuatia undelor) pentru valurelele de la picaturi si ploaie; obstacolele
// (malul, pietrele, pilonii podului) sunt o textura cu 1 = solid.

#include <proiect/Common.h>

#include <vector>

namespace pond {

using namespace webgl3d;

// O textura RGBA16F in care se poate randa.
class SimTarget {
public:
    SimTarget() = default;
    ~SimTarget();
    SimTarget(const SimTarget&) = delete;
    SimTarget& operator=(const SimTarget&) = delete;

    void Create(int width, int height);
    void Bind() const; // framebuffer-ul + viewport-ul
    unsigned int Texture() const { return texture; }
    int Width() const { return width; }
    int Height() const { return height; }

private:
    unsigned int fbo = 0, texture = 0;
    int width = 0, height = 0;
};

// Doua texturi: se citeste din una si se scrie in cealalta, apoi se schimba rolurile.
struct PingPong {
    SimTarget t[2];
    int current = 0;
    void Create(int w, int h) { t[0].Create(w, h); t[1].Create(w, h); }
    const SimTarget& Read() const { return t[current]; }
    const SimTarget& Write() const { return t[1 - current]; }
    void Swap() { current = 1 - current; }
};

// Triunghiul care acopera tot ecranul si programele trecerilor.
class Passes {
public:
    void Init();
    // Leaga tinta, programul si texturile (unitatile 0, 1, 2...) si deseneaza.
    void Run(const gl::Shader& shader, const SimTarget& target, std::initializer_list<unsigned int> textures) const;
    gl::Shader Load(const char* fragment) const;

private:
    unsigned int vao = 0;
};

struct FluidParams {
    float velocityDissipation = 0.25f; // cat de repede se opreste curgerea (1/s)
    float dyeDissipation = 0.015f;     // cat de repede se estompeaza cerneala (1/s)
    float vorticity = 18.0f;           // intarirea vartejurilor (vorticity confinement); 0 = dezactivata
    int pressureIterations = 30;
    float pressureDecay = 0.8f;        // presiunea de la pasul anterior (punct de plecare pentru Jacobi)
    float rippleDamping = 0.992f;      // amortizarea valurelelor la fiecare pas
    glm::vec2 wind{0.0f};              // acceleratia data de vant (m/s^2), pe toata suprafata
};

struct Splat {
    glm::vec2 uv;          // centrul, in [0,1]^2 (coordonatele texturii)
    glm::vec2 velocity;    // impulsul (m/s)
    glm::vec4 dye;         // rgb = culoarea * cantitatea, a = cantitatea
    float radius;          // in metri
    float source;          // extindere (picaturi care se intind in inele); nefolosit in schelet
    float ripple;          // adancimea valurelului (m)
    bool replace = false;  // extindere: cerneala inlocuieste ce era sub pata; nefolosit in schelet
};

class Fluid2D {
public:
    // size = grila vitezei; dyeSize = grila cernelii (mai fina: contururi mai clare)
    void Init(int size, int dyeSize, float domainMeters);
    // 1 = solid, pe size x size (randul 0 = v = 0).
    void SetObstacles(const std::vector<std::uint8_t>& solid);
    void AddSplat(const Splat& s) { pending.push_back(s); }
    void Step(float dt);
    void ClearDye();
    void ClearAll();

    unsigned int Velocity() const { return velocity.Read().Texture(); }
    unsigned int Dye() const { return dye.Read().Texture(); }
    unsigned int Pressure() const { return pressure.Read().Texture(); }
    unsigned int Curl() const { return curl.Texture(); }
    unsigned int Ripple() const { return ripple.Read().Texture(); }
    unsigned int Obstacles() const { return obstacles; }
    int Size() const { return size; }
    const Passes& Runner() const { return passes; }
    float Domain() const { return domain; }

    FluidParams params;

private:
    void ApplySplat(const Splat& s);
    void Scale(PingPong& field, float factor);

    int size = 256;
    float domain = 16.0f;
    float rippleClock = 0.0f;
    Passes passes;
    PingPong velocity, dye, pressure, ripple;
    SimTarget divergence, curl;
    unsigned int obstacles = 0;
    std::vector<Splat> pending;
    gl::Shader advectShader, splatShader, curlShader, vorticityShader, divergenceShader, pressureShader,
        gradientShader, rippleShader, scaleShader;
};

} // namespace pond
