// Proiect 9 - Aeroportul Otopeni: turn de control si trafic (cod de pornire)
//
// Scena porneste deja: terenul, cele doua piste paralele de 3.5 km, terminalul cu 7 porti, turnul de
// control, hangarele si sase avioane parcate la porti. Camera e libera (WASD/QE, click dreapta + mouse).
// Avioanele au deja starea si lista de puncte (Waypoint) pe care trebuie sa le parcurga.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

// Asezarea aeroportului (metri; x spre est, de-a lungul pistelor; z spre sud).
constexpr float kRunwayHalf = 1750.0f;
constexpr float kRunwayWidth = 45.0f;
constexpr float kNorthRunway = -600.0f; // plecari (decolare spre vest)
constexpr float kSouthRunway = 600.0f;  // sosiri (aterizare spre est)
constexpr float kNorthTaxi = -480.0f;
constexpr float kOutLane = -30.0f;      // platforma: banda de iesire (spre est)
constexpr float kInLane = -5.0f;        // banda de intrare (spre vest)
constexpr float kGateZ = 58.0f;
constexpr float kDepartureConnector = 200.0f;
constexpr float kArrivalConnector = 330.0f;
constexpr int kGates = 7;
const glm::vec3 kTower(380.0f, 0.0f, 240.0f);
const glm::vec3 kCab(380.0f, 53.6f, 240.0f);

float GateX(int g) { return -180.0f + 60.0f * static_cast<float>(g); }

struct Waypoint {
    glm::vec3 position;
    float speed;        // viteza tinta la sosirea in punct (m/s)
    bool reverse = false;
};

enum class State { AtGate, Pushback, TaxiOut, Takeoff, Arrival, TaxiIn };

const char* StateName(State s)
{
    switch (s) {
    case State::AtGate: return "la poarta";
    case State::Pushback: return "pushback";
    case State::TaxiOut: return "rulare spre pista";
    case State::Takeoff: return "decolare";
    case State::Arrival: return "aterizare";
    case State::TaxiIn: return "rulare spre poarta";
    }
    return "";
}

struct Aircraft {
    std::string callsign;
    State state = State::AtGate;
    int gate = 0;
    std::vector<Waypoint> path;
    std::size_t next = 0;
    glm::vec3 position{0.0f};
    float heading = 0.0f; // 0 = spre -Z
    float pitch = 0.0f;
    float speed = 0.0f;
    float wait = 0.0f;    // secunde ramase la poarta
    float blocked = 0.0f; // de cat timp sta pe loc din cauza altui avion
    bool reverse = false;

    glm::vec3 Forward() const { return {-std::sin(heading), 0.0f, -std::cos(heading)}; }
    glm::mat4 Matrix() const
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        m = glm::rotate(m, heading, glm::vec3(0, 1, 0));
        return glm::rotate(m, pitch, glm::vec3(1, 0, 0));
    }
    bool OnGround() const { return position.y < 0.5f; }
};

