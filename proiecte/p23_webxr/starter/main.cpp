// Proiect 23 - Tur virtual WebXR: Biserica Neagra (cod de baza)
//
// Interiorul Bisericii Negre din Brasov (simplificat): hala gotica cu trei nave, stalpi octogonali, bolti in cruce,
// galeriile cu covoarele anatoliene, orga de pe galeria de vest, bancile, amvonul, cristelnita si corul cu altarul.
// Gata: modelele, luminile (soarele prin ferestre, candelabrele), cerul, legatura cu WebXR (WebXR.h: sesiunea,
// framebuffer-ul castii, pozele ochilor si ale controlerelor), desenarea unei liste de vederi (RenderViews),
// previzualizarea stereo (?stereo=1), apucarea obiectelor pe desktop (E), punctele de interes (click pe marcaj:
// panoul cu text), interfata si sunetul.
// De facut: mersul cu coliziuni (cerinta 1, Obstacles), arcul de teleportare (cerinta 2, ComputeArc), imaginea
// pentru fiecare ochi in casca (cerinta 3, XrFrame), teleportarea si rotirea in VR (cerinta 4, UpdateHand), umbrele
// (cerintele comune).
// Parametri URL: ui=0 (fara interfata), poz=0..3 (pozitia de pornire), ora=7..21, stereo=1, vr=1.

#include <proiect/Common.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "WebXR.h"

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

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

// Dimensiunile bisericii (aceleasi ca in make_assets.py). X = latimea (+X = sud), Z: altarul spre -Z (est).
constexpr float kHallX = 15.0f, kHallZ0 = -24.0f, kHallZ1 = 24.0f;
constexpr float kChoirX = 6.5f, kChoirZ1 = -42.0f;
constexpr float kPillarX = 5.5f;
constexpr std::array<float, 5> kPillarZ = {16.0f, 8.0f, 0.0f, -8.0f, -16.0f};
constexpr float kEye = 1.65f;     // inaltimea ochilor pe desktop
constexpr float kBody = 0.3f;     // raza "corpului" pentru coliziuni
constexpr float kGravity = 9.81f;
const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

struct Placement {
    std::string kind;
    glm::vec3 position;
    float rotation;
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
        in >> p.kind >> p.position.x >> p.position.y >> p.position.z >> p.rotation;
        if (in) out.push_back(p);
    }
    return out;
}

glm::mat4 Place(const glm::vec3& pos, float rotationDegrees, float scale = 1.0f)
{
    return glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), pos), glm::radians(rotationDegrees), kUp), glm::vec3(scale));
}

// ---------------------------------------------------------------------------------------------
// Coliziuni: podeaua (hala + cor + absida) si obstacolele (cercuri si dreptunghiuri in planul XZ)

struct Circle {
    glm::vec2 center;
    float radius;
};
struct Rect {
    glm::vec2 center, half;
};

bool InsideFloor(glm::vec2 p, float margin)
{
    const float wall = 0.45f + margin; // semistalpii de pe ziduri
    if (std::abs(p.x) <= kHallX - wall && p.y >= kHallZ0 + margin && p.y <= kHallZ1 - margin) return true;
    if (std::abs(p.x) <= kChoirX - wall && p.y <= kHallZ0 + margin + 0.5f && p.y >= kChoirZ1) return true;
    // absida: semicerc din 5 laturi, raza interioara CHOIR_X * cos(18 grade)
    return p.y < kChoirZ1 + 0.01f && glm::length(p - glm::vec2(0.0f, kChoirZ1)) <= kChoirX * 0.951f - wall;
}

struct Obstacles {
    std::vector<Circle> circles;
    std::vector<Rect> rects;

    // Impinge punctul p (cu raza r) afara din obstacole.
    glm::vec2 PushOut(glm::vec2 p, float r) const
    {
        // TODO (cerinta 1): pentru fiecare cerc: daca distanta de la p la centru e mai mica decat raza + r, mutati p pe
        // directia centru -> p, la distanta raza + r. Pentru fiecare dreptunghi: punctul cel mai apropiat de p din
        // dreptunghi este clamp(p, centru - half, centru + half); daca e mai aproape de r, impingeti p la distanta r.
        (void)r;
        return p;
    }

    bool Blocked(glm::vec2 p, float r) const
    {
        for (const Circle& c : circles)
            if (glm::length(p - c.center) < c.radius + r) return true;
        for (const Rect& b : rects)
            if (glm::length(p - glm::clamp(p, b.center - b.half, b.center + b.half)) < r) return true;
        return false;
    }

    // Deplasarea de la 'from' spre 'to': aluneca de-a lungul zidurilor si al obstacolelor.
    glm::vec2 Move(glm::vec2 from, glm::vec2 to) const
    {
        // TODO (cerinta 1): punctul 'to' scos din obstacole (PushOut cu kBody) e bun daca e pe podea
        // (InsideFloor(t, kBody)). Altfel incercati doar deplasarea pe X ({to.x, from.y}), apoi doar pe Z
        // ({from.x, to.y}): asa utilizatorul aluneca de-a lungul zidului in loc sa se opreasca. Daca nici una nu merge,
        // ramane in 'from'.
        (void)from;
        return to;
    }

    bool Walkable(glm::vec2 p) const { return InsideFloor(p, kBody) && !Blocked(p, kBody + 0.1f); }
};

// ---------------------------------------------------------------------------------------------
// Obiectele care se pot apuca

