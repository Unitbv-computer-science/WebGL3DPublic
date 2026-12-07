// Proiect 19 - Configurator 3D de produs: un SUV compact (cod de baza)
//
// Masina (model propriu, fara sigle; piesele mobile au originea in balama) sta pe platoul rotativ al unui
// showroom. Sunt gata: incarcarea pieselor, showroom-ul si scena de exterior (cer, pavaj, copaci), luminile,
// shaderul masinii (atlasul de culori + atlasul de materiale: ce texel ia culoarea aleasa), interfata cu paleta,
// jantele, etrierele, tapiteria si optiunile, pretul, animatia de deschidere si sunetele.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

// Geometria masinii (aceleasi valori ca in make_assets.py)
constexpr float kFrontAxle = -1.32f, kRearAxle = 1.35f, kWheelY = 0.35f, kTrack = 0.77f;
const glm::vec3 kHingeFront(0.88f, 0.0f, -0.70f), kHingeRear(0.88f, 0.0f, 0.35f);
const glm::vec3 kHingeHood(0.0f, 1.0f, -0.80f), kHingeTail(0.0f, 1.62f, 1.80f);
const glm::vec3 kSteeringWheel(-0.36f, 0.98f, -0.30f);
constexpr float kTurntableY = 0.08f, kTurntableRadius = 3.2f;
constexpr int kEnvSize = 256;

struct Swatch {
    const char* name;
    glm::vec3 color;
};

const std::array<Swatch, 10> kPaints = {{
    {"Alb glaciar", {0.90f, 0.91f, 0.90f}},     {"Negru nacru", {0.03f, 0.03f, 0.035f}},
    {"Gri comet", {0.33f, 0.35f, 0.38f}},       {"Argintiu platinat", {0.66f, 0.67f, 0.69f}},
    {"Albastru cosmos", {0.06f, 0.17f, 0.46f}}, {"Rosu fuego", {0.58f, 0.04f, 0.04f}},
    {"Portocaliu arizona", {0.86f, 0.33f, 0.06f}}, {"Verde kaki", {0.32f, 0.35f, 0.24f}},
    {"Bej desert", {0.68f, 0.58f, 0.43f}},      {"Turcoaz", {0.05f, 0.45f, 0.48f}},
}};
const char* const kFinishes[] = {"Solida", "Metalizata", "Mata", "Perlata"};
const int kFinishPrice[] = {0, 590, 1290, 890};
const char* const kRimNames[] = {"Stea, 5 spite duble", "Turbina, 10 spite", "Otel cu capac"};
const int kRimPrice[] = {450, 790, 0};
const std::array<Swatch, 4> kRimColors = {{{"Argintiu", {0.82f, 0.83f, 0.85f}}, {"Negru lucios", {0.04f, 0.04f, 0.045f}},
                                           {"Grafit", {0.22f, 0.23f, 0.25f}}, {"Bronz", {0.55f, 0.40f, 0.22f}}}};
const std::array<Swatch, 4> kCalipers = {{{"Gri", {0.35f, 0.36f, 0.38f}}, {"Rosu", {0.75f, 0.06f, 0.05f}},
                                          {"Galben", {0.95f, 0.72f, 0.05f}}, {"Albastru", {0.08f, 0.30f, 0.80f}}}};
const std::array<Swatch, 4> kTrims = {{{"Textil gri", {0.62f, 0.62f, 0.64f}}, {"Textil negru", {0.16f, 0.16f, 0.17f}},
                                       {"Piele bej", {0.80f, 0.70f, 0.55f}}, {"Piele maro", {0.42f, 0.24f, 0.14f}}}};
const char* const kRoofs[] = {"Ca, caroseria", "Negru", "Alb"};
const char* const kScenes[] = {"Showroom", "Exterior, ziua", "Exterior, noaptea"};
constexpr int kBasePrice = 19990;

struct CarConfig {
    glm::vec3 paint = kPaints[5].color;
    int finish = 1, rim = 0, rimColor = 0, caliper = 1, trim = 0, roof = 1, scene = 0;
    bool rails = true;
};

// Piesele care se deschid
enum Part { DoorFL, DoorFR, DoorRL, DoorRR, Hood, Tailgate, kParts };
const char* const kPartNames[] = {"usa fata stanga", "usa fata dreapta", "usa spate stanga", "usa spate dreapta",
                                  "capota", "haionul"};
const float kPartAngle[] = {68.0f, 68.0f, 70.0f, 70.0f, 55.0f, 80.0f};

// Id-urile pentru picking
constexpr std::uint32_t kPickBody = 1, kPickPart = 2, kPickWheel = 10, kPickInterior = 14;

