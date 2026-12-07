// Proiect 22 - Simulare de fluid pe GPU: iazul cu cerneala (cod de baza)
//
// O gradina japoneza cu un iaz. Pe apa se picura cerneala (ca in arta suminagashi): simularea "stable fluids"
// (Fluid.h) ruleaza pe texturi ping-pong 256 x 256 care acopera iazul, iar shaderul apei afiseaza cerneala
// transportata de curenti, valurelele, fundul vazut prin apa si reflexia cerului.
// Gata: gradina (modele, cer, zi/noapte, felinare), camera orbitala, sperietoarea de bambus care toarna apa in
// iaz, cadrul simularii (texturi ping-pong, trecerile, obstacolele, valurelele, vorticity confinement),
// interfata si sunetul.
// De facut: advectia (cerinta 1, advect.frag), proiectia (cerinta 2, divergence.frag, pressure.frag,
// gradient.frag si bucla Jacobi din Fluid.cpp), injectarea cu mouse-ul (cerinta 3, WaterHit si splat.frag),
// cerneala pe apa (cerinta 4, water.frag), umbrele (cerintele comune).

#include <proiect/Common.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "Fluid.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;
using namespace pond;

#ifdef __EMSCRIPTEN__
EM_JS(int, JsQueryInt, (const char* key, int fallback), {
    var v = null;
    try { v = new URLSearchParams(window.location.search).get(UTF8ToString(key)); } catch (e) {}
    var n = parseInt(v, 10);
    return isNaN(n) ? fallback : n;
});
#else
int JsQueryInt(const char*, int fallback) { return fallback; }
#endif

namespace {

constexpr float kDomain = 16.0f; // simularea acopera patratul [-8, 8] x [-8, 8] (m)
constexpr int kSimSize = 256;
constexpr float kGroundY = 0.30f;
const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

// Conturul iazului (aceeasi formula ca in make_assets.py si water.frag).
float PondRadius(float theta)
{
    return 6.0f + 0.8f * std::sin(2.0f * theta + 0.5f) + 0.45f * std::sin(3.0f * theta + 1.7f) +
           0.25f * std::sin(5.0f * theta + 0.3f);
}

bool InPond(glm::vec2 p, float margin = 0.0f)
{
    return glm::length(p) < PondRadius(std::atan2(p.y, p.x)) + margin;
}

glm::vec2 ToUv(glm::vec2 xz) { return xz / kDomain + 0.5f; }

float GroundHeight(float x, float z)
{
    const float d = std::sqrt(x * x + z * z);
    float t = glm::clamp((d - 11.0f) / 14.0f, 0.0f, 1.0f);
    t = t * t * (3.0f - 2.0f * t);
    const float hills = 1.6f * std::sin(x * 0.11f + 0.7f) * std::cos(z * 0.09f - 0.4f) +
                        0.9f * std::sin(x * 0.23f - z * 0.17f) + 1.2f;
    return kGroundY + t * hills * 1.6f;
}

glm::vec3 Hue(float h)
{
    const glm::vec3 k = glm::abs(glm::fract(glm::vec3(h) + glm::vec3(0.0f, 2.0f / 3.0f, 1.0f / 3.0f)) * 6.0f - 3.0f);
    return glm::clamp(k - 1.0f, 0.0f, 1.0f);
}

struct Ink {
    const char* name;
    glm::vec3 color;
};
const std::array<Ink, 7> kInks = {{{"Sumi (negru)", {0.03f, 0.03f, 0.04f}},
                                   {"Indigo", {0.08f, 0.16f, 0.60f}},
                                   {"Vermilion", {0.88f, 0.16f, 0.06f}},
                                   {"Ocru", {0.92f, 0.62f, 0.10f}},
                                   {"Jad", {0.06f, 0.62f, 0.44f}},
                                   {"Alb (gofun)", {0.95f, 0.95f, 0.90f}},
                                   {"Curcubeu", {1.0f, 1.0f, 1.0f}}}};

enum class Tool { Ink, Finger };
const char* const kViewModes[] = {"Normal", "Viteza", "Presiunea", "Vorticitatea", "Obstacole"};

struct Placement {
    std::string kind;
    glm::vec3 position;
    float rotation; // grade, in jurul lui Y
    float scale;
};

std::vector<Placement> LoadPlacements(const std::string& path)
{
    std::vector<Placement> out;
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        Placement p;
        in >> p.kind >> p.position.x >> p.position.y >> p.position.z >> p.rotation >> p.scale;
        if (in) out.push_back(p);
    }
    return out;
}

glm::mat4 Place(const glm::vec3& pos, float rotationDegrees, float scale)
{
    return glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), pos), glm::radians(rotationDegrees), kUp),
                      glm::vec3(scale));
}

struct Stone {
    glm::vec2 xz;
    float radius;   // raza obstacolului (m)
    float rotation;
    bool user;      // pusa de utilizator (extindere)
};

} // namespace