struct Grabbable {
    int kind = 0;               // 0 = carte, 1 = sfesnic
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 velocity{0.0f};
    glm::vec3 spin{0.0f};       // viteza unghiulara (rad/s), cand e aruncat
    int holder = -1;            // -1 liber, 0/1 mana stanga/dreapta (VR), 2 desktop
    glm::mat4 offset{1.0f};     // pozitia fata de mana care il tine
    bool resting = true;
    glm::mat4 Model() const { return glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(rotation); }
};

struct Poi {
    glm::vec3 position;
    std::string title;
    gl::Texture2D texture;
    float open = 0.0f;   // 0..1, animatia panoului
    bool shown = false;
    bool pinned = false; // deschis cu tragaciul / click: ramane deschis pana la departare
};

struct TeleportArc {
    std::vector<glm::vec3> points;
    bool valid = false;
    glm::vec3 target{0.0f};
};

// Rezultatul unei teleportari pe desktop: un "fade" scurt la negru.
struct Fade {
    float t = 0.0f;
    bool active = false;
};

} // namespace

class ChurchApp : public Application {
public:
    ChurchApp() : Application({.title = "Proiect 23 - Tur virtual WebXR: Biserica Neagra"}) {}

private:
    // ---------------------------------------------------------------------------------------------
    // Initializare

    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(23, 256);
        glGenVertexArrays(1, &emptyVao);
        addShader = LoadShader(paths::Lab("shaders/quad.vert"), paths::Lab("shaders/add.frag"));