std::string Hex(glm::vec3 c)
{
    char b[8];
    std::snprintf(b, sizeof b, "%02x%02x%02x", static_cast<int>(glm::clamp(c.r, 0.0f, 1.0f) * 255.0f + 0.5f),
                  static_cast<int>(glm::clamp(c.g, 0.0f, 1.0f) * 255.0f + 0.5f),
                  static_cast<int>(glm::clamp(c.b, 0.0f, 1.0f) * 255.0f + 0.5f));
    return b;
}

std::string Thousands(int v)
{
    std::string s = std::to_string(v);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<std::size_t>(i), " ");
    return s;
}

} // namespace

class ConfiguratorApp : public Application {
public:
    ConfiguratorApp() : Application({.title = "Proiect 19 - Configurator 3D"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(19, 256);
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->AddFontDefault();
        ImFontConfig cfg;
        cfg.SizePixels = 24.0f;
        bigFont = io.Fonts->AddFontDefault(&cfg);

        carShader = LoadShader(paths::Lab("shaders/car.vert"), paths::Lab("shaders/car.frag"));
        BindUniformBlock(carShader, "Frame", kFrameBinding);
        albedo = LoadTexture(Asset("masina.png"));
        material = LoadTexture(Asset("material.png"));
        hallTexture = LoadTexture(Asset("sala.png"));
        floorTexture = LoadTexture(Asset("podea.png"));
        plazaTexture = LoadTexture(Asset("piata.png"));
        treeTexture = LoadTexture(Asset("copac.png"));

        auto load = [](const char* name) { return Mesh(LoadObj(Asset(name))); };
        // cutiile pieselor mobile, in spatiul lor (originea = balamaua): pentru click (cerinta 4)
        const char* partFiles[kParts] = {"usa_fs.obj", "usa_fd.obj", "usa_ss.obj", "usa_sd.obj", "capota.obj", "hayon.obj"};
        for (int p = 0; p < kParts; ++p) {
            const MeshData data = LoadObj(Asset(partFiles[p]));
            partBounds[p] = {glm::vec3(1e9f), glm::vec3(-1e9f)};
            for (const Vertex& v : data.vertices) {
                partBounds[p].lo = glm::min(partBounds[p].lo, v.position);
                partBounds[p].hi = glm::max(partBounds[p].hi, v.position);
            }
        }
        body.emplace(load("caroserie.obj"));
        parts[DoorFL].emplace(load("usa_fs.obj"));
        parts[DoorFR].emplace(load("usa_fd.obj"));
        parts[DoorRL].emplace(load("usa_ss.obj"));
        parts[DoorRR].emplace(load("usa_sd.obj"));
        parts[Hood].emplace(load("capota.obj"));
        parts[Tailgate].emplace(load("hayon.obj"));
        interior.emplace(load("interior.obj"));
        engineBay.emplace(load("motor.obj"));
        steering.emplace(load("volan.obj"));
        tyre.emplace(load("anvelopa.obj"));
        rims[0].emplace(load("janta1.obj"));
        rims[1].emplace(load("janta2.obj"));
        rims[2].emplace(load("janta3.obj"));
        brake.emplace(load("frana.obj"));
        rails.emplace(load("bare.obj"));
        hall.emplace(load("sala.obj"));
        hallLights.emplace(load("lumini.obj"));
        hallFloor.emplace(load("podea.obj"));
        turntable.emplace(load("platou.obj"));
        turntableTop.emplace(load("platou_sus.obj"));
        turntableLed.emplace(load("platou_led.obj"));
        plaza.emplace(load("piata.obj"));
        tree.emplace(load("copac.obj"));
        lamp.emplace(shapes::Cylinder(0.07f, 5.0f, 10));
        lampHead.emplace(geometry::Sphere(0.25f, 12, 8));

        audio.Init();
        sounds.doorOpen = audio.Load(Asset("sunete/usa_deschide.wav"));
        sounds.doorClose = audio.Load(Asset("sunete/usa_inchide.wav"));
        sounds.hood = audio.Load(Asset("sunete/capota.wav"));
        sounds.tailgate = audio.Load(Asset("sunete/hayon.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        sounds.start = audio.Load(Asset("sunete/pornire.wav"));
        sounds.engine = audio.Load(Asset("sunete/motor.wav"));
        sounds.hall = audio.Load(Asset("sunete/sala.wav"));
        sounds.outside = audio.Load(Asset("sunete/afara.wav"));
        sounds.photo = audio.Load(Asset("sunete/foto.wav"));
        sounds.paint = audio.Load(Asset("sunete/vopsea.wav"));
        voices.hall = audio.Play(sounds.hall, 0.25f, 1.0f, true);
        voices.outside = audio.Play(sounds.outside, 0.0f, 1.0f, true);
        voices.engine = audio.Play(sounds.engine, 0.0f, 1.0f, true);

        camera.fovDegrees = 40.0f;
        camera.nearPlane = 0.05f;
        camera.farPlane = 300.0f;
        SetView(0);
        yaw = targetYaw;
        pitch = targetPitch;
        distance = targetDistance;

    }

    int Price() const
    {
        int p = kBasePrice + kFinishPrice[cfg.finish] + kRimPrice[cfg.rim];
        if (cfg.rimColor != 0) p += 200;
        if (cfg.caliper != 0) p += 250;
        if (cfg.roof != 0) p += 390;
        if (cfg.rails) p += 290;
        if (cfg.trim >= 2) p += 950;
        return p;
    }

    // ---------------------------------------------------------------------------------------------
    // Camera orbitala (cu inertie) si vederile predefinite

    void SetView(int v)
    {
        view = v;
        interiorView = v == 4;
        const float yaws[] = {2.1f, -0.75f, -1.5708f, 2.2f, 0.0f};
        const float pitches[] = {0.18f, 0.22f, 0.05f, 1.05f, -0.05f};
        const float dists[] = {6.6f, 6.6f, 6.2f, 7.5f, 0.0f};
        targetYaw = yaws[v];
        targetPitch = pitches[v];
        targetDistance = dists[v] > 0.0f ? dists[v] : targetDistance;
        if (interiorView) { lookYaw = 0.0f; lookPitch = -0.08f; }
    }

    glm::vec3 OrbitTarget() const { return {0.0f, 0.75f + BaseY(), 0.0f}; }
    float BaseY() const { return cfg.scene == 0 ? kTurntableY : 0.0f; }

    void UpdateCamera(float dt)
    {
        // TODO (cerinta 1): camera orbitala in jurul masinii (OrbitTarget()). Cat timp butonul stang e apasat si
        // tragerea a inceput in afara interfetei (dragging), MouseDelta() schimba targetYaw (x) si targetPitch (y,
        // limitat intre -0.02 si 1.35 rad); rotita (ScrollDelta().y) inmulteste targetDistance cu exp(-0.12 * y),
        // limitata intre 3.4 si 14 m. Valorile curente (yaw, pitch, distance) tind spre tinte cu factorul
        // 1 - exp(-7 * dt): asa apare inertia. Camera nu coboara sub 0.25 m. Vederea "Interior" (interiorView): ochii
        // soferului in CarMatrix() * (-0.36, 1.20, 0.12), privirea dupa lookYaw / lookPitch (si unghiul spin).
        // Deocamdata: camera sare direct in pozitia aleasa din butoane.
        (void)dt;
        yaw = targetYaw;
        pitch = targetPitch;
        distance = targetDistance;
        const glm::vec3 target = OrbitTarget();
        camera.SetPosition(target + distance * glm::vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch),
                                                         std::cos(yaw) * std::cos(pitch)));
        camera.LookAt(target);
    }

    // ---------------------------------------------------------------------------------------------
    // Transformarile pieselor

    glm::mat4 CarMatrix() const
    {
        return glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, BaseY(), 0.0f)), spin, kUp);
    }

    float Opening(int p) const { return glm::radians(kPartAngle[p]) * glm::smoothstep(0.0f, 1.0f, openT[p]); }

    glm::mat4 PartMatrix(int p) const
    {
        // TODO (cerinta 4): piesa p se roteste in jurul balamalei cu unghiul Opening(p):
        //   usile: translate(car, balamaua) * rotate(s * unghi, axa Y); s = -1 pe stanga, +1 pe dreapta;
        //          balamaua: kHingeFront / kHingeRear, cu x inmultit cu s;
        //   capota: translate(car, kHingeHood) * rotate(+unghi, axa X); haionul: kHingeTail, rotate(-unghi, axa X).
        // Deocamdata piesele stau inchise (fiecare are originea in balama, deci o translatie e obligatorie).
        const glm::mat4 car = CarMatrix();
        switch (p) {
        case DoorFL: return glm::translate(car, glm::vec3(-kHingeFront.x, kHingeFront.y, kHingeFront.z));
        case DoorFR: return glm::translate(car, kHingeFront);
        case DoorRL: return glm::translate(car, glm::vec3(-kHingeRear.x, kHingeRear.y, kHingeRear.z));
        case DoorRR: return glm::translate(car, kHingeRear);
        case Hood: return glm::translate(car, kHingeHood);
        default: return glm::translate(car, kHingeTail);
        }
    }

    glm::mat4 WheelMatrix(int w) const
    {
        // TODO (cerinta 3): roata w (0 fata stanga, 1 fata dreapta, 2 spate stanga, 3 spate dreapta). Modelele rotilor
        // au axa pe X si fata jantei spre +X: pe stanga trebuie intoarse cu 180 de grade in jurul lui Y. Rotile din
        // fata se mai rotesc in jurul lui Y cu unghiul de bracare (-steer, in grade).
        const bool left = (w & 1) == 0, front = w < 2;
        const glm::vec3 p((left ? -1.0f : 1.0f) * kTrack, kWheelY, front ? kFrontAxle : kRearAxle);
        return glm::translate(CarMatrix(), p);
    }

    glm::mat4 SteeringMatrix() const
    {
        glm::mat4 m = glm::translate(CarMatrix(), kSteeringWheel);
        m = glm::rotate(m, glm::radians(-22.0f), glm::vec3(1, 0, 0));
        return glm::rotate(m, glm::radians(steer * 14.0f), glm::vec3(0, 0, 1));
    }

    // Toate piesele masinii, cu matricea si id-ul de picking: aceeasi lista pentru umbre, picking, desenare.
    struct Item {
        const Mesh* mesh;
        glm::mat4 model;
        std::uint32_t id;
    };

    std::vector<Item> CarItems() const
    {
        std::vector<Item> items;
        const glm::mat4 car = CarMatrix();
        items.push_back({&*body, car, kPickBody});
        for (int p = 0; p < kParts; ++p) items.push_back({&*parts[p], PartMatrix(p), kPickPart + static_cast<std::uint32_t>(p)});
        items.push_back({&*interior, car, kPickInterior});
        items.push_back({&*engineBay, car, kPickBody});
        items.push_back({&*steering, SteeringMatrix(), kPickInterior});
        if (cfg.rails) items.push_back({&*rails, car, kPickBody});
        for (int w = 0; w < 4; ++w) {
            const glm::mat4 m = WheelMatrix(w);
            items.push_back({&*tyre, m, kPickWheel + static_cast<std::uint32_t>(w)});
            // TODO (cerinta 3): janta aleasa in interfata (cfg.rim), nu mereu prima
            items.push_back({&*rims[0], m, kPickWheel + static_cast<std::uint32_t>(w)});
            items.push_back({&*brake, m, kPickWheel + static_cast<std::uint32_t>(w)});
        }
        return items;
    }

    // ---------------------------------------------------------------------------------------------
    // Interactiunea: click pe piese

    void TogglePart(int p)
    {
        open[p] = !open[p];
        if (p == Tailgate) audio.Play(sounds.tailgate, 0.6f, open[p] ? 1.0f : 0.9f);
        else if (open[p]) audio.Play(p == Hood ? sounds.click : sounds.doorOpen, 0.6f);
    }

    std::uint32_t PickAt(glm::vec2 mouse)
    {
        // TODO (cerinta 4): click pe piese. Raza din camera prin pixelul mouse-ului: ScreenRay(camera, AspectRatio(),
        // mouse, dimensiunea ferestrei (glfwGetWindowSize), origine, directie). Pentru fiecare piesa p, raza adusa in
        // spatiul piesei (inversa lui PartMatrix(p): punctul cu w = 1, directia cu w = 0) se intersecteaza cu cutia
        // partBounds[p] (metoda "slab": intervalele [t0, t1] pe x, y, z se intersecteaza). Piesa cu t minim =>
        // kPickPart + p. Optional: rotile (kPickWheel + w), cu o cutie de 0.22 x 0.72 x 0.72 m centrata in WheelMatrix(w).
        (void)mouse;
        return 0;
    }

    void HandleClicks()
    {
        const Input& in = GetInput();
        const bool down = in.IsMouseDown(GLFW_MOUSE_BUTTON_LEFT);
        const glm::vec2 m = in.MousePosition();
        if (down && !mouseWasDown) {
            dragging = !in.GuiWantsMouse();
            pressPos = m;
        }
        if (!down && mouseWasDown && dragging && glm::length(m - pressPos) < 6.0f) {
            const std::uint32_t id = PickAt(m);
            if (id >= kPickPart && id < kPickPart + kParts) {
                TogglePart(static_cast<int>(id - kPickPart));
            } else if (id >= kPickWheel && id < kPickWheel + 4) {
                cfg.rim = (cfg.rim + 1) % 3; // click pe roata: urmatorul model de janta
                audio.Play(sounds.click, 0.5f);
            }
        }
        if (!down) dragging = false;
        mouseWasDown = down;

        // piesa de sub mouse (evidentiata), cate un picking la doua cadre
        if (!down && !in.GuiWantsMouse() && (FrameCount() & 1) == 0) {
            const std::uint32_t id = PickAt(m);
            hovered = (id >= kPickPart && id < kPickPart + kParts) || (id >= kPickWheel && id < kPickWheel + 4)
                          ? static_cast<int>(id) : 0;
        } else if (in.GuiWantsMouse()) {
            hovered = 0;
        }
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_1)) TogglePart(DoorFL);
            if (in.WasKeyPressed(GLFW_KEY_2)) TogglePart(DoorFR);
            if (in.WasKeyPressed(GLFW_KEY_3)) TogglePart(DoorRL);
            if (in.WasKeyPressed(GLFW_KEY_4)) TogglePart(DoorRR);
            if (in.WasKeyPressed(GLFW_KEY_H)) TogglePart(Hood);
            if (in.WasKeyPressed(GLFW_KEY_T)) TogglePart(Tailgate);
            if (in.WasKeyPressed(GLFW_KEY_O)) OpenAll(!AnyOpen());
            if (in.WasKeyPressed(GLFW_KEY_L)) lights = !lights;
            if (in.WasKeyPressed(GLFW_KEY_E)) ToggleEngine();
            if (in.WasKeyPressed(GLFW_KEY_R)) autoRotate = !autoRotate;
            if (in.WasKeyPressed(GLFW_KEY_C)) SetView((view + 1) % 5);
            if (in.WasKeyPressed(GLFW_KEY_N)) cfg.scene = (cfg.scene + 1) % 3;
        }
        HandleClicks();
        UpdateCamera(dt);

        if (autoRotate && cfg.scene == 0) spin += dt * 0.18f;
        for (int p = 0; p < kParts; ++p) {
            const float speed = p == Tailgate ? 0.8f : (p == Hood ? 1.2f : 1.6f);
            const float before = openT[p];
            openT[p] = glm::clamp(openT[p] + (open[p] ? dt : -dt) * speed, 0.0f, 1.0f);
            if (before > 0.0f && openT[p] == 0.0f && p != Tailgate) // s-a inchis: bufnitura
                audio.Play(p == Hood ? sounds.hood : sounds.doorClose, 0.7f);
        }
        steer += (steerTarget - steer) * (1.0f - std::exp(-dt * 5.0f));

        // motorul: dupa demaraj, ralanti
        if (engineOn) {
            engineTimer += dt;
            audio.SetVolume(voices.engine, engineTimer > 1.0f ? 0.35f : 0.0f);
            audio.SetPitch(voices.engine, 1.0f + 0.04f * std::sin(static_cast<float>(Time()) * 3.0f));
        } else {
            audio.SetVolume(voices.engine, 0.0f);
        }
        audio.SetVolume(voices.hall, cfg.scene == 0 ? 0.25f : 0.0f);
        audio.SetVolume(voices.outside, cfg.scene == 0 ? 0.0f : 0.35f);

    }

    bool AnyOpen() const { return std::any_of(std::begin(open), std::end(open), [](bool b) { return b; }); }
    void OpenAll(bool o)
    {
        for (int p = 0; p < kParts; ++p)
            if (open[p] != o) TogglePart(p);
    }

    void ToggleEngine()
    {
        engineOn = !engineOn;
        engineTimer = 0.0f;
        if (engineOn) {
            audio.Play(sounds.start, 0.6f);
            lights = true;
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Scena

    Environment SceneEnvironment() const
    {
        Environment env;
        if (cfg.scene == 0) {
            // showroom: "soarele" e lumina principala din tavan (cu umbre), ambianta e alba si moale
            env.sunDirection = glm::normalize(glm::vec3(0.25f, 1.0f, 0.35f));
            env.sunColor = glm::vec3(0.75f, 0.74f, 0.72f);
            env.ambient = glm::vec3(0.42f, 0.42f, 0.44f);
            env.fogDensity = 0.0f;
        } else {
            env = DayNight(cfg.scene == 1 ? hours : 22.5f, 0.008f);
            if (cfg.scene == 2) env.ambient *= 1.6f;
        }
        return env;
    }

    LightSet SceneLights() const
    {
        LightSet set;
        if (cfg.scene == 0) {
            // 4 spoturi din tavan, indreptate spre masina
            for (int i = 0; i < 4; ++i) {
                const float a = glm::radians(45.0f + 90.0f * static_cast<float>(i));
                SpotLight s;
                s.position = glm::vec3(std::cos(a) * 6.0f, 5.8f, std::sin(a) * 5.0f);
                s.direction = glm::normalize(glm::vec3(0.0f, 0.8f, 0.0f) - s.position);
                s.innerDegrees = 14.0f;
                s.outerDegrees = 26.0f;
                s.range = 16.0f;
                s.color = glm::vec3(1.0f, 0.97f, 0.92f);
                s.intensity = 0.55f;
                set.spots.push_back(s);
            }
        } else {
            for (int i = 0; i < 2; ++i) { // stalpii de iluminat
                PointLight p;
                p.position = glm::vec3(i == 0 ? -7.0f : 7.0f, 4.8f, -4.0f);
                p.radius = 14.0f;
                p.color = glm::vec3(1.0f, 0.8f, 0.55f);
                p.intensity = cfg.scene == 2 ? 6.0f : 0.0f;
                set.points.push_back(p);
            }
        }
        if (lights) { // farurile (spot-uri) si stopurile
            const glm::mat4 car = CarMatrix();
            for (float s : {-1.0f, 1.0f}) {
                SpotLight h;
                h.position = glm::vec3(car * glm::vec4(s * 0.42f, 0.78f, -2.25f, 1.0f));
                h.direction = glm::normalize(glm::vec3(car * glm::vec4(s * 0.05f, -0.10f, -1.0f, 0.0f)));
                h.innerDegrees = 12.0f;
                h.outerDegrees = 24.0f;
                h.range = 30.0f;
                h.color = glm::vec3(1.0f, 0.95f, 0.85f);
                h.intensity = cfg.scene == 2 ? 2.2f : 0.6f;
                set.spots.push_back(h);
                PointLight r;
                r.position = glm::vec3(car * glm::vec4(s * 0.5f, 0.9f, 2.4f, 1.0f));
                r.radius = 3.0f;
                r.color = glm::vec3(1.0f, 0.05f, 0.03f);
                r.intensity = 1.5f;
                set.points.push_back(r);
            }
        }
        return set;
    }

    void SetupFrame(const glm::mat4& viewM, const glm::mat4& proj, const glm::vec3& eye)
    {
        frame->SetCamera(viewM, proj, eye);
        frame->SetEnvironment(SceneEnvironment());
        frame->SetLights(SceneLights());
        frame->SetTime(static_cast<float>(Time()));
        frame->SetClipPlane(glm::vec4(0.0f));
    }

    // Decorul (fara masina): showroom-ul sau exteriorul.
    void DrawSurroundings(bool withTop)
    {
        const Environment env = SceneEnvironment();
        if (cfg.scene == 0) {
            lit.Draw(*hall, glm::mat4(1.0f), Material{.texture = &hallTexture, .shininess = 16.0f, .specular = 0.1f});
            lit.Draw(*hallLights, glm::mat4(1.0f), Material{.color = glm::vec4(1.0f), .emissive = glm::vec3(0.6f), .unlit = true});
            lit.Draw(*hallFloor, glm::mat4(1.0f), Material{.texture = &floorTexture, .shininess = 90.0f, .specular = 0.6f});
            const glm::mat4 table = glm::rotate(glm::mat4(1.0f), spin, kUp);
            lit.Draw(*turntable, table, Material{.texture = &hallTexture, .shininess = 64.0f, .specular = 0.5f});
            lit.Draw(*turntableLed, table, Material{.color = glm::vec4(0.6f, 0.8f, 1.0f, 1.0f), .emissive = glm::vec3(1.2f, 1.6f, 2.2f), .unlit = true});
            if (withTop) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                lit.Draw(*turntableTop, table, Material{.color = glm::vec4(0.10f, 0.10f, 0.11f, 0.78f), .shininess = 120.0f, .specular = 0.9f});
                glDisable(GL_BLEND);
            }
        } else {
            lit.Draw(*plaza, glm::mat4(1.0f), Material{.texture = &plazaTexture, .shininess = 24.0f, .specular = 0.15f});
            const glm::vec3 treesPos[] = {{-11, 0, -9}, {-5, 0, -13}, {4, 0, -14}, {12, 0, -8}, {14, 0, 4}, {-14, 0, 5}, {-9, 0, 13}, {8, 0, 15}};
            for (std::size_t i = 0; i < std::size(treesPos); ++i) {
                const float sc = 1.0f + 0.25f * static_cast<float>(i % 3);
                lit.Draw(*tree, glm::scale(glm::translate(glm::mat4(1.0f), treesPos[i]), glm::vec3(sc)), Material{.texture = &treeTexture, .shininess = 8.0f, .specular = 0.05f});
            }
            for (float x : {-7.0f, 7.0f}) {
                lit.Draw(*lamp, glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.0f, -4.0f)), Material{.color = glm::vec4(0.2f, 0.21f, 0.23f, 1.0f), .shininess = 40.0f, .specular = 0.4f});
                lit.Draw(*lampHead, glm::translate(glm::mat4(1.0f), glm::vec3(x, 5.0f, -4.0f)),
                         Material{.color = glm::vec4(1.0f, 0.9f, 0.7f, 1.0f), .emissive = cfg.scene == 2 ? glm::vec3(2.5f, 2.0f, 1.3f) : glm::vec3(0.0f), .unlit = cfg.scene == 2});
            }
            sky.Draw(env, static_cast<float>(Time()), cfg.scene == 1 ? 0.45f : 0.3f);
        }
    }

    void SetCarUniforms(int pass)
    {
        carShader.Use();
        albedo.Bind(0);
        material.Bind(1);
        carShader.Set("uAlbedo", 0);
        carShader.Set("uMaterial", 1);
        // TODO (cerinta 2): culorile alese in interfata: vopseaua (cfg.paint), jantele (kRimColors[cfg.rimColor]),
        // etrierele (kCalipers[cfg.caliper]) si tapiteria (kTrims[cfg.trim]). Deocamdata: alb si gri.
        carShader.Set("uPaint", glm::vec3(0.9f));
        carShader.Set("uRimColor", glm::vec3(0.8f));
        carShader.Set("uCaliper", glm::vec3(0.35f));
        carShader.Set("uTrim", glm::vec3(0.6f));
        carShader.Set("uLights", lights ? 1.0f : 0.0f);
        carShader.Set("uPass", pass);
    }

    void DrawCar()
    {
        const std::vector<Item> items = CarItems();
        glDisable(GL_CULL_FACE); // fetele din spate (interiorul tablei) se vad prin usile deschise
        for (int pass = 0; pass < 2; ++pass) { // 0: piesele opace, 1: geamurile (transparente)
            SetCarUniforms(pass);
            if (pass == 1) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
            }
            for (const Item& it : items) {
                const bool hot = hovered != 0 && (it.id == static_cast<std::uint32_t>(hovered));
                carShader.Set("uHighlight", hot ? glm::vec3(0.05f, 0.07f, 0.10f) : glm::vec3(0.0f));
                carShader.Set("uModel", it.model);
                it.mesh->Draw();
            }
            if (pass == 1) {
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }
        }
        glActiveTexture(GL_TEXTURE0);
    }


    void OnRender() override
    {
        SetupFrame(camera.ViewMatrix(), camera.ProjectionMatrix(AspectRatio()), camera.Position());
        // TODO (cerintele comune): umbrele masinii din lumina principala (env.sunDirection; in showroom e lumina din
        // tavan): harta de adancime randata din directia luminii (toate piesele din CarItems()), apoi
        // frame->SetShadow(true, lightMatrix). Pe platou si pe podea umbra apare din frame.glsl (ShadowFactor).
        frame->Upload();

        const Environment env = SceneEnvironment();
        const glm::vec3 clear = cfg.scene == 0 ? glm::vec3(0.02f) : env.fogColor;
        glClearColor(clear.r, clear.g, clear.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        DrawSurroundings(true);
        DrawCar();
    }


    // ---------------------------------------------------------------------------------------------
    // Interfata

    bool SwatchRow(const char* id, const Swatch* list, int count, int& current, float size = 26.0f)
    {
        bool changed = false;
        for (int i = 0; i < count; ++i) {
            ImGui::PushID(i);
            const glm::vec3 c = list[i].color;
            if (i > 0) ImGui::SameLine();
            if (current == i) {
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 3.0f);
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1.0f, 0.8f, 0.2f, 1.0f));
            }
            if (ImGui::ColorButton(id, ImVec4(c.r, c.g, c.b, 1.0f), ImGuiColorEditFlags_NoTooltip, ImVec2(size, size))) {
                current = i;
                changed = true;
                audio.Play(sounds.click, 0.4f);
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", list[i].name);
            if (current == i) {
                ImGui::PopStyleColor();
                ImGui::PopStyleVar();
            }
            ImGui::PopID();
        }
        return changed;
    }

    void OnGui() override
    {
        const float W = static_cast<float>(Width());
        Hud("Proiect 19 - Configurator 3D", {"trageti: rotire   rotita / doua degete: zoom   click pe usi, capota, haion: deschide",
                                            "1-4 usile  H capota  T haionul  O toate  L lumini  E motor  C camera  R rotire  N scena"});

        const bool narrow = W < 900.0f;
        ImGui::SetNextWindowPos(ImVec2(W - 10.0f, 10.0f), ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(narrow ? 300.0f : 340.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowCollapsed(narrow, ImGuiCond_FirstUseEver);
        ImGui::Begin("Configurator");
        ImGui::PushFont(bigFont);
        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.35f, 1.0f), "%s EUR", Thousands(Price()).c_str());
        ImGui::PopFont();
        ImGui::SameLine();
        ImGui::TextDisabled("(pret estimativ)");

        ImGui::SeparatorText("Culoarea");
        int paintIndex = -1;
        for (int i = 0; i < static_cast<int>(kPaints.size()); ++i)
            if (glm::length(kPaints[static_cast<std::size_t>(i)].color - cfg.paint) < 1e-3f) paintIndex = i;
        int pi = paintIndex;
        if (SwatchRow("##v1", kPaints.data(), 5, pi)) cfg.paint = kPaints[static_cast<std::size_t>(pi)].color;
        int pj = paintIndex >= 5 ? paintIndex - 5 : -1;
        if (SwatchRow("##v2", kPaints.data() + 5, 5, pj)) cfg.paint = kPaints[static_cast<std::size_t>(pj + 5)].color;
        ImGui::SameLine();
        ImGui::ColorEdit3("##alta", &cfg.paint.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueWheel);
        ImGui::Text("%s", paintIndex >= 0 ? kPaints[static_cast<std::size_t>(paintIndex)].name : "culoare personalizata");
        for (int i = 0; i < 4; ++i) {
            if (i > 0) ImGui::SameLine();
            if (ImGui::RadioButton(kFinishes[i], cfg.finish == i)) { cfg.finish = i; audio.Play(sounds.click, 0.4f); }
        }
        ImGui::Combo("plafon", &cfg.roof, kRoofs, 3);

        ImGui::SeparatorText("Jantele (16 inch)");
        for (int i = 0; i < 3; ++i)
            if (ImGui::RadioButton(kRimNames[i], cfg.rim == i)) { cfg.rim = i; audio.Play(sounds.click, 0.4f); }
        ImGui::TextUnformatted("culoare:");
        ImGui::SameLine();
        SwatchRow("##j", kRimColors.data(), 4, cfg.rimColor, 22.0f);
        ImGui::TextUnformatted("etriere:");
        ImGui::SameLine();
        SwatchRow("##e", kCalipers.data(), 4, cfg.caliper, 22.0f);

        ImGui::SeparatorText("Interior si optiuni");
        ImGui::TextUnformatted("tapiterie:");
        ImGui::SameLine();
        SwatchRow("##t", kTrims.data(), 4, cfg.trim, 22.0f);
        ImGui::Checkbox("bare longitudinale pe plafon", &cfg.rails);

        ImGui::SeparatorText("Usi si lumini");
        for (int p = 0; p < kParts; ++p) {
            bool o = open[p];
            if (p % 2) ImGui::SameLine(170.0f);
            if (ImGui::Checkbox(kPartNames[p], &o)) TogglePart(p);
        }
        if (ImGui::Button(AnyOpen() ? "Inchide tot" : "Deschide tot")) OpenAll(!AnyOpen());
        ImGui::SameLine();
        ImGui::Checkbox("faruri", &lights);
        ImGui::SameLine();
        if (ImGui::Button(engineOn ? "Opreste motorul" : "Porneste motorul")) ToggleEngine();
        ImGui::SliderFloat("bracare roti", &steerTarget, -35.0f, 35.0f, "%.0f grade");

        ImGui::SeparatorText("Scena si camera");
        ImGui::Combo("scena", &cfg.scene, kScenes, 3);
        if (cfg.scene == 1) ImGui::SliderFloat("ora", &hours, 6.5f, 19.5f, "%.1f");
        if (cfg.scene == 0) ImGui::Checkbox("platoul se roteste", &autoRotate);
        const char* views[] = {"Fata", "Spate", "Profil", "Sus", "Interior"};
        for (int i = 0; i < 5; ++i) {
            if (i > 0) ImGui::SameLine();
            if (ImGui::Button(views[i])) SetView(i);
        }

        audio.Gui();
        ImGui::End();

        if (hovered >= static_cast<int>(kPickPart) && hovered < static_cast<int>(kPickPart + kParts)) {
            ImGui::BeginTooltip();
            const int p = hovered - static_cast<int>(kPickPart);
            ImGui::Text("%s: click pentru %s", kPartNames[p], open[p] ? "inchidere" : "deschidere");
            ImGui::EndTooltip();
        } else if (hovered >= static_cast<int>(kPickWheel)) {
            ImGui::BeginTooltip();
            ImGui::Text("janta: %s (click: urmatorul model)", kRimNames[cfg.rim]);
            ImGui::EndTooltip();
        }
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    Camera camera;
    ImFont* bigFont = nullptr;

    gl::Shader carShader;
    gl::Texture2D albedo, material, hallTexture, floorTexture, plazaTexture, treeTexture;
    std::optional<Mesh> body, interior, engineBay, steering, tyre, brake, rails;
    std::optional<Mesh> parts[kParts], rims[3];
    std::optional<Mesh> hall, hallLights, hallFloor, turntable, turntableTop, turntableLed, plaza, tree, lamp, lampHead;
    struct Box {
        glm::vec3 lo, hi;
    } partBounds[kParts];

    CarConfig cfg;
    bool open[kParts] = {};
    float openT[kParts] = {};
    float spin = glm::radians(-30.0f);
    bool autoRotate = false;
    bool lights = false, engineOn = false;
    float engineTimer = 0.0f;
    float steer = 0.0f, steerTarget = 0.0f;
    float hours = 15.5f;

    int view = 0;
    bool interiorView = false;
    float yaw = 0.0f, pitch = 0.0f, distance = 6.0f, targetYaw = 0.0f, targetPitch = 0.0f, targetDistance = 6.0f;
    float lookYaw = 0.0f, lookPitch = 0.0f;
    bool mouseWasDown = false, dragging = false;
    glm::vec2 pressPos{0.0f};
    int hovered = 0;

    struct {
        int doorOpen = -1, doorClose = -1, hood = -1, tailgate = -1, click = -1, start = -1, engine = -1, hall = -1,
            outside = -1, photo = -1, paint = -1;
    } sounds;
    struct {
        int hall = -1, outside = -1, engine = -1;
    } voices;
};

int main()
{
    ConfiguratorApp app;
    return app.Run();
}