class PondApp : public Application {
public:
    PondApp() : Application({.title = "Proiect 22 - Iazul cu cerneala"}) {}

private:
    // ---------------------------------------------------------------------------------------------
    // Initializare

    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(22, 256);

        fluid.Init(kSimSize, 512, kDomain);
        waterShader = LoadShader(paths::Lab("shaders/water.vert"), paths::Lab("shaders/water.frag"));
        waterShader.Use();
        waterShader.Set("uDye", 0);
        waterShader.Set("uRipple", 1);
        waterShader.Set("uBottom", 2);
        waterShader.Set("uDebug", 4);
        waterShader.Set("uSkyMap", 5);

        atlas = LoadTexture(Asset("atlas.png"));
        grass = LoadTexture(Asset("iarba.png"));
        pebbles = LoadTexture(Asset("pietris.png"));
        auto load = [](const char* name) { return Mesh(LoadObj(Asset(name))); };
        terrain.emplace(load("teren.obj"));
        basin.emplace(load("bazin.obj"));
        border.emplace(load("margine.obj"));
        rock.emplace(load("piatra.obj"));
        bridge.emplace(load("pod.obj"));
        lantern.emplace(load("felinar.obj"));
        incense.emplace(load("vas_tamaie.obj"));
        maple.emplace(load("artar.obj"));
        pine.emplace(load("pin.obj"));
        pavilion.emplace(load("foisor.obj"));
        fence.emplace(load("gard.obj"));
        scarerFrame.emplace(load("bambus_cadru.obj"));
        scarerTube.emplace(load("bambus_teava.obj"));
        water.emplace(geometry::Grid(kDomain, kDomain, 1, 1));
        glowMesh.emplace(shapes::Cylinder(0.25f, 0.34f, 6, false));
        emberMesh.emplace(geometry::Sphere(0.18f, 12, 8));

        // obiectele din plasare.txt
        std::vector<glm::mat4> maples, pines, fences;
        for (const Placement& p : LoadPlacements(Asset("plasare.txt"))) {
            const glm::mat4 m = Place(p.position, p.rotation, p.scale);
            if (p.kind == "artar") maples.push_back(m);
            else if (p.kind == "pin") pines.push_back(m);
            else if (p.kind == "gard") fences.push_back(m);
            else if (p.kind == "felinar") lanterns.push_back(p.position);
            else if (p.kind == "vas_tamaie") incensePos = p.position;
            else if (p.kind == "foisor") pavilionModel = m;
            else if (p.kind == "bambus") scarerBase = m;
            else if (p.kind == "piatra") decorRocks.push_back(m);
            else if (p.kind == "treapta") stones.push_back({{p.position.x, p.position.z}, p.scale * 0.9f, p.rotation, false});
            else if (p.kind == "pilon") piers.push_back({p.position.x, p.position.z});
        }
        mapleInstances.Attach(*maple);
        mapleInstances.Set(maples);
        pineInstances.Attach(*pine);
        pineInstances.Set(pines);
        fenceInstances.Attach(*fence);
        fenceInstances.Set(fences);
        rockInstances.Attach(*rock);

        BuildPondMask();
        RebuildObstacles();