        atlas = LoadTexture(Asset("atlas.png"));
        plaster = LoadTexture(Asset("tencuiala.png"));
        stone = LoadTexture(Asset("piatra.png"));
        floorTex = LoadTexture(Asset("podea.png"));
        glassTex = LoadTexture(Asset("vitraliu.png"));
        carpetTex = LoadTexture(Asset("covoare.png"));
        auto load = [](const char* name) { return Mesh(LoadObj(Asset(name))); };
        floorMesh.emplace(load("podea.obj"));
        walls.emplace(load("pereti.obj"));
        vault.emplace(load("bolta.obj"));
        pillars.emplace(load("stalpi.obj"));
        glass.emplace(load("ferestre.obj"));
        galleries.emplace(load("galerii.obj"));
        carpets.emplace(load("covoare.obj"));
        organ.emplace(load("orga.obj"));
        pew.emplace(load("banca.obj"));
        pulpit.emplace(load("amvon.obj"));
        font.emplace(load("cristelnita.obj"));
        altar.emplace(load("altar.obj"));
        chandelier.emplace(load("candelabru.obj"));
        book.emplace(load("carte.obj"));
        candlestick.emplace(load("sfesnic.obj"));
        panel.emplace(geometry::Quad());
        marker.emplace(geometry::Sphere(0.12f, 16, 10));
        dot.emplace(geometry::Box(0.05f, 0.05f, 0.05f));
        ring.emplace(shapes::Torus(0.35f, 0.03f, 32, 8));
        controller.emplace(shapes::Transformed(shapes::Cylinder(0.022f, 0.14f, 12),
                                               glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1, 0, 0))));
        beam.emplace(geometry::Box(0.006f, 0.006f, 1.0f));

        BuildScene();
        LoadPois();

        audio.Init();
        sounds.organ = audio.Load(Asset("sunete/orga.wav"));
        sounds.ambience = audio.Load(Asset("sunete/interior.wav"));
        sounds.step = audio.Load(Asset("sunete/pas.wav"));
        sounds.bell = audio.Load(Asset("sunete/clopot.wav"));
        sounds.teleport = audio.Load(Asset("sunete/teleport.wav"));
        sounds.grab = audio.Load(Asset("sunete/apuca.wav"));
        sounds.drop = audio.Load(Asset("sunete/lasa.wav"));
        sounds.chime = audio.Load(Asset("sunete/punct.wav"));
        audio.Play(sounds.ambience, 0.5f, 1.0f, true);

        showGui = JsQueryInt("ui", 1) != 0;
        hours = static_cast<float>(std::clamp(JsQueryInt("ora", 15), 7, 21));
        stereo = JsQueryInt("stereo", 0) != 0;
        StartPosition(JsQueryInt("poz", 0));
        camera.fovDegrees = 60.0f;
        camera.nearPlane = 0.05f;
        camera.farPlane = 300.0f;
        controllerDesk.moveSpeed = 2.2f;
        controllerDesk.fastMultiplier = 2.5f;

        xr::Init([this](const xr::Frame& f) { XrFrame(f); });
        xr::ShowButton(showGui);
        if (JsQueryInt("vr", 0) != 0) xr::RequestSession();
    }

    void BuildScene()
    {
        // obstacolele: stalpii, semistalpii, coloanele galeriilor, scarile
        for (float z : kPillarZ)
            for (float x : {-kPillarX, kPillarX}) obstacles.circles.push_back({{x, z}, 1.0f});
        for (int k = -22; k <= 22; k += 4)
            for (float x : {-11.5f, 11.5f}) obstacles.circles.push_back({{x, static_cast<float>(k)}, 0.25f});
        for (int x = -10; x <= 10; x += 4) obstacles.circles.push_back({{static_cast<float>(x), 19.0f}, 0.25f});
        for (float x : {-13.2f, 13.2f}) obstacles.rects.push_back({{x, 20.5f}, {0.8f, 2.8f}});

        std::vector<glm::mat4> pews, lamps;
        for (const Placement& p : LoadPlacements(Asset("plasare.txt"))) {
            const glm::mat4 m = Place(p.position, p.rotation);
            if (p.kind == "banca") {
                pews.push_back(m);
                pewSpots.push_back({p.position.x, p.position.z});
                obstacles.rects.push_back({{p.position.x, p.position.z - 0.1f}, {2.0f, 0.38f}});
            } else if (p.kind == "candelabru") {
                lamps.push_back(m);
                chandeliers.push_back(p.position + glm::vec3(0.0f, -3.3f, 0.0f));
            } else if (p.kind == "amvon") {
                pulpitModel = m;
                obstacles.circles.push_back({{p.position.x, p.position.z}, 1.0f});
                obstacles.rects.push_back({{p.position.x + 0.9f, p.position.z - 2.0f}, {0.45f, 1.1f}});
            } else if (p.kind == "cristelnita") {
                fontModel = m;
                fontPos = p.position;
                obstacles.circles.push_back({{p.position.x, p.position.z}, 0.65f});
            } else if (p.kind == "altar") {
                altarModel = m;
                altarPos = p.position;
                obstacles.rects.push_back({{p.position.x, p.position.z}, {2.0f, 1.2f}});
            } else if (p.kind == "carte" || p.kind == "sfesnic") {
                Grabbable g;
                g.kind = p.kind == "carte" ? 0 : 1;
                g.position = p.position;
                g.rotation = glm::angleAxis(glm::radians(p.rotation), kUp);
                items.push_back(g);
            }
        }
        pewInstances.Attach(*pew);
        pewInstances.Set(pews);
        lampInstances.Attach(*chandelier);
        lampInstances.Set(lamps);
        dotInstances.Attach(*dot);
    }

    void LoadPois()
    {
        std::ifstream file(Asset("puncte.txt"));
        std::string line;
        int k = 0;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream in(line);
            Poi p;
            in >> p.position.x >> p.position.y >> p.position.z;
            std::getline(in, p.title);
            if (!p.title.empty() && p.title[0] == ' ') p.title.erase(0, 1);
            p.texture = LoadTexture(Asset("panou_" + std::to_string(k++) + ".png"));
            pois.push_back(std::move(p));
        }
    }

    void StartPosition(int index)
    {
        struct Start {
            glm::vec3 eye, target;
        };
        const std::array<Start, 4> starts = {{{{0.6f, kEye, 16.6f}, {-0.6f, 2.6f, 11.0f}},      // nava, spre cristelnita
                                              {{0.0f, kEye, -27.0f}, {0.0f, 3.5f, -44.0f}},     // corul
                                              {{0.0f, kEye, 2.0f}, {0.0f, 9.0f, 20.0f}},        // spre orga
                                              {{-8.0f, kEye, 12.0f}, {-10.5f, 6.5f, 0.0f}}}};    // nava de nord, covoarele
        const Start& s = starts[static_cast<std::size_t>(std::clamp(index, 0, 3))];
        camera.SetPosition(s.eye);
        camera.LookAt(s.target);
        rig = glm::translate(glm::mat4(1.0f), glm::vec3(s.eye.x, 0.0f, s.eye.z)) *
              glm::rotate(glm::mat4(1.0f), std::atan2(-(s.target - s.eye).x, -(s.target - s.eye).z), kUp);
    }

    // ---------------------------------------------------------------------------------------------
    // Actualizare (desktop)

    void OnUpdate(float dt) override
    {
        if (xr::Active()) return; // in VR cadrele vin de la casca (XrFrame)
        const Input& in = GetInput();
        time += dt;
        if (in.WasKeyPressed(GLFW_KEY_H)) {
            showGui = !showGui;
            xr::ShowButton(showGui);
        }
        if (in.WasKeyPressed(GLFW_KEY_O)) ToggleOrgan();
        if (in.WasKeyPressed(GLFW_KEY_M)) audio.SetMuted(!audio.Muted());
        if (in.WasKeyPressed(GLFW_KEY_V)) xr::RequestSession();

        // mersul: CameraController misca libera camera, apoi o tinem la inaltimea ochilor, in biserica
        const glm::vec3 before = camera.Position();
        controllerDesk.Update(in, dt);
        glm::vec3 eye = camera.Position();
        const glm::vec2 moved = obstacles.Move({before.x, before.z}, {eye.x, eye.z});
        camera.SetPosition({moved.x, kEye, moved.y});
        walked += glm::length(moved - glm::vec2(before.x, before.z));
        if (walked > 0.8f) {
            walked = 0.0f;
            audio.Play(sounds.step, 0.35f, 0.9f + 0.2f * Hash(time));
        }

        // teleportarea: spatiu tinut apasat = arcul, eliberat = salt
        aiming = in.IsKeyDown(GLFW_KEY_SPACE);
        if (aiming) {
            arc = ComputeArc(camera.Position() - kUp * 0.3f, camera.Forward());
        } else if (arc.valid && !arc.points.empty()) {
            TeleportDesktop(arc.target);
            arc = {};
        } else {
            arc = {};
        }
        if (fade.active) {
            fade.t += dt;
            if (fade.t > 0.35f) fade.active = false;
        }

        // apucarea cu E: obiectul din fata camerei
        if (in.WasKeyPressed(GLFW_KEY_E)) {
            const int held = HeldBy(2);
            if (held >= 0) {
                Release(items[static_cast<std::size_t>(held)], camera.Forward() * 1.5f);
            } else {
                const int pick = PickItem(camera.Position(), camera.Forward(), 3.0f, 0.3f);
                if (pick >= 0) Grab(items[static_cast<std::size_t>(pick)], 2, glm::mat4(1.0f));
            }
        }
        // click stanga pe un marcaj: panoul ramane deschis
        if (in.WasMousePressed(GLFW_MOUSE_BUTTON_LEFT) && !ImGui::GetIO().WantCaptureMouse) {
            glm::vec3 o, d;
            ScreenRay(camera, AspectRatio(), in.MousePosition(), glm::vec2(Width(), Height()), o, d);
            TogglePoiByRay(o, d);
        }
        const int held = HeldBy(2);
        if (held >= 0) {
            Grabbable& g = items[static_cast<std::size_t>(held)];
            const glm::vec3 target = camera.Position() + camera.Forward() * 0.65f - camera.Up() * 0.2f;
            g.position = glm::mix(g.position, target, 1.0f - std::exp(-dt * 18.0f));
            g.rotation = glm::slerp(g.rotation, glm::angleAxis(glm::radians(-camera.Yaw() - 90.0f), kUp), 1.0f - std::exp(-dt * 10.0f));
        }

        UpdateWorld(dt, camera.Position(), camera.Forward());
        audio.SetListener(camera);
    }

    // Logica comuna desktop / VR: obiectele, punctele de interes, clopotul.
    void UpdateWorld(float dt, const glm::vec3& eye, const glm::vec3& forward)
    {
        for (Grabbable& g : items) UpdateItem(g, dt);
        for (std::size_t i = 0; i < pois.size(); ++i) {
            Poi& p = pois[i];
            const glm::vec3 to = p.position - eye;
            // Extindere: panoul se deschide singur cand privitorul se apropie (< 5 m) si se uita spre marcaj; in schelet
            // se deschide doar cu click pe marcaj (TogglePoiByRay) si se inchide la departare.
            if (p.pinned && glm::length(glm::vec2(to.x, to.z)) > 9.0f) p.pinned = false;
            bool want = p.pinned;
            if (want && !p.shown) {
                audio.Play3D(sounds.chime, p.position, 0.5f, 1.0f, false, 6.0f);
                if (i == 0 && !organPlaying) ToggleOrgan(); // orga porneste la primul panou al ei
            }
            p.shown = want;
            p.open = glm::clamp(p.open + (p.shown ? dt : -dt) * 3.0f, 0.0f, 1.0f);
        }
        bellTimer -= dt;
        if (bellTimer <= 0.0f) {
            bellTimer = 75.0f;
            audio.Play3D(sounds.bell, {0.0f, 40.0f, 30.0f}, 0.35f, 1.0f, false, 30.0f);
        }
    }

    void ToggleOrgan()
    {
        if (organPlaying) {
            audio.Stop(organVoice);
            organPlaying = false;
        } else {
            organVoice = audio.Play3D(sounds.organ, {0.0f, 11.0f, 22.0f}, 0.9f, 1.0f, true, 25.0f);
            organPlaying = true;
        }
    }

    void TeleportDesktop(const glm::vec3& target)
    {
        camera.SetPosition({target.x, kEye, target.z});
        fade = {0.0f, true};
        audio.Play(sounds.teleport, 0.5f);
    }

    // Arcul de teleportare: aruncare oblica (parabola) din 'origin' pe directia 'dir', pana loveste podeaua.
    TeleportArc ComputeArc(const glm::vec3& origin, const glm::vec3& dir) const
    {
        TeleportArc a;
        // TODO (cerinta 2): aruncarea oblica, pas cu pas (step = 0,025 s, cel mult 160 de pasi): p += v * step,
        // v.y -= kGravity * step, pornind cu v = dir * 9 m/s. Adaugati fiecare punct in a.points.
        //  - daca punctul urca peste 13,5 m (bolta) sau iese din biserica (!InsideFloor(xz, 0)), arcul e invalid
        //  - cand coboara sub podea (y <= 0): tinta = intersectia segmentului cu y = 0 (interpolare liniara),
        //    a.valid = obstacles.Walkable(tinta.xz)
        (void)origin;
        (void)dir;
        return a;
    }

    // ---------------------------------------------------------------------------------------------
    // Obiectele: apucare, eliberare (aruncare), cadere pe banci / altar / podea

    int HeldBy(int holder) const
    {
        for (std::size_t i = 0; i < items.size(); ++i)
            if (items[i].holder == holder) return static_cast<int>(i);
        return -1;
    }

    int PickItem(const glm::vec3& o, const glm::vec3& d, float maxDistance, float radius) const
    {
        int best = -1;
        float bestT = maxDistance;
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (items[i].holder >= 0) continue;
            const glm::vec3 c = items[i].position + glm::vec3(0.0f, 0.1f, 0.0f);
            const float t = glm::dot(c - o, d);
            if (t < 0.0f || t > bestT) continue;
            if (glm::length(o + d * t - c) < radius) {
                bestT = t;
                best = static_cast<int>(i);
            }
        }
        return best;
    }

    void Grab(Grabbable& g, int holder, const glm::mat4& handWorld)
    {
        g.holder = holder;
        g.offset = glm::inverse(handWorld) * g.Model();
        g.resting = false;
        g.velocity = g.spin = glm::vec3(0.0f);
        audio.Play3D(sounds.grab, g.position, 0.6f, 1.0f, false, 3.0f);
    }

    void Release(Grabbable& g, const glm::vec3& velocity, const glm::vec3& spin = glm::vec3(0.0f))
    {
        g.holder = -1;
        g.velocity = velocity;
        g.spin = spin;
        g.resting = false;
    }

    // Inaltimea suprafetei de sub punctul (x, z): pupitrele si sezuturile bancilor, altarul, podeaua.
    float SupportAt(float x, float z) const
    {
        for (const glm::vec2& p : pewSpots) {
            if (std::abs(x - p.x) > 2.0f) continue;
            const float dz = z - p.y;
            if (dz > -0.55f && dz < -0.46f) return 0.8f;
            if (dz > -0.21f && dz < 0.21f) return 0.48f;
        }
        if (std::abs(x - altarPos.x) < 1.6f && std::abs(z - altarPos.z) < 0.75f) return 1.36f;
        return 0.0f;
    }

    void UpdateItem(Grabbable& g, float dt)
    {
        if (g.holder >= 0 || g.resting) return;
        g.velocity.y -= kGravity * dt;
        g.position += g.velocity * dt;
        if (glm::length(g.spin) > 1e-3f) g.rotation = glm::normalize(glm::angleAxis(glm::length(g.spin) * dt, glm::normalize(g.spin)) * g.rotation);
        const glm::vec2 inside = obstacles.Move({g.position.x, g.position.z}, {g.position.x, g.position.z});
        if (!InsideFloor({g.position.x, g.position.z}, 0.1f)) { // a lovit un zid
            g.position.x = inside.x;
            g.position.z = inside.y;
            g.velocity.x *= -0.3f;
            g.velocity.z *= -0.3f;
        }
        const float support = SupportAt(g.position.x, g.position.z);
        if (g.position.y <= support) {
            g.position.y = support;
            if (std::abs(g.velocity.y) > 1.2f) { // mai sare o data
                g.velocity *= glm::vec3(0.5f, -0.3f, 0.5f);
                g.spin *= 0.5f;
                audio.Play3D(sounds.drop, g.position, 0.5f, 1.1f, false, 4.0f);
            } else {
                g.velocity = g.spin = glm::vec3(0.0f);
                g.resting = true;
                // asezat: pastram doar rotatia in jurul verticalei
                const glm::vec3 f = g.rotation * glm::vec3(0.0f, 0.0f, 1.0f);
                g.rotation = glm::angleAxis(std::atan2(f.x, f.z), kUp);
                audio.Play3D(sounds.drop, g.position, 0.4f, 1.0f, false, 4.0f);
            }
        }
    }

    // Raza (click sau tragaciul) prin marcajul unui punct de interes: panoul ramane deschis / se inchide.
    bool TogglePoiByRay(const glm::vec3& o, const glm::vec3& d)
    {
        for (Poi& p : pois) {
            const float t = glm::dot(p.position - o, d);
            if (t > 0.0f && t < 25.0f && glm::length(o + d * t - p.position) < 0.35f) {
                p.pinned = !p.shown || !p.pinned;
                p.shown = p.pinned;
                if (p.shown) audio.Play3D(sounds.chime, p.position, 0.5f, 1.0f, false, 6.0f);
                return true;
            }
        }
        return false;
    }

    // ---------------------------------------------------------------------------------------------
    // VR: un cadru al sesiunii WebXR

    void XrFrame(const xr::Frame& f)
    {
        const float dt = lastXrTime > 0.0 ? static_cast<float>(std::min((f.time - lastXrTime) / 1000.0, 0.1)) : 0.016f;
        lastXrTime = f.time;
        time += dt;

        // capul si mainile, in coordonatele bisericii (rig * poza din spatiul de referinta)
        const glm::mat4 head = rig * f.head;
        const glm::vec3 headPos(head[3]);
        const glm::vec3 headForward = -glm::normalize(glm::vec3(head[2]));
        for (int m = 0; m < 2; ++m) UpdateHand(m, f.hands[m], dt, headPos);

        UpdateWorld(dt, headPos, headForward);
        Camera listener;
        listener.SetPosition(headPos);
        listener.LookAt(headPos + headForward);
        audio.SetListener(listener);

        std::vector<RenderView> views;
        // TODO (cerinta 3): cate o vedere pentru fiecare ochi (f.viewCount). Matricea de vedere din WebXR duce din
        // spatiul de referinta in ochi; biserica e legata de spatiul de referinta prin 'rig', deci vederea in lume este
        // f.views[i].view * inverse(rig). Pozitia ochiului = translatia inversei vederii; proiectia si viewport-ul vin
        // din f.views[i].
        RenderViews(views, f.framebuffer, f.width, f.height);
    }

    void UpdateHand(int m, const xr::Hand& h, float dt, const glm::vec3& headPos)
    {
        HandState& s = hands[static_cast<std::size_t>(m)];
        s.active = h.active;
        if (!h.active) return;
        s.aim = rig * h.aim;
        s.grip = rig * h.grip;
        const glm::vec3 gripPos(s.grip[3]);
        const glm::vec3 velocity = dt > 0.0f ? (gripPos - s.lastGrip) / dt : glm::vec3(0.0f);
        s.velocity = glm::mix(s.velocity, velocity, 0.5f);
        s.lastGrip = gripPos;
        const glm::vec3 origin(s.aim[3]);
        const glm::vec3 dir = -glm::normalize(glm::vec3(s.aim[2]));

        // joystick inainte: arcul; eliberat: teleportarea (capul ajunge deasupra tintei)
        if (h.stick.y < -0.6f) {
            s.aiming = true;
            s.arc = ComputeArc(origin, dir);
        } else if (s.aiming && std::abs(h.stick.y) < 0.3f) {
            s.aiming = false;
            if (s.arc.valid) {
                // TODO (cerinta 4): teleportarea in VR: mutati 'rig' (inmultire la stanga cu o translatie pe orizontala)
                // astfel incat capul (headPos) sa ajunga deasupra tintei s.arc.target.
                (void)headPos;
                audio.Play(sounds.teleport, 0.5f);
            }
            s.arc = {};
        }
        // joystick stanga/dreapta: rotire in trepte, in jurul capului
        if (std::abs(h.stick.x) > 0.7f && !s.turned) {
            s.turned = true;
            // TODO (cerinta 4): rotirea in trepte de 30 de grade (stick.x > 0 = spre dreapta) in jurul capului, nu al
            // originii spatiului de referinta: translatie(cap) * rotatie * translatie(-cap) * rig.
        } else if (std::abs(h.stick.x) < 0.3f) {
            s.turned = false;
        }
        // tragaciul: panoul punctului de interes tintit / orga
        const bool trigger = h.trigger > 0.7f;
        if (trigger && !s.trigger) {
            if (!TogglePoiByRay(origin, dir) && glm::dot(glm::normalize(glm::vec3(0.0f, 9.0f, 21.0f) - origin), dir) > 0.97f) ToggleOrgan();
        }
        s.trigger = trigger;
        if (h.buttonA && !s.buttonA) ToggleOrgan();
        s.buttonA = h.buttonA;

        // Extindere: prinderea (squeeze) si aruncarea obiectelor cu controlerul.
    }

    // ---------------------------------------------------------------------------------------------
    // Desenare

    struct RenderView {
        glm::mat4 view, projection;
        glm::vec3 eye;
        glm::ivec4 viewport;
    };

    Environment SceneEnvironment() const
    {
        Environment env = DayNight(hours);
        // soarele: azimutul de la sud-est (dimineata) la sud-vest (dupa-amiaza); +X = sud, +Z = vest
        const float azimuth = glm::radians((hours - 12.0f) * 15.0f);
        const float elevation = glm::radians(std::max(48.0f * std::sin(glm::pi<float>() * (hours - 6.0f) / 12.0f), 4.0f));
        env.sunDirection = glm::normalize(glm::vec3(std::cos(elevation) * std::cos(azimuth), std::sin(elevation),
                                                    std::cos(elevation) * std::sin(azimuth)));
        const float day = glm::clamp(std::sin(elevation) * 3.0f, 0.0f, 1.0f);
        env.sunColor = glm::vec3(1.9f, 1.65f, 1.25f) * day;
        env.ambient = glm::mix(glm::vec3(0.09f, 0.08f, 0.09f), glm::vec3(0.30f, 0.27f, 0.23f), day);
        env.fogColor = env.ambient * 1.2f;
        env.fogDensity = 0.004f;
        return env;
    }

    LightSet SceneLights(float day) const
    {
        LightSet set;
        const float candles = glm::mix(2.6f, 0.9f, day);
        for (std::size_t i = 0; i < chandeliers.size(); ++i) {
            const float flicker = 0.92f + 0.08f * std::sin(time * 9.0f + static_cast<float>(i) * 1.7f) * std::sin(time * 5.3f + static_cast<float>(i));
            set.points.push_back({chandeliers[i], 16.0f, glm::vec3(1.0f, 0.72f, 0.42f), candles * flicker});
        }
        for (const Grabbable& g : items)
            if (g.kind == 1) set.points.push_back({g.position + glm::vec3(0.0f, 0.68f, 0.0f), 4.0f, glm::vec3(1.0f, 0.7f, 0.4f), 0.6f});
        set.spots.push_back({{0.0f, 12.0f, -36.0f}, 20.0f, glm::normalize(glm::vec3(0.0f, 3.0f, -45.0f) - glm::vec3(0.0f, 12.0f, -36.0f)),
                             14.0f, 26.0f, glm::vec3(1.0f, 0.9f, 0.75f), 0.9f});
        set.spots.push_back({{0.0f, 7.0f, 6.0f}, 25.0f, glm::normalize(glm::vec3(0.0f, 12.0f, 22.0f) - glm::vec3(0.0f, 7.0f, 6.0f)),
                             16.0f, 28.0f, glm::vec3(1.0f, 0.85f, 0.65f), 1.4f});
        return set;
    }


    // Toata scena pentru o vedere (desktop, un ochi din VR sau din previzualizarea stereo).
    void DrawScene(const RenderView& v, const Environment& env)
    {
        frame->SetCamera(v.view, v.projection, v.eye);
        frame->Upload();
        glViewport(v.viewport.x, v.viewport.y, v.viewport.z, v.viewport.w);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);

        lit.Draw(*floorMesh, glm::mat4(1.0f), Material{.texture = &floorTex, .shininess = 24.0f, .specular = 0.15f});
        lit.Draw(*walls, glm::mat4(1.0f), Material{.texture = &plaster, .specular = 0.05f});
        lit.Draw(*vault, glm::mat4(1.0f), Material{.texture = &plaster, .specular = 0.05f});
        lit.Draw(*pillars, glm::mat4(1.0f), Material{.texture = &stone, .specular = 0.08f});
        const Material wood{.texture = &atlas, .shininess = 40.0f, .specular = 0.25f};
        lit.Draw(*galleries, glm::mat4(1.0f), wood);
        lit.Draw(*organ, glm::mat4(1.0f), Material{.texture = &atlas, .shininess = 64.0f, .specular = 0.5f});
        lit.Draw(*carpets, glm::mat4(1.0f), Material{.texture = &carpetTex, .specular = 0.02f});
        lit.DrawInstanced(*pew, pewInstances, wood);
        lit.Draw(*pulpit, pulpitModel, wood);
        lit.Draw(*font, fontModel, Material{.texture = &atlas, .shininess = 48.0f, .specular = 0.6f});
        lit.Draw(*altar, altarModel, wood);
        lit.DrawInstanced(*chandelier, lampInstances, Material{.texture = &atlas, .emissive = glm::vec3(0.08f, 0.05f, 0.02f), .shininess = 64.0f, .specular = 0.6f});
        for (const Grabbable& g : items) lit.Draw(g.kind == 0 ? *book : *candlestick, g.Model(), wood);

        // punctele de interes: marcajul auriu (pulseaza) si panoul cu textul, intors spre privitor
        for (const Poi& p : pois) {
            const float pulse = 0.5f + 0.5f * std::sin(time * 3.0f);
            const glm::vec3 m = p.position + glm::vec3(0.0f, 0.05f * std::sin(time * 2.0f), 0.0f);
            lit.Draw(*marker, glm::translate(glm::mat4(1.0f), m),
                     Material{.color = {1.0f, 0.8f, 0.35f, 1.0f}, .emissive = glm::vec3(0.6f, 0.4f, 0.1f) * (0.6f + 0.8f * pulse), .shininess = 64.0f, .specular = 0.8f});
            if (p.open > 0.01f) {
                const glm::vec3 to = v.eye - p.position;
                const float yaw = std::atan2(to.x, to.z);
                const float s = p.open * p.open * (3.0f - 2.0f * p.open);
                const glm::mat4 model = glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), p.position + glm::vec3(0.0f, 0.95f, 0.0f)), yaw, kUp),
                                                   glm::vec3(1.2f * s, 0.6f * s, 1.0f));
                lit.Draw(*panel, model, Material{.texture = &p.texture, .unlit = true, .fog = false});
            }
        }

        // arcele de teleportare (desktop si mainile din VR)
        std::vector<const TeleportArc*> arcs;
        if (aiming && !arc.points.empty()) arcs.push_back(&arc);
        for (const HandState& h : hands)
            if (xr::Active() && h.active && h.aiming && !h.arc.points.empty()) arcs.push_back(&h.arc);
        for (const TeleportArc* a : arcs) {
            std::vector<glm::mat4> models;
            for (std::size_t i = 2; i < a->points.size(); i += 2) models.push_back(glm::translate(glm::mat4(1.0f), a->points[i]));
            dotInstances.Set(models);
            const glm::vec4 color = a->valid ? glm::vec4(0.3f, 1.0f, 0.5f, 1.0f) : glm::vec4(1.0f, 0.3f, 0.25f, 1.0f);
            lit.DrawInstanced(*dot, dotInstances, Material{.color = color, .unlit = true});
            if (a->valid)
                lit.Draw(*ring, glm::translate(glm::mat4(1.0f), a->target + glm::vec3(0.0f, 0.02f, 0.0f)), Material{.color = color, .unlit = true});
        }
        // controlerele si razele lor (doar in VR)
        if (xr::Active()) {
            for (const HandState& h : hands) {
                if (!h.active) continue;
                lit.Draw(*controller, h.grip, Material{.color = {0.15f, 0.15f, 0.17f, 1.0f}, .shininess = 64.0f, .specular = 0.6f});
                const glm::mat4 ray = h.aim * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -1.0f)) * glm::scale(glm::mat4(1.0f), glm::vec3(1.0f, 1.0f, 2.0f));
                lit.Draw(*beam, ray, Material{.color = {0.9f, 0.85f, 0.6f, 1.0f}, .unlit = true});
            }
        }

        sky.Draw(env, time, 0.35f);

        // geamurile: transparente, luminate de afara (unlit, mai luminoase decat 1 => bloom)
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        const float outside = 0.35f + 1.6f * glm::clamp(env.sunDirection.y * 3.0f, 0.0f, 1.0f);
        lit.Draw(*glass, glm::mat4(1.0f), Material{.color = {outside, outside * 0.97f, outside * 0.9f, 0.82f}, .texture = &glassTex, .unlit = true, .fog = false});
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // Mai multe vederi in acelasi framebuffer (cei doi ochi): umbrele o singura data, apoi scena pentru fiecare ochi.
    void RenderViews(const std::vector<RenderView>& views, int framebuffer, int width, int height)
    {
        const Environment env = SceneEnvironment();
        frame->SetEnvironment(env);
        frame->SetLights(SceneLights(glm::clamp(env.sunDirection.y * 3.0f, 0.0f, 1.0f)));
        frame->SetTime(time);
        // TODO (cerintele comune): umbrele, o singura data pentru ambii ochi (vezi OnRender).
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(framebuffer));
        glViewport(0, 0, width, height);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        for (const RenderView& v : views) DrawScene(v, env);
    }

    void OnRender() override
    {
        if (xr::Active()) return;
        const float aspect = AspectRatio();
        if (stereo) { // previzualizarea VR: ochiul stang si drept alaturate, la 64 mm unul de altul
            std::vector<RenderView> views;
            for (int i = 0; i < 2; ++i) {
                const glm::vec3 eye = camera.Position() + camera.Right() * (i == 0 ? -0.032f : 0.032f);
                const glm::mat4 view = glm::lookAt(eye, eye + camera.Forward(), kUp);
                const glm::mat4 proj = glm::perspective(glm::radians(camera.fovDegrees + 20.0f), aspect * 0.5f, camera.nearPlane, camera.farPlane);
                views.push_back({view, proj, eye, glm::ivec4(i * Width() / 2, 0, Width() / 2, Height())});
            }
            RenderViews(views, 0, Width(), Height());
            return;
        }

        const Environment env = SceneEnvironment();
        frame->SetEnvironment(env);
        frame->SetLights(SceneLights(glm::clamp(env.sunDirection.y * 3.0f, 0.0f, 1.0f)));
        frame->SetTime(time);
        // TODO (cerintele comune): umbrele soarelui: o harta de adancime randata din directia soarelui (env.sunDirection),
        // cu o camera ortografica care acopera toata biserica (centrul (0, 8, -12), raza ~42 m), in care se deseneaza
        // zidurile, boltile, stalpii, galeriile, orga, bancile si mobilierul (nu geamurile: lumina trece prin ele);
        // apoi frame->SetShadow(true, lumina -> [0,1]^3) si harta legata la unitatea kShadowTextureUnit. Petele de
        // lumina de sub ferestre apar abia cu umbrele (altfel soarele lumineaza si prin ziduri).
        const RenderView v{camera.ViewMatrix(), camera.ProjectionMatrix(aspect), camera.Position(), glm::ivec4(0, 0, Width(), Height())};
        gl::Framebuffer::BindDefault(Width(), Height());
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawScene(v, env);

        if (fade.active) { // teleportarea: negru care se stinge
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            addShader.Use();
            addShader.Set("uMode", 1);
            addShader.Set("uAlpha", 1.0f - fade.t / 0.35f);
            glBindVertexArray(emptyVao);
            glDisable(GL_DEPTH_TEST);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glEnable(GL_DEPTH_TEST);
            glDisable(GL_BLEND);
        }
    }



    // ---------------------------------------------------------------------------------------------
    // Interfata

    void OnGui() override
    {
        if (!showGui || xr::Active()) return;
        Hud("Biserica Neagra - tur virtual",
            {"WASD mers   click dreapta + mouse privire   spatiu (tinut) teleportare",
             "E apuca / lasa obiectul   click pe marcaj: panoul ramane deschis",
             "O orga   V intra in VR   H interfata   M sunet"});
        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 330.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Turul");
        const xr::Status status = xr::GetStatus();
        if (status == xr::Status::Supported) {
            if (ImGui::Button("Intra in VR")) xr::RequestSession();
        } else {
            ImGui::TextDisabled(status == xr::Status::Unknown ? "Se verifica WebXR..." : "WebXR indisponibil: casca sau emulator");
        }
        ImGui::Checkbox("Previzualizare stereo", &stereo);
        ImGui::SliderFloat("Ora", &hours, 7.0f, 21.0f, "%.1f");
        if (ImGui::Button(organPlaying ? "Opreste orga" : "Porneste orga")) ToggleOrgan();
        ImGui::Separator();
        ImGui::TextUnformatted("Puncte de interes");
        for (std::size_t i = 0; i < pois.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::SmallButton("Mergi")) {
                const glm::vec3 p = pois[i].position;
                glm::vec2 spot{p.x, p.z + 3.5f};
                if (p.z < -30.0f) spot = {p.x, p.z + 5.0f};
                for (int k = 0; k < 12 && !obstacles.Walkable(spot); ++k) spot += glm::vec2(0.0f, 0.5f);
                TeleportDesktop({spot.x, 0.0f, spot.y});
                camera.LookAt(p);
            }
            ImGui::SameLine();
            ImGui::TextUnformatted(pois[i].title.c_str());
            ImGui::PopID();
        }
        audio.Gui();
        ImGui::End();
    }

    // ---------------------------------------------------------------------------------------------
    // Stare

    struct HandState {
        bool active = false;
        glm::mat4 aim{1.0f}, grip{1.0f};
        glm::vec3 lastGrip{0.0f}, velocity{0.0f};
        bool aiming = false, turned = false, trigger = false, squeeze = false, buttonA = false;
        TeleportArc arc;
    };

    Camera camera{{0.0f, kEye, 16.0f}};
    CameraController controllerDesk{camera};
    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    gl::Shader addShader;
    unsigned int emptyVao = 0;

    gl::Texture2D atlas, plaster, stone, floorTex, glassTex, carpetTex;
    std::optional<Mesh> floorMesh, walls, vault, pillars, glass, galleries, carpets, organ, pew, pulpit, font, altar, chandelier,
        book, candlestick, panel, marker, dot, ring, controller, beam;
    InstanceBuffer pewInstances, lampInstances, dotInstances;
    glm::mat4 pulpitModel{1.0f}, fontModel{1.0f}, altarModel{1.0f};
    glm::vec3 fontPos{0.0f}, altarPos{0.0f};
    std::vector<glm::vec3> chandeliers;
    std::vector<glm::vec2> pewSpots;
    Obstacles obstacles;
    std::vector<Grabbable> items;
    std::vector<Poi> pois;

    glm::mat4 rig{1.0f};          // spatiul de referinta XR -> biserica (teleportare, rotire)
    std::array<HandState, 2> hands;
    double lastXrTime = 0.0;
    TeleportArc arc;
    bool aiming = false;
    Fade fade;

    struct {
        int organ = -1, ambience = -1, step = -1, bell = -1, teleport = -1, grab = -1, drop = -1, chime = -1;
    } sounds;
    int organVoice = -1;
    bool organPlaying = false;
    float bellTimer = 20.0f;
    float walked = 0.0f;
    float time = 0.0f;
    float hours = 15.0f;
    bool stereo = false;
    bool showGui = true;
};

int main()
{
    static ChurchApp app;
    return app.Run();
}