// O banda texturata intre a si b (pista, cale de rulare): u = 0..1 pe latime, v = lungime / tile.
void AddStrip(MeshData& md, glm::vec2 a, glm::vec2 b, float width, float tile, float y, float v0 = 0.0f)
{
    const glm::vec2 d = glm::normalize(b - a);
    const glm::vec2 n(-d.y, d.x);
    const float len = glm::distance(a, b);
    const auto base = static_cast<std::uint32_t>(md.vertices.size());
    const glm::vec2 corners[4] = {a - n * width * 0.5f, a + n * width * 0.5f, b + n * width * 0.5f, b - n * width * 0.5f};
    const glm::vec2 uvs[4] = {{0, v0}, {1, v0}, {1, v0 + len / tile}, {0, v0 + len / tile}};
    for (int i = 0; i < 4; ++i) {
        Vertex v;
        v.position = {corners[i].x, y, corners[i].y};
        v.texCoords = uvs[i];
        md.vertices.push_back(v);
    }
    // fata in sus (y): ordinea depinde de orientarea lui n
    const bool up = glm::cross(md.vertices[base + 1].position - md.vertices[base].position, md.vertices[base + 2].position - md.vertices[base].position).y > 0.0f;
    if (up) md.indices.insert(md.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    else md.indices.insert(md.indices.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
}

class AirportApp : public Application {
public:
    AirportApp() : Application({.title = "Proiect 9 - Aeroportul Otopeni"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(1965, 512);
        runwayTexture = LoadTexture(Asset("pista.png"));
        thresholdTexture = LoadTexture(Asset("prag.png"));
        taxiTexture = LoadTexture(Asset("taxi.png"));
        apronTexture = LoadTexture(Asset("beton.png"));
        aircraftTexture = LoadTexture(Asset("avion.png"));
        buildingTexture = LoadTexture(Asset("cladiri.png"));
        grassTexture = MakeTexture(128, 128, [](float u, float v) {
            const float n = Hash(std::floor(u * 128.0f) * 0.73f + std::floor(v * 128.0f) * 17.3f);
            return glm::vec4(0.32f + n * 0.06f, 0.42f + n * 0.08f, 0.2f + n * 0.03f, 1.0f);
        });
        aircraftMesh.emplace(LoadObj(Asset("avion.obj")));
        towerMesh.emplace(LoadObj(Asset("turn_control.obj")));
        terminalMesh.emplace(LoadObj(Asset("terminal.obj")));
        hangarMesh.emplace(LoadObj(Asset("hangar.obj")));
        ground.emplace(geometry::Grid(12000.0f, 9000.0f, 4, 4));

        MeshData runway, apron;
        for (float z : {kNorthRunway, kSouthRunway}) AddStrip(runway, {-kRunwayHalf, z}, {kRunwayHalf, z}, kRunwayWidth, 90.0f, 0.08f);
        AddStrip(apron, {-300.0f, 30.0f}, {420.0f, 30.0f}, 150.0f, 5.0f, 0.04f);
        // TODO (cerinta 1): caile de rulare (taxi.png, 23 m): paralela de nord (z = kNorthTaxi), intrarile
        // in capetele pistei de nord, legaturile platformei cu ea (x = kDepartureConnector) si cu pista de
        // sud (x = kArrivalConnector); pragurile pistelor (prag.png, 60 m la fiecare capat).
        for (auto* md : {&runway, &apron}) {
            for (auto& v : md->vertices) v.normal = {0, 1, 0};
        }
        runwayMesh.emplace(runway);
        apronMesh.emplace(apron);

        const char* names[] = {"UBV 101", "UBV 202", "CRP 33", "MRS 7", "DLT 450", "BRV 12"};
        for (int i = 0; i < 6; ++i) {
            Aircraft a;
            a.callsign = names[i];
            a.gate = i;
            a.position = {GateX(i), 0.0f, kGateZ};
            a.heading = glm::pi<float>(); // botul spre terminal (sud)
            a.wait = 8.0f + 20.0f * static_cast<float>(i);
            fleet.push_back(a);
        }

        camera.farPlane = 15000.0f;
        camera.nearPlane = 0.5f;
        camera.SetPosition({-430.0f, 75.0f, -300.0f});
        camera.LookAt({120.0f, 0.0f, 60.0f});
        controller.moveSpeed = 120.0f;
        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard() && in.WasKeyPressed(GLFW_KEY_N)) hours = hours > 6.5f && hours < 17.5f ? 20.5f : 13.0f;
        // TODO (cerinta 2): miscarea pe traseu: fiecare avion merge spre path[next] cu acceleratie si
        // franare limitate (franeaza la timp: v^2 = v_tinta^2 + 2 a d), se roteste treptat spre punct
        // (heading), iar la pushback (Waypoint::reverse) merge cu spatele. Tangajul la urcare / coborare.
        // TODO (cerinta 3): ciclul: la poarta (wait) -> pushback -> rulare pana la capatul de est al
        // pistei de nord -> decolare spre vest -> sosire pe pista de sud (panta de 3 grade) -> rulare ->
        // o poarta libera. Pe sol, un avion se opreste daca altul e in fata lui la mai putin de ~75 m.
        // TODO (cerinta 4): tasta 2 = vederea din cabina turnului (kCab): pozitie fixa, privirea cu mouse-ul.
        if (!in.GuiWantsMouse()) controller.Update(in, dt);
        glm::vec3 p = camera.Position();
        p.y = std::max(p.y, 1.5f);
        camera.SetPosition(p);
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = DayNight(hours, 0.00012f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights({});
        frame->Upload();
        glClearColor(env.fogColor.r, env.fogColor.g, env.fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        lit.Draw(*ground, glm::mat4(1.0f), Material{.texture = &grassTexture, .uvScale = glm::vec2(600.0f), .shininess = 4.0f, .specular = 0.02f});
        // Pavajul e putin deasupra ierbii; polygon offset impotriva "z-fighting"-ului.
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-1.0f, -2.0f);
        lit.Draw(*apronMesh, glm::mat4(1.0f), Material{.texture = &apronTexture, .shininess = 8.0f, .specular = 0.05f});
        glPolygonOffset(-3.0f, -6.0f);
        lit.Draw(*runwayMesh, glm::mat4(1.0f), Material{.texture = &runwayTexture, .shininess = 16.0f, .specular = 0.1f});
        glDisable(GL_POLYGON_OFFSET_FILL);

        const Material building{.texture = &buildingTexture, .shininess = 24.0f, .specular = 0.2f};
        lit.Draw(*terminalMesh, glm::rotate(glm::translate(glm::mat4(1.0f), {0.0f, 0.0f, 150.0f}), glm::pi<float>(), {0, 1, 0}), building);
        lit.Draw(*towerMesh, glm::translate(glm::mat4(1.0f), kTower), building);
        for (int i = 0; i < 4; ++i) lit.Draw(*hangarMesh, glm::translate(glm::mat4(1.0f), {660.0f + 110.0f * static_cast<float>(i), 0.0f, 260.0f}), building);
        const Material livery{.texture = &aircraftTexture, .shininess = 64.0f, .specular = 0.6f};
        for (const auto& a : fleet) lit.Draw(*aircraftMesh, a.Matrix(), livery);
        sky.Draw(env, t, 0.3f);
    }

    void OnGui() override
    {
        char line[96];
        std::snprintf(line, sizeof line, "Ora %02d:%02d", static_cast<int>(hours), static_cast<int>(std::fmod(hours, 1.0f) * 60.0f));
        // TODO (cerinta 5): fereastra cu traficul: indicativul, starea, viteza (noduri), altitudinea (picioare).
        Hud("Proiect 9 - Aeroportul Otopeni", {"WASD/QE + click dreapta: camera   N: zi/noapte", line});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    gl::Texture2D runwayTexture, thresholdTexture, taxiTexture, apronTexture, aircraftTexture, buildingTexture, grassTexture;
    std::optional<Mesh> aircraftMesh, towerMesh, terminalMesh, hangarMesh, ground, runwayMesh, apronMesh;
    std::vector<Aircraft> fleet;
    float hours = 16.9f;
    Camera camera;
    CameraController controller{camera};
};

} // namespace

int main()
{
    static AirportApp app;
    return app.Run();
}