        audio.Init();
        sounds.garden = audio.Load(Asset("sunete/gradina.wav"));
        sounds.trickle = audio.Load(Asset("sunete/susur.wav"));
        sounds.knock = audio.Load(Asset("sunete/tok.wav"));
        sounds.drop = audio.Load(Asset("sunete/picatura.wav"));
        sounds.splash = audio.Load(Asset("sunete/plescait.wav"));
        sounds.rain = audio.Load(Asset("sunete/ploaie.wav"));
        sounds.chime = audio.Load(Asset("sunete/clopotel.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        sounds.fire = audio.Load(Asset("sunete/foc.wav"));
        voices.garden = audio.Play(sounds.garden, 0.35f, 1.0f, true);
        voices.rain = audio.Play(sounds.rain, 0.0f, 1.0f, true);
        voices.trickle = audio.Play3D(sounds.trickle, SpoutPosition(), 0.5f, 1.0f, true, 3.0f);
        voices.fire = audio.Play3D(sounds.fire, incensePos + glm::vec3(0.0f, 1.8f, 0.0f), 0.25f, 1.0f, true, 2.0f);

        simSpeed = std::clamp(JsQueryInt("viteza", 1), 1, 16);
        showGui = JsQueryInt("ui", 1) != 0;
        hours = static_cast<float>(JsQueryInt("ora", 16)) + 0.5f;
        viewMode = std::clamp(JsQueryInt("mod", 0), 0, 4);
        if (JsQueryInt("sus", 0) != 0) { // privit de sus (pentru verificarea simularii)
            pitch = 85.0f;
            distance = 15.0f;
            target = glm::vec3(0.0f);
        }
        camera.fovDegrees = 50.0f;
        camera.farPlane = 300.0f;
        UpdateCamera();
    }

    // Partea "solida" a domeniului care nu se schimba: tot ce e in afara iazului.
    void BuildPondMask()
    {
        pondMask.assign(static_cast<std::size_t>(kSimSize) * kSimSize, 0);
        for (int j = 0; j < kSimSize; ++j) {
            for (int i = 0; i < kSimSize; ++i) {
                const glm::vec2 xz = (glm::vec2(i + 0.5f, j + 0.5f) / static_cast<float>(kSimSize) - 0.5f) * kDomain;
                pondMask[static_cast<std::size_t>(j) * kSimSize + i] = InPond(xz, -0.08f) ? 0 : 1;
            }
        }
    }

    // Obstacolele: malul + pietrele + pilonii podului, rasterizate pe grila simularii.
    void RebuildObstacles()
    {
        std::vector<std::uint8_t> solid = pondMask;
        auto stamp = [&](glm::vec2 c, float r) {
            const float cell = kDomain / static_cast<float>(kSimSize);
            const glm::vec2 g = (c / kDomain + 0.5f) * static_cast<float>(kSimSize);
            const int R = static_cast<int>(std::ceil(r / cell)) + 1;
            for (int j = static_cast<int>(g.y) - R; j <= static_cast<int>(g.y) + R; ++j) {
                for (int i = static_cast<int>(g.x) - R; i <= static_cast<int>(g.x) + R; ++i) {
                    if (i < 0 || j < 0 || i >= kSimSize || j >= kSimSize) continue;
                    const glm::vec2 p = (glm::vec2(i + 0.5f, j + 0.5f) / static_cast<float>(kSimSize) - 0.5f) * kDomain;
                    if (glm::length(p - c) < std::max(r, cell * 1.2f)) solid[static_cast<std::size_t>(j) * kSimSize + i] = 1;
                }
            }
        };
        for (const Stone& s : stones) stamp(s.xz, s.radius);
        for (const glm::vec2& p : piers) stamp(p, 0.14f);
        fluid.SetObstacles(solid);

        std::vector<glm::mat4> models = decorRocks;
        for (const Stone& s : stones) models.push_back(Place({s.xz.x, -0.08f, s.xz.y}, s.rotation, s.radius / 0.9f));
        rockInstances.Set(models);
    }



    // ---------------------------------------------------------------------------------------------
    // Camera orbitala: click dreapta + tragere = rotire, rotita = zoom, WASD = deplasarea tintei

    void UpdateCamera()
    {
        const float y = glm::radians(yaw), p = glm::radians(pitch);
        glm::vec3 eye = target + distance * glm::vec3(std::cos(p) * std::sin(y), std::sin(p), std::cos(p) * std::cos(y));
        eye.y = std::max(eye.y, GroundHeight(eye.x, eye.z) + 0.6f);
        camera.SetPosition(eye);
        camera.LookAt(target);
    }

    void ControlCamera(const Input& in, float dt)
    {
        if (!in.GuiWantsMouse()) {
            if (in.IsMouseDown(GLFW_MOUSE_BUTTON_RIGHT)) {
                yaw -= in.MouseDelta().x * 0.25f;
                pitch = glm::clamp(pitch + in.MouseDelta().y * 0.2f, 4.0f, 85.0f);
            }
            distance = glm::clamp(distance * std::pow(0.9f, in.ScrollDelta().y), 4.0f, 45.0f);
        }
        if (!in.GuiWantsKeyboard()) {
            const float y = glm::radians(yaw);
            const glm::vec3 forward(-std::sin(y), 0.0f, -std::cos(y)), right(std::cos(y), 0.0f, -std::sin(y));
            glm::vec3 move(0.0f);
            if (in.IsKeyDown(GLFW_KEY_W)) move += forward;
            if (in.IsKeyDown(GLFW_KEY_S)) move -= forward;
            if (in.IsKeyDown(GLFW_KEY_D)) move += right;
            if (in.IsKeyDown(GLFW_KEY_A)) move -= right;
            if (glm::length(move) > 0.0f) target += glm::normalize(move) * dt * distance * 0.5f;
            target.x = glm::clamp(target.x, -25.0f, 25.0f);
            target.z = glm::clamp(target.z, -25.0f, 25.0f);
            target.y = std::max(0.0f, GroundHeight(target.x, target.z) - 0.3f);
        }
        UpdateCamera();
    }

    // ---------------------------------------------------------------------------------------------
    // Interactiunea cu apa

    std::optional<glm::vec2> WaterHit(const Input& in) const
    {
        int ww = 1, wh = 1;
        glfwGetWindowSize(GetWindow(), &ww, &wh);
        glm::vec3 o, d;
        ScreenRay(camera, AspectRatio(), in.MousePosition(), glm::vec2(ww, wh), o, d);
        // TODO (cerinta 3): punctul in care raza (o, d) intersecteaza planul apei y = 0: t = -o.y / d.y (daca raza
        // coboara, d.y < 0), punctul (o.x + d.x t, o.z + d.z t). Intoarceti-l doar daca e in iaz (InPond).
        (void)o;
        (void)d;
        return std::nullopt;
    }

    glm::vec3 CurrentInk() const
    {
        if (inkIndex == 6) return Hue(static_cast<float>(Time()) * 0.07f) * 0.9f + 0.05f;
        return kInks[static_cast<std::size_t>(inkIndex)].color;
    }

    // O picatura de cerneala (amount = 0: apa curata, doar valurel). Extindere: picaturi care se intind in inele.
    void Drop(glm::vec2 xz, const glm::vec3& color, float amount, float radius, float /*spread*/)
    {
        fluid.AddSplat({ToUv(xz), glm::vec2(0.0f), glm::vec4(color * amount, amount), radius, 0.0f, 0.03f});
        audio.Play3D(sounds.drop, {xz.x, 0.0f, xz.y}, 0.5f, 0.8f + 0.5f * Random01(rng), false, 6.0f);
    }


    void HandleWater(const Input& in, float dt)
    {
        const bool down = in.IsMouseDown(GLFW_MOUSE_BUTTON_LEFT) && !in.GuiWantsMouse();
        const std::optional<glm::vec2> hit = WaterHit(in);

        if (in.WasMousePressed(GLFW_MOUSE_BUTTON_LEFT) && !in.GuiWantsMouse()) {
            pressPosition = in.MousePosition();
            pressTime = static_cast<float>(Time());
            moved = false;
            lastHit = hit;
            idle = 0.0f;
        }
        if (!down) {
            if (wasDown && !moved && lastHit) {
                // click scurt: o picatura
                if (tool == Tool::Ink) {
                    Drop(*lastHit, CurrentInk(), 2.5f * strength, brush, 0.5f * strength);
                } else {
                    fluid.AddSplat({ToUv(*lastHit), glm::vec2(0.0f), glm::vec4(0.0f), brush, 0.0f, 0.06f});
                    audio.Play3D(sounds.drop, {lastHit->x, 0.0f, lastHit->y}, 0.4f, 0.7f, false, 6.0f);
                }
            }
            wasDown = false;
            return;
        }
        wasDown = true;
        if (glm::length(in.MousePosition() - pressPosition) > 6.0f) moved = true;
        if (!hit) {
            lastHit = hit;
            return;
        }
        if (moved && lastHit) {
            // tragere: impuls in directia miscarii, cerneala de-a lungul urmei
            glm::vec2 velocity = (*hit - *lastHit) / std::max(dt, 1e-3f);
            const float speed = glm::length(velocity);
            if (speed > 7.0f) velocity *= 7.0f / speed;
            const float steps = std::clamp(std::ceil(glm::length(*hit - *lastHit) / (brush * 0.5f)), 1.0f, 6.0f);
            for (int k = 1; k <= static_cast<int>(steps); ++k) {
                const glm::vec2 p = glm::mix(*lastHit, *hit, static_cast<float>(k) / steps);
                const float amount = tool == Tool::Ink ? 0.7f * strength / steps : 0.0f;
                fluid.AddSplat({ToUv(p), velocity * 0.6f * strength, glm::vec4(CurrentInk() * amount, amount), brush * 0.7f, 0.0f,
                                tool == Tool::Finger ? 0.01f : 0.004f});
            }
        }
        lastHit = hit;
    }


    // Demonstratia automata: cat timp nimeni nu atinge apa, se picura cerneala din cand in cand.
    void AutoDemo(float dt)
    {
        idle += dt;
        if (!autoDemo || idle < 3.0f) return;
        // "pieptanarea": dupa fiecare serie de inele, un deget trage incet prin ele (desenele marmorate)
        if (demoStroke > 0.0f) {
            demoStroke -= dt;
            const glm::vec2 p = demoCenter + demoDirection * (1.2f - demoStroke * 2.0f);
            fluid.AddSplat({ToUv(p), demoDirection * 1.1f, glm::vec4(0.0f), 0.3f, 0.0f, 0.002f});
        }
        demoTimer -= dt;
        if (demoTimer > 0.0f) return;
        demoTimer = 0.35f;
        const int k = demoStep % 12;
        if (k == 0) {
            const float a = Random01(rng) * 6.2832f;
            const float r = std::sqrt(Random01(rng)) * PondRadius(a) * 0.55f;
            demoCenter = {std::cos(a) * r, std::sin(a) * r};
            demoInk = static_cast<int>(Random01(rng) * 5.99f);
        }
        // inele: cerneala, apa curata, alta cerneala, apa curata...
        if (k < 8) {
            if (k % 2 == 0) Drop(demoCenter, kInks[static_cast<std::size_t>((demoInk + k / 2 * 2) % 6)].color, 2.5f, 0.35f, 1.0f);
            else Drop(demoCenter, glm::vec3(0.0f), 0.0f, 0.35f, 1.1f);
        } else if (k == 9) {
            const float a = Random01(rng) * 6.2832f;
            demoDirection = {std::cos(a), std::sin(a)};
            demoStroke = 1.2f;
        }
        ++demoStep;
    }

    // ---------------------------------------------------------------------------------------------
    // Sperietoarea de bambus

    glm::mat4 TubeModel() const
    {
        return glm::rotate(glm::translate(scarerBase, glm::vec3(0.0f, 0.72f, 0.0f)), glm::radians(scarer.angle),
                           glm::vec3(1.0f, 0.0f, 0.0f));
    }
    glm::vec3 SpoutPosition() const { return glm::vec3(TubeModel() * glm::vec4(0.0f, 0.0f, -0.65f, 1.0f)); }

    void UpdateScarer(float dt)
    {
        const float rate = rainOn ? 2.5f : 1.0f; // ploaia o umple mai repede
        switch (scarer.phase) {
        case 0: // se umple: capatul deschis coboara incet
            scarer.fill += dt * rate / 7.0f;
            scarer.angle = 22.0f - 10.0f * scarer.fill;
            if (scarer.fill >= 1.0f) scarer.phase = 1;
            break;
        case 1: // se rastoarna
            scarer.angle -= 150.0f * dt;
            if (scarer.angle <= -32.0f) {
                scarer.angle = -32.0f;
                scarer.phase = 2;
                scarer.timer = 0.7f;
                audio.Play3D(sounds.splash, SpoutPosition(), 0.6f, 1.0f, false, 5.0f);
            }
            break;
        case 2: { // toarna apa in iaz
            scarer.timer -= dt;
            const glm::vec3 s = SpoutPosition();
            const glm::vec2 inward = -glm::normalize(glm::vec2(s.x, s.z));
            fluid.AddSplat({ToUv(glm::vec2(s.x, s.z) + inward * 0.3f), inward * 2.2f, glm::vec4(0.0f), 0.45f, 0.0f, 0.025f});
            if (scarer.timer <= 0.0f) scarer.phase = 3;
            break;
        }
        default: // revine si loveste piatra: "tok"
            scarer.angle += 260.0f * dt;
            if (scarer.angle >= 24.0f) {
                scarer.angle = 22.0f;
                scarer.phase = 0;
                scarer.fill = 0.0f;
                audio.Play3D(sounds.knock, glm::vec3(scarerBase * glm::vec4(0.0f, 0.1f, 0.5f, 1.0f)), 1.0f, 1.0f, false, 6.0f);
            }
        }
        // un firicel de apa curge mereu din tub (preaplinul): un curent slab care tine iazul in miscare
        const glm::vec3 s = SpoutPosition();
        const glm::vec2 inward = -glm::normalize(glm::vec2(s.x, s.z));
        fluid.AddSplat({ToUv(glm::vec2(s.x, s.z) + inward * 0.4f), inward * 0.35f * current, glm::vec4(0.0f), 0.6f, 0.0f, 0.0f});
    }

    glm::vec2 windDirection() const { return {std::cos(glm::radians(windAngle)), std::sin(glm::radians(windAngle))}; }

    // ---------------------------------------------------------------------------------------------
    // Actualizare

    // Un pas de simulare: demonstratia, sperietoarea, ploaia, apoi fluidul (pe GPU).
    void Simulate(float dt, float t)
    {
        AutoDemo(dt);
        UpdateScarer(dt);
        if (rainOn) {
            rainAccumulator += dt * 70.0f; // picaturi aleatoare (doar valurele)
            while (rainAccumulator >= 1.0f) {
                rainAccumulator -= 1.0f;
                const float a = Random01(rng) * 6.2832f;
                const float r = std::sqrt(Random01(rng)) * PondRadius(a);
                fluid.AddSplat({ToUv({std::cos(a) * r, std::sin(a) * r}), glm::vec2(0.0f), glm::vec4(0.0f), 0.1f, 0.0f, 0.012f});
            }
        }
        fluid.Step(dt);
        (void)t;
    }

    void OnUpdate(float dt) override
    {
        const Input& in = GetInput();
        const float t = static_cast<float>(Time());
        ControlCamera(in, dt);
        HandleWater(in, dt);

        if (!in.GuiWantsKeyboard()) {
            for (int k = 0; k < 7; ++k)
                if (in.WasKeyPressed(GLFW_KEY_1 + k)) inkIndex = k;
            if (in.WasKeyPressed(GLFW_KEY_C)) fluid.ClearDye();
            if (in.WasKeyPressed(GLFW_KEY_R)) rainOn = !rainOn;
            if (in.WasKeyPressed(GLFW_KEY_N)) hours = hours > 6.0f && hours < 18.5f ? 21.0f : 10.5f;
            if (in.WasKeyPressed(GLFW_KEY_SPACE)) paused = !paused;
            if (in.WasKeyPressed(GLFW_KEY_V)) viewMode = (viewMode + 1) % 5;
            if (in.WasKeyPressed(GLFW_KEY_T)) tool = static_cast<Tool>((static_cast<int>(tool) + 1) % 2);
            if (in.WasKeyPressed(GLFW_KEY_M)) audio.SetMuted(!audio.Muted());
        }

        fluid.params.wind = windDirection() * windSpeed * 0.06f;
        if (!paused) {
            // ?viteza=N face N pasi de simulare pe cadru (pentru capturi pe calculatoare lente)
            const float step = std::min(dt, 1.0f / 30.0f);
            for (int i = 0; i < simSpeed; ++i) Simulate(step, t + step * static_cast<float>(i));
        }

        // vantul suna clopotelul din foisor
        chimeTimer -= dt * (0.2f + windSpeed);
        if (chimeTimer <= 0.0f) {
            chimeTimer = 12.0f + 10.0f * Random01(rng);
            if (windSpeed > 0.5f) audio.Play3D(sounds.chime, glm::vec3(pavilionModel[3]) + glm::vec3(0.0f, 2.8f, 0.0f), 0.35f, 1.0f, false, 6.0f);
        }

        const Environment env = SceneEnvironment();
        audio.SetListener(camera);
        audio.SetVolume(voices.garden, 0.35f * (rainOn ? 0.4f : 1.0f) * (0.3f + 0.7f * env.dayFactor));
        audio.SetVolume(voices.rain, rainOn ? 0.5f : 0.0f);
    }

    Environment SceneEnvironment() const
    {
        Environment env = DayNight(hours, rainOn ? 0.03f : 0.008f);
        if (rainOn) {
            env.sunColor *= 0.3f;
            env.ambient *= 0.8f;
            env.skyTop = glm::mix(env.skyTop, glm::vec3(0.45f, 0.48f, 0.52f) * (0.2f + 0.8f * env.dayFactor), 0.8f);
            env.skyHorizon = glm::mix(env.skyHorizon, glm::vec3(0.55f, 0.58f, 0.6f) * (0.2f + 0.8f * env.dayFactor), 0.8f);
            env.fogColor = env.skyHorizon;
        }
        return env;
    }

    LightSet SceneLights(const Environment& env) const
    {
        LightSet set;
        const float night = 1.0f - env.dayFactor;
        if (night > 0.05f) {
            for (const glm::vec3& p : lanterns)
                set.points.push_back({p + glm::vec3(0.0f, 1.45f, 0.0f), 8.0f, glm::vec3(1.0f, 0.68f, 0.35f), 2.2f * night});
        }
        set.points.push_back({incensePos + glm::vec3(0.0f, 1.6f, 0.0f), 3.0f, glm::vec3(1.0f, 0.42f, 0.12f), 0.3f + 0.9f * night});
        return set;
    }

    // ---------------------------------------------------------------------------------------------
    // Desenare

    void SetupFrame(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& eye, const glm::vec4& clip)
    {
        const Environment env = SceneEnvironment();
        frame->SetCamera(view, projection, eye);
        frame->SetEnvironment(env);
        frame->SetLights(SceneLights(env));
        frame->SetTime(static_cast<float>(Time()));
        frame->SetClipPlane(clip);
    }

    // Obiectele scenei (fara pajiste si iaz); tot ele arunca umbre.
    void DrawObjects() const
    {
        const Material stone{.texture = &atlas, .shininess = 12.0f, .specular = 0.08f};
        lit.Draw(*border, glm::mat4(1.0f), stone);
        lit.Draw(*bridge, glm::mat4(1.0f), Material{.texture = &atlas, .shininess = 40.0f, .specular = 0.25f});
        for (const glm::vec3& p : lanterns) lit.Draw(*lantern, Place(p, 0.0f, 1.0f), stone);
        lit.Draw(*incense, Place(incensePos, 0.0f, 1.0f), Material{.texture = &atlas, .shininess = 48.0f, .specular = 0.35f});
        lit.Draw(*pavilion, pavilionModel, Material{.texture = &atlas, .shininess = 16.0f, .specular = 0.1f});
        lit.Draw(*scarerFrame, scarerBase, stone);
        lit.Draw(*scarerTube, TubeModel(), Material{.texture = &atlas, .shininess = 40.0f, .specular = 0.3f});
        lit.DrawInstanced(*maple, mapleInstances, Material{.texture = &atlas, .shininess = 8.0f, .specular = 0.05f});
        lit.DrawInstanced(*pine, pineInstances, Material{.texture = &atlas, .shininess = 8.0f, .specular = 0.05f});
        lit.DrawInstanced(*fence, fenceInstances, Material{.texture = &atlas, .shininess = 20.0f, .specular = 0.1f});
        lit.DrawInstanced(*rock, rockInstances, stone);
    }

    void DrawGround() const
    {
        lit.Draw(*terrain, glm::mat4(1.0f), Material{.texture = &grass, .shininess = 6.0f, .specular = 0.03f});
        lit.Draw(*basin, glm::mat4(1.0f), Material{.texture = &pebbles, .shininess = 10.0f, .specular = 0.05f});
    }

    // Felinarele aprinse si jarul din vas (emisie, fara iluminare).
    void DrawGlow(const Environment& env) const
    {
        const float night = 1.0f - env.dayFactor;
        if (night > 0.05f) {
            for (const glm::vec3& p : lanterns)
                lit.Draw(*glowMesh, Place(p + glm::vec3(0.0f, 1.28f, 0.0f), 30.0f, 1.0f),
                         Material{.color = {0.0f, 0.0f, 0.0f, 1.0f}, .emissive = glm::vec3(1.6f, 1.0f, 0.45f) * night, .specular = 0.0f});
        }
        {
            const float flicker = 0.8f + 0.2f * std::sin(static_cast<float>(Time()) * 13.0f);
            lit.Draw(*emberMesh, Place(incensePos + glm::vec3(0.0f, 1.42f, 0.0f), 0.0f, 1.0f),
                     Material{.color = {0.0f, 0.0f, 0.0f, 1.0f}, .emissive = glm::vec3(2.4f, 0.8f, 0.2f) * flicker, .specular = 0.0f});
        }
    }

    void DrawWater() const
    {
        const Environment env = SceneEnvironment();
        waterShader.Use();
        waterShader.Set("uModel", glm::mat4(1.0f));
        waterShader.Set("uDomain", kDomain);
        waterShader.Set("uViewMode", viewMode);
        waterShader.Set("uSkyTop", env.skyTop);
        waterShader.Set("uSkyHorizon", env.skyHorizon);
        waterShader.Set("uCloudCover", rainOn ? 0.85f : 0.45f);
        const unsigned int debug[] = {0, fluid.Velocity(), fluid.Pressure(), fluid.Curl(), fluid.Obstacles()};
        const unsigned int textures[] = {fluid.Dye(), fluid.Ripple(), pebbles.Id(), 0u,
                                         viewMode > 0 ? debug[viewMode] : fluid.Velocity()};
        for (int i = 0; i < 5; ++i) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, textures[i]);
        }
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_CUBE_MAP, sky.Cubemap());
        water->Draw();
        glActiveTexture(GL_TEXTURE0);
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = SceneEnvironment();
        SetupFrame(camera.ViewMatrix(), camera.ProjectionMatrix(AspectRatio()), camera.Position(), glm::vec4(0.0f));

        // TODO (cerintele comune): umbrele de la soare (noaptea de la luna, env.sunDirection): o harta de adancime
        // randata din directia luminii, cu o camera ortografica care acopera gradina (centrul (0, 1, 0), raza ~17 m),
        // in care se deseneaza obiectele din DrawObjects(); apoi frame->SetShadow(true, lumina -> [0,1]^3) si harta
        // legata la unitatea kShadowTextureUnit. Pajistea, malul, fundul si apa primesc umbrele prin ShadowFactor().
        frame->Upload();

        gl::Framebuffer::BindDefault(Width(), Height());
        glClearColor(env.fogColor.r, env.fogColor.g, env.fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        DrawGround();
        DrawObjects();
        DrawGlow(env);
        DrawWater();
        sky.Draw(env, t, rainOn ? 0.85f : 0.45f);
    }


    // ---------------------------------------------------------------------------------------------
    // Interfata

    void OnGui() override
    {
        if (!showGui) return;
        Hud("Proiect 22 - Iazul cu cerneala",
            {"click / tragere pe apa: cerneala",
             "click dreapta + mouse: rotire   rotita: zoom   WASD: deplasare",
             "1-7 culoarea   T unealta   C sterge cerneala   V vizualizare   R ploaie   N noapte   spatiu pauza"});

        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 300.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(290.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Iazul");
        ImGui::TextUnformatted("Unealta");
        const char* tools[] = {"Cerneala", "Deget (fara cerneala)"};
        for (int i = 0; i < 2; ++i) {
            if (ImGui::RadioButton(tools[i], static_cast<int>(tool) == i)) {
                tool = static_cast<Tool>(i);
                audio.Play(sounds.click, 0.4f);
            }
            if (i % 2 == 0) ImGui::SameLine(140.0f);
        }
        ImGui::Separator();
        ImGui::TextUnformatted("Cerneala");
        for (int i = 0; i < 7; ++i) {
            ImGui::PushID(i);
            if (i > 0) ImGui::SameLine();
            const glm::vec3 c = i == 6 ? Hue(static_cast<float>(Time()) * 0.07f) : kInks[static_cast<std::size_t>(i)].color;
            if (inkIndex == i) ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 3.0f);
            if (ImGui::ColorButton(kInks[static_cast<std::size_t>(i)].name, ImVec4(c.r, c.g, c.b, 1.0f), 0, ImVec2(30, 30))) {
                inkIndex = i;
                audio.Play(sounds.click, 0.4f);
            }
            if (inkIndex == i) ImGui::PopStyleVar();
            ImGui::PopID();
        }
        ImGui::SliderFloat("Pensula (m)", &brush, 0.15f, 1.2f, "%.2f");
        ImGui::SliderFloat("Putere", &strength, 0.2f, 2.5f, "%.1f");
        ImGui::Checkbox("Demonstratie automata", &autoDemo);
        if (ImGui::Button("Sterge cerneala (C)")) fluid.ClearDye();

        if (ImGui::CollapsingHeader("Simularea", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat("Vorticitate", &fluid.params.vorticity, 0.0f, 60.0f, "%.0f");
            ImGui::SliderInt("Iteratii presiune", &fluid.params.pressureIterations, 1, 80);
            ImGui::SliderFloat("Disipare viteza", &fluid.params.velocityDissipation, 0.0f, 2.0f, "%.2f");
            ImGui::SliderFloat("Disipare cerneala", &fluid.params.dyeDissipation, 0.0f, 0.5f, "%.3f");
            ImGui::SliderFloat("Curentul din tub", &current, 0.0f, 3.0f, "%.1f");
            ImGui::Combo("Vizualizare (V)", &viewMode, kViewModes, 5);
            ImGui::Checkbox("Pauza (spatiu)", &paused);
            ImGui::SameLine();
            if (ImGui::Button("Reset")) fluid.ClearAll();
        }
        if (ImGui::CollapsingHeader("Scena", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat("Ora", &hours, 0.0f, 24.0f, "%.1f");
            ImGui::SliderFloat("Vant (m/s)", &windSpeed, 0.0f, 6.0f, "%.1f");
            ImGui::SliderFloat("Directia vantului", &windAngle, 0.0f, 360.0f, "%.0f grade");
            ImGui::Checkbox("Ploaie (R)", &rainOn);
        }
        audio.Gui();
        ImGui::End();
    }

    // ---------------------------------------------------------------------------------------------

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    Camera camera;
    Fluid2D fluid;
    gl::Shader waterShader;
    gl::Texture2D atlas, grass, pebbles;
    std::optional<Mesh> terrain, basin, border, rock, bridge, lantern, incense, maple, pine, pavilion, fence,
        scarerFrame, scarerTube, water, glowMesh, emberMesh;
    InstanceBuffer mapleInstances, pineInstances, fenceInstances, rockInstances;

    std::vector<glm::vec3> lanterns;
    std::vector<glm::mat4> decorRocks;
    std::vector<glm::vec2> piers;
    std::vector<Stone> stones;
    std::vector<std::uint8_t> pondMask;
    glm::vec3 incensePos{0.0f};
    glm::mat4 pavilionModel{1.0f}, scarerBase{1.0f};

    struct {
        float angle = 22.0f, fill = 0.3f, timer = 0.0f;
        int phase = 0;
    } scarer;

    // camera
    glm::vec3 target{0.5f, 0.0f, 0.0f};
    float yaw = 20.0f, pitch = 34.0f, distance = 17.0f;

    // interactiunea
    Tool tool = Tool::Ink;
    int inkIndex = 6;
    float brush = 0.45f, strength = 1.0f;
    bool wasDown = false, moved = false;
    glm::vec2 pressPosition{0.0f};
    float pressTime = 0.0f;
    std::optional<glm::vec2> lastHit;
    bool autoDemo = true;
    float idle = 10.0f, demoTimer = 0.0f;
    int demoStep = 0, demoInk = 0;
    glm::vec2 demoCenter{0.0f}, demoDirection{1.0f, 0.0f};
    float demoStroke = 0.0f;

    // scena
    float hours = 16.5f, windSpeed = 0.8f, windAngle = 30.0f, current = 1.0f;
    bool rainOn = false, paused = false;
    int viewMode = 0;
    int simSpeed = 1;
    bool showGui = true;
    float rainAccumulator = 0.0f, chimeTimer = 8.0f;
    std::uint32_t rng = 2207;

    struct {
        int garden = -1, trickle = -1, knock = -1, drop = -1, splash = -1, rain = -1, chime = -1, click = -1, fire = -1;
    } sounds;
    struct {
        int garden = -1, rain = -1, trickle = -1, fire = -1;
    } voices;
};

int main()
{
    PondApp app;
    return app.Run();
}
