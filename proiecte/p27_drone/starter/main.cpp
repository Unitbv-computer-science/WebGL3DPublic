// Proiect 27 - Misiuni cu drone (cod de baza)
//
// Scena e gata: terenul cu dealuri, satul (case, blocuri, turnul de apa, hangarul), copacii (instantiati,
// aplecati de vant), platforma de decolare cu maneca de vant, 16 drone (instantiate, cu elicele care se
// rotesc), doua stoluri de pasari si cerul. Dronele decoleaza (Enter) si urmeaza in linie un lider virtual
// pe un traseu de proba, la altitudine constanta deasupra terenului, fara sa ocoleasca nimic.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);
constexpr int kGrid = 241;            // terenul: 241 x 241 varfuri, 720 m
constexpr float kCell = 3.0f;
constexpr int kDrones = 16;
constexpr int kBirds = 24;
constexpr float kCruise = 11.0f;      // viteza grupului pe traseu (m/s)
constexpr float kAltitude = 24.0f;    // altitudinea de zbor deasupra terenului
constexpr float kMinClear = 9.0f;     // cel mai jos se coboara deasupra terenului / obstacolelor
constexpr float kSpacing = 6.0f;      // distanta dintre locurile formatiei
constexpr float kDroneScale = 1.5f;   // modelul (0.9 m intre motoare) desenat la 1.35 m
constexpr float kMaxSpeed = 22.0f;
constexpr float kMaxAccel = 14.0f;
constexpr float kWindDrift = 0.35f;   // cat din vant ramane necompensat de motoare
const glm::vec2 kPad(0.0f, 250.0f);   // platforma de decolare

glm::mat4 Basis(const glm::vec3& x, const glm::vec3& y, const glm::vec3& z, const glm::vec3& p)
{
    return glm::mat4(glm::vec4(x, 0.0f), glm::vec4(y, 0.0f), glm::vec4(z, 0.0f), glm::vec4(p, 1.0f));
}

glm::vec3 ClampLength(const glm::vec3& v, float m)
{
    const float l = glm::length(v);
    return l > m ? v * (m / l) : v;
}

// Obstacol: cutie (cladire) sau cilindru (coroana copacului), cu baza si varful.
struct Obstacle {
    glm::vec2 center;
    glm::vec2 half;      // cutie: jumatatile laturilor; copac: half.x = raza
    float bottom, top;
    bool round;
    const char* name;

    // distanta pe orizontala pana la obstacol (0 = deasupra / inauntru)
    float Distance(glm::vec2 p) const
    {
        if (round) return std::max(0.0f, glm::distance(p, center) - half.x);
        const glm::vec2 d = glm::max(glm::abs(p - center) - half, glm::vec2(0.0f));
        return glm::length(d);
    }
    glm::vec2 Away(glm::vec2 p) const // directia de iesire din obstacol
    {
        if (round) {
            const glm::vec2 d = p - center;
            return glm::length(d) > 1e-3f ? glm::normalize(d) : glm::vec2(1.0f, 0.0f);
        }
        const glm::vec2 q = (p - center) / half;
        if (std::abs(q.x) > std::abs(q.y)) return {q.x > 0.0f ? 1.0f : -1.0f, 0.0f};
        return {0.0f, q.y > 0.0f ? 1.0f : -1.0f};
    }
    bool Contains(const glm::vec3& p, float margin) const
    {
        return p.y > bottom - margin && p.y < top + margin && Distance({p.x, p.z}) < margin;
    }
};

// Traseul misiunii: polilinie in planul xz, cu lungimea cumulata.
struct Route {
    std::vector<glm::vec2> points;
    std::vector<float> cum;

    void Finish()
    {
        cum.assign(points.size(), 0.0f);
        for (std::size_t i = 1; i < points.size(); ++i) cum[i] = cum[i - 1] + glm::distance(points[i - 1], points[i]);
    }
    float Length() const { return cum.empty() ? 0.0f : cum.back(); }
    glm::vec2 At(float s) const
    {
        if (points.empty()) return glm::vec2(0.0f);
        if (points.size() == 1) return points[0];
        s = glm::clamp(s, 0.0f, Length());
        const auto it = std::upper_bound(cum.begin(), cum.end(), s);
        const std::size_t i = glm::clamp<std::size_t>(static_cast<std::size_t>(it - cum.begin()), 1, points.size() - 1);
        const float seg = cum[i] - cum[i - 1];
        return glm::mix(points[i - 1], points[i], seg > 1e-5f ? (s - cum[i - 1]) / seg : 0.0f);
    }
    glm::vec2 Dir(float s) const // directia neteda (diferenta pe 16 m): formatia nu se rasuceste la colturi
    {
        const float a = glm::clamp(s - 8.0f, 0.0f, std::max(Length() - 16.0f, 0.0f));
        const glm::vec2 d = At(a + 16.0f) - At(a);
        return glm::length(d) > 1e-4f ? glm::normalize(d) : glm::vec2(0.0f, -1.0f);
    }
};

enum class Formation { Line, V, Circle, Grid };
const char* kFormationNames[] = {"Linie", "V", "Cerc", "Grila"};

// Locul 'i' din 'n' in sistemul liderului: x = dreapta, y = sus, z = in spate.
glm::vec3 Slot(Formation f, int i, int n)
{
    // TODO (cerinta 2): formatiile V, cerc si grila (deocamdata toate sunt linie), la distanta kSpacing.
    (void)f;
    return {(static_cast<float>(i) - 0.5f * static_cast<float>(n - 1)) * kSpacing, 0.0f, 0.0f};
}

struct Drone {
    glm::vec3 position{0.0f}, velocity{0.0f}, accel{0.0f};
    glm::vec3 offset{0.0f};     // locul curent din formatie (se apropie lin de locul tinta)
    glm::vec3 target{0.0f};     // punctul urmarit in lume (pentru panou si eroarea formatiei)
    float yaw = 0.0f, pitch = 0.0f, roll = 0.0f;
    float rotor = 0.0f, rotorSpeed = 0.0f;
    bool alive = true, falling = false, crashed = false, landed = true;
    glm::vec3 spin{0.0f};       // rotatia din cadere
    std::string cause;
    glm::vec4 color{1.0f};
    int rank = 0;               // locul din formatie
    float groundSpeed = 0.0f;
};

struct Bird {
    glm::vec3 position{0.0f}, velocity{0.0f};
    int flock = 0;
    float phase = 0.0f;
};

} // namespace

class DroneApp : public Application {
public:
    DroneApp() : Application({.title = "Proiect 27 - Misiuni cu drone "}) {}

private:
    enum class Phase { Plan, Ready, Flying, Done, Failed };

    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(27, 256);

        grass = LoadTexture(Asset("iarba.png"));
        facade = LoadTexture(Asset("fatada.png"));
        padTexture = LoadTexture(Asset("platforma.png"));
        atlas = LoadTexture(Asset("drone.png"));
        droneMesh.emplace(LoadObj(Asset("drona.obj")));
        propMesh.emplace(LoadObj(Asset("elice.obj")));
        birdMesh.emplace(LoadObj(Asset("pasare.obj")));
        wingMesh.emplace(LoadObj(Asset("aripa.obj")));
        treeMeshes[0].emplace(LoadObj(Asset("copac.obj")));
        treeMeshes[1].emplace(LoadObj(Asset("brad.obj")));
        droneInstances.Attach(*droneMesh);
        propInstances.Attach(*propMesh);
        birdInstances.Attach(*birdMesh);
        wingInstances.Attach(*wingMesh);
        for (int k = 0; k < 2; ++k) treeInstances[k].Attach(*treeMeshes[k]);
        markerMesh.emplace(geometry::Sphere(1.0f, 12, 8));
        poleMesh.emplace(shapes::Cylinder(0.08f, 6.0f, 8));
        sockMesh.emplace(shapes::Transformed(shapes::Cone(0.45f, 2.6f, 12), glm::rotate(glm::mat4(1.0f), glm::half_pi<float>(), glm::vec3(1, 0, 0))));

        BuildTerrain();
        BuildVillage();
        BuildTrees();
        InitBirds();

        camera.nearPlane = 0.3f;
        camera.farPlane = 2000.0f;
        rig.mode = CameraRig::Mode::Free;
        rig.distance = 30.0f;
        rig.height = 11.0f;
        rig.smoothing = 4.0f;
        rig.cockpitOffset = {0.0f, -0.15f, -0.4f};
        rig.controller.moveSpeed = 60.0f;
        rig.ground = [this](float x, float z) { return terrain.HeightAt(x, z); };
        rig.clearance = 2.0f;
        TopView();
        glEnable(GL_DEPTH_TEST);

        // Sunetul: zumzetul rotoarelor (3D, in centrul grupului), vantul, pasarile (3D).
        // In assets/sunete mai sunt explozie.wav (drona doborata), click.wav si misiune.wav (misiune indeplinita).
        audio.Init();
        sounds.rotors = audio.Load(Asset("sunete/rotoare.wav"));
        sounds.wind = audio.Load(Asset("sunete/vant.wav"));
        sounds.birds = audio.Load(Asset("sunete/pasari.wav"));
        rotorVoice = audio.Play3D(sounds.rotors, PadPosition(), 0.0f, 1.0f, true, 35.0f);
        windVoice = audio.Play(sounds.wind, 0.2f, 1.0f, true);
        birdVoice = audio.Play3D(sounds.birds, glm::vec3(0.0f, 40.0f, 0.0f), 0.5f, 1.0f, true, 30.0f);

        NewMission();
        DemoRoute(); // traseul de proba (pana la cerinta 1, traseul nu se poate desena)
    }

    // ---------------------------------------------------------------------------------------------
    // Scena: teren cu dealuri, satul, copacii

    glm::vec3 PadPosition() const { return {kPad.x, terrain.HeightAt(kPad.x, kPad.y), kPad.y}; }

    void BuildTerrain()
    {
        terrain = Heightfield::FromNoise(kGrid, kGrid, kCell, 55.0f, 0.011f, 5, 27);
        for (int z = 0; z < kGrid; ++z) {
            for (int x = 0; x < kGrid; ++x) {
                const glm::vec2 p(static_cast<float>(x) * kCell - terrain.SizeX() * 0.5f, static_cast<float>(z) * kCell - terrain.SizeZ() * 0.5f);
                // un deal mare in nord si o creasta in vest (de ocolit pe sus)
                terrain.At(x, z) += 70.0f * std::exp(-glm::dot(p - glm::vec2(60.0f, -200.0f), p - glm::vec2(60.0f, -200.0f)) / (2.0f * 70.0f * 70.0f));
                terrain.At(x, z) += 45.0f * std::exp(-std::pow((p.x + 210.0f) / 40.0f, 2.0f)) * glm::smoothstep(300.0f, 0.0f, std::abs(p.y));
            }
        }
        terrain.Flatten(kPad, {18.0f, 18.0f}, terrain.HeightAt(kPad.x, kPad.y), 14.0f);
        terrain.Flatten({-60.0f, 40.0f}, {70.0f, 55.0f}, terrain.HeightAt(-60.0f, 40.0f), 25.0f); // satul
        terrain.UpdateRange();
        terrainMesh.emplace(terrain.BuildMesh(1));
        MeshData pad = geometry::Grid(28.0f, 28.0f, 1, 1);
        padMesh.emplace(shapes::Transformed(pad, glm::translate(glm::mat4(1.0f), PadPosition() + glm::vec3(0.0f, 0.05f, 0.0f))));
        sockPole = PadPosition() + glm::vec3(17.0f, 0.0f, -17.0f);
    }

    // Cutie cu textura in metri (fatada se repeta la 3 m: un etaj si o fereastra), acoperisul simplu.
    static void AddBuilding(MeshData& mesh, glm::vec3 base, glm::vec3 size, glm::vec4 wall, glm::vec4 roof)
    {
        const glm::vec3 h = size * 0.5f;
        auto quad = [&](glm::vec3 o, glm::vec3 u, glm::vec3 v, glm::vec3 n, float lu, float lv, glm::vec4 c, bool tex) {
            const auto b = static_cast<std::uint32_t>(mesh.vertices.size());
            for (int k = 0; k < 4; ++k) {
                const float a = static_cast<float>(k & 1), bb = static_cast<float>(k >> 1);
                Vertex vx;
                vx.position = o + u * a + v * bb;
                vx.normal = n;
                vx.texCoords = tex ? glm::vec2(a * lu / 3.0f, bb * lv / 3.0f) : glm::vec2(0.05f, 0.05f);
                vx.color = c;
                mesh.vertices.push_back(vx);
            }
            mesh.indices.insert(mesh.indices.end(), {b, b + 1, b + 3, b, b + 3, b + 2});
        };
        const glm::vec3 c = base + glm::vec3(0.0f, h.y, 0.0f);
        quad(c + glm::vec3(-h.x, -h.y, h.z), {size.x, 0, 0}, {0, size.y, 0}, {0, 0, 1}, size.x, size.y, wall, true);
        quad(c + glm::vec3(h.x, -h.y, -h.z), {-size.x, 0, 0}, {0, size.y, 0}, {0, 0, -1}, size.x, size.y, wall, true);
        quad(c + glm::vec3(h.x, -h.y, h.z), {0, 0, -size.z}, {0, size.y, 0}, {1, 0, 0}, size.z, size.y, wall, true);
        quad(c + glm::vec3(-h.x, -h.y, -h.z), {0, 0, size.z}, {0, size.y, 0}, {-1, 0, 0}, size.z, size.y, wall, true);
        quad(c + glm::vec3(-h.x, h.y, h.z), {size.x, 0, 0}, {0, 0, -size.z}, {0, 1, 0}, size.x, size.z, roof, false);
    }

    void BuildVillage()
    {
        MeshData mesh;
        std::uint32_t rng = 2727;
        auto add = [&](glm::vec2 c, glm::vec3 size, glm::vec4 wall, glm::vec4 roof) {
            terrain.Flatten(c, glm::vec2(size.x, size.z) * 0.5f + 1.5f, terrain.HeightAt(c.x, c.y), 4.0f);
            const float y = terrain.HeightAt(c.x, c.y);
            AddBuilding(mesh, {c.x, y - 0.5f, c.y}, size + glm::vec3(0.0f, 0.5f, 0.0f), wall, roof);
            obstacles.push_back({c, glm::vec2(size.x, size.z) * 0.5f, y - 1.0f, y + size.y, false, "cladire"});
        };
        for (int i = 0; i < 4; ++i) { // casele satului (doua strazi)
            for (int j = 0; j < 4; ++j) {
                const glm::vec2 c(-110.0f + static_cast<float>(i) * 30.0f + Random01(rng) * 6.0f, 0.0f + static_cast<float>(j) * 26.0f + Random01(rng) * 5.0f);
                const float floors = 1.0f + std::floor(Random01(rng) * 2.0f);
                const glm::vec4 wall = glm::mix(glm::vec4(1.0f, 0.95f, 0.85f, 1.0f), glm::vec4(0.9f, 0.85f, 0.95f, 1.0f), Random01(rng));
                add(c, {10.0f + Random01(rng) * 4.0f, floors * 3.0f + 0.5f, 9.0f + Random01(rng) * 3.0f}, wall, {0.55f, 0.25f, 0.18f, 1.0f});
            }
        }
        add({0.0f, 40.0f}, {14.0f, 33.0f, 14.0f}, {0.85f, 0.88f, 0.92f, 1.0f}, {0.3f, 0.3f, 0.32f, 1.0f});   // blocurile
        add({22.0f, 70.0f}, {12.0f, 24.0f, 18.0f}, {0.92f, 0.9f, 0.82f, 1.0f}, {0.3f, 0.3f, 0.32f, 1.0f});
        add({140.0f, -60.0f}, {9.0f, 45.0f, 9.0f}, {0.8f, 0.82f, 0.86f, 1.0f}, {0.25f, 0.25f, 0.28f, 1.0f}); // turnul de apa
        add({-150.0f, 160.0f}, {30.0f, 9.0f, 16.0f}, {0.75f, 0.78f, 0.72f, 1.0f}, {0.35f, 0.4f, 0.45f, 1.0f}); // hangarul
        terrain.UpdateRange();
        terrainMesh.emplace(terrain.BuildMesh(1));
        villageMesh.emplace(mesh);
    }

    void BuildTrees()
    {
        std::uint32_t rng = 727;
        int tries = 0;
        while (trees.size() < 320 && tries++ < 5000) {
            const glm::vec2 p((Random01(rng) - 0.5f) * 680.0f, (Random01(rng) - 0.5f) * 680.0f);
            if (glm::distance(p, kPad) < 34.0f) continue;
            bool ok = true;
            for (const auto& o : obstacles) {
                if (o.Distance(p) < 7.0f) { ok = false; break; }
            }
            if (!ok) continue;
            // padurile: pe dealuri si in grupuri (zgomot)
            if (Hash(std::floor(p.x / 60.0f) * 7.1f + std::floor(p.y / 60.0f) * 3.7f) < 0.35f && Random01(rng) < 0.7f) continue;
            Tree t;
            t.position = {p.x, terrain.HeightAt(p.x, p.y) - 0.2f, p.y};
            t.kind = terrain.HeightAt(p.x, p.y) > 35.0f || Random01(rng) < 0.3f ? 1 : 0;
            t.scale = 0.8f + Random01(rng) * 0.6f;
            t.phase = Random01(rng) * 6.28f;
            t.color = t.kind == 0 ? glm::vec4(0.35f + Random01(rng) * 0.15f, 0.55f + Random01(rng) * 0.15f, 0.22f, 1.0f) : glm::vec4(0.2f, 0.42f + Random01(rng) * 0.1f, 0.25f, 1.0f);
            trees.push_back(t);
            const float r = (t.kind == 0 ? 3.0f : 2.4f) * t.scale, top = (t.kind == 0 ? 8.4f : 9.6f) * t.scale;
            obstacles.push_back({p, glm::vec2(r), t.position.y + 2.0f * t.scale, t.position.y + top, true, "copac"});
        }
    }

    // Copacii se apleaca dupa vant (forfecare cu inaltimea), fiecare cu faza lui.
    void UpdateTreeInstances(float t)
    {
        std::array<std::vector<glm::mat4>, 2> models;
        std::array<std::vector<glm::vec4>, 2> colors;
        for (const auto& tr : trees) {
            const float sway = 0.012f * (0.75f + 0.25f * std::sin(t * 1.7f + tr.phase)) + 0.004f * std::sin(t * 4.3f + tr.phase * 2.0f);
            glm::mat4 shear(1.0f);
            shear[1] = glm::vec4(wind.x * sway, 1.0f, wind.z * sway, 0.0f);
            models[static_cast<std::size_t>(tr.kind)].push_back(glm::translate(glm::mat4(1.0f), tr.position) * shear * glm::scale(glm::mat4(1.0f), glm::vec3(tr.scale)));
            colors[static_cast<std::size_t>(tr.kind)].push_back(tr.color);
        }
        for (int k = 0; k < 2; ++k) treeInstances[k].Set(models[k], colors[k]);
    }

    float GroundAt(glm::vec2 p) const // terenul sau acoperisul cladirii
    {
        float g = terrain.HeightAt(p.x, p.y);
        for (const auto& o : obstacles) {
            if (!o.round && o.Distance(p) <= 0.0f) g = std::max(g, o.top);
        }
        return g;
    }

    // Cel mai inalt obstacol (teren + siguranta) in jurul punctului p, pe raza r.
    float ClearHeight(glm::vec2 p, float r) const
    {
        float h = terrain.HeightAt(p.x, p.y);
        for (const glm::vec2 d : {glm::vec2(r, 0.0f), glm::vec2(-r, 0.0f), glm::vec2(0.0f, r), glm::vec2(0.0f, -r)}) h = std::max(h, terrain.HeightAt(p.x + d.x, p.y + d.y));
        for (const auto& o : obstacles) {
            if (o.Distance(p) < r) h = std::max(h, o.top);
        }
        return h;
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 1: misiunea (traseul desenat cu mouse-ul, start, final)

    void NewMission()
    {
        drawn.clear();
        route = Route{};
        routeMesh.reset();
        phase = Phase::Plan;
        leaderS = 0.0f;
        missionTime = 0.0f;
        std::uint32_t rng = 1627;
        for (int i = 0; i < kDrones; ++i) {
            Drone& d = drones[static_cast<std::size_t>(i)];
            d = Drone{};
            const int c = i % 4, r = i / 4;
            d.position = PadPosition() + glm::vec3((static_cast<float>(c) - 1.5f) * 4.5f, 0.45f, (static_cast<float>(r) - 1.5f) * 4.5f);
            d.yaw = 0.0f;
            const float hue = static_cast<float>(i) / kDrones;
            d.color = glm::vec4(0.55f + 0.45f * std::cos(6.28f * hue), 0.55f + 0.45f * std::cos(6.28f * (hue - 0.33f)), 0.55f + 0.45f * std::cos(6.28f * (hue - 0.66f)), 1.0f);
            d.rank = i;
            d.offset = Slot(formation, i, kDrones);
            (void)Random01(rng);
        }
        leader = PadPosition() + glm::vec3(0.0f, kAltitude, 0.0f);
        leaderDir = {0.0f, -1.0f};
    }

    void DemoRoute()
    {
        drawn = {{20.0f, 180.0f}, {60.0f, 100.0f}, {40.0f, 10.0f}, {-40.0f, -40.0f}, {-130.0f, -60.0f}, {-200.0f, 20.0f}, {-170.0f, 120.0f}, {-80.0f, 170.0f}};
        // punctele la 8 m, ca la desenarea cu mouse-ul
        std::vector<glm::vec2> dense{drawn.front()};
        for (std::size_t i = 1; i < drawn.size(); ++i) {
            const float len = glm::distance(drawn[i - 1], drawn[i]);
            const int n = std::max(1, static_cast<int>(len / 8.0f));
            for (int k = 1; k <= n; ++k) dense.push_back(glm::mix(drawn[i - 1], drawn[i], static_cast<float>(k) / static_cast<float>(n)));
        }
        drawn = dense;
        FinishRoute();
    }

    void FinishRoute()
    {
        route.points.clear();
        route.points.push_back(kPad);   // de la platforma la inceputul traseului desenat
        for (const auto& p : drawn) route.points.push_back(p);
        route.Finish();
        phase = route.Length() > 60.0f ? Phase::Ready : Phase::Plan;
        RebuildRouteMesh();
    }

    // Banda traseului pe teren: verde = parcurs, galben = de parcurs; marcaje la fiecare 40 m.
    void RebuildRouteMesh()
    {
        MeshData mesh;
        if (route.points.size() < 2 && drawn.size() < 2) {
            routeMesh.reset();
            return;
        }
        Route r = route;
        if (route.points.size() < 2) { // in timpul desenarii
            r.points = drawn;
            r.Finish();
        }
        const float len = r.Length();
        for (float s = 0.0f;; s += 2.0f) {
            const float ss = std::min(s, len);
            const glm::vec2 p = r.At(ss), d = r.Dir(ss), side(-d.y, d.x);
            const bool done = ss < leaderS && phase != Phase::Plan && phase != Phase::Ready;
            const bool dash = std::fmod(ss, 40.0f) < 4.0f;
            const glm::vec4 c = done ? glm::vec4(0.3f, 1.0f, 0.45f, 0.85f) : dash ? glm::vec4(1.0f, 1.0f, 1.0f, 0.9f) : glm::vec4(1.0f, 0.8f, 0.15f, 0.8f);
            const auto b = static_cast<std::uint32_t>(mesh.vertices.size());
            for (int k = 0; k < 2; ++k) {
                const glm::vec2 q = p + side * (k == 0 ? -1.3f : 1.3f);
                Vertex v;
                v.position = {q.x, terrain.HeightAt(q.x, q.y) + 0.5f, q.y};
                v.normal = kUp;
                v.texCoords = {0.0f, 0.0f};
                v.color = c;
                mesh.vertices.push_back(v);
            }
            if (b > 0) mesh.indices.insert(mesh.indices.end(), {b - 2, b - 1, b, b - 1, b + 1, b});
            if (ss >= len) break;
        }
        routeMesh.emplace(mesh);
        routeMeshS = leaderS;
    }

    void UpdateDrawing(const Input& in)
    {
        // TODO (cerinta 1): desenarea traseului cu mouse-ul. In fazele Plan si Ready: raza prin mouse
        // (ScreenRay) intersectata cu terenul (terrain.Raycast) -> 'hover' (marcat cu o sfera). La click stanga
        // pe teren incepe un traseu nou (drawn.clear(), phase = Phase::Plan); cat timp butonul e apasat, adaugati
        // in 'drawn' punctul de sub mouse daca e la cel putin 8 m de ultimul (si RebuildRouteMesh()); la
        // eliberare, FinishRoute(). Ignorati mouse-ul cand e deasupra panoului (in.GuiWantsMouse()).
        (void)in;
    }

    void StartMission()
    {
        if (phase != Phase::Ready) return;
        phase = Phase::Flying;
        forming = true;
        formTime = 0.0f;
        leaderS = 0.0f;
        missionTime = 0.0f;
        leader = PadPosition() + glm::vec3(0.0f, kAltitude, 0.0f);
        leaderDir = route.Dir(0.0f);
        for (auto& d : drones) d.landed = false;
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 2: formatia (locurile, tranzitiile line, redistribuirea cand o drona e doborata)

    int ActiveCount() const
    {
        int n = 0;
        for (const auto& d : drones) n += d.alive ? 1 : 0;
        return n;
    }

    void UpdateFormation(float dt)
    {
        // TODO (cerinta 2): formatiile V, cerc si grila (functia Slot) si tranzitia treapta: d.offset se
        // apropie de locul tinta cu cel mult cativa m/s, nu sare direct acolo. Locurile se dau doar dronelor
        // active, in ordine, ca formatia sa se refaca atunci cand o drona e doborata.
        (void)dt;
        const int n = ActiveCount();
        int rank = 0;
        for (auto& d : drones) {
            if (!d.alive) continue;
            d.rank = rank++;
            d.offset = Slot(formation, d.rank, n);
        }
    }

    // Liderul virtual: merge pe traseu cu viteza constanta, la kAltitude deasupra terenului de sub el.
    void UpdateLeader(float dt)
    {
        const glm::vec2 dir = route.Dir(leaderS);
        float speed = 0.0f;
        if (forming) {
            formTime += dt;
            if (formTime > 6.0f) forming = false; // decolarea
        } else if (leaderS < route.Length()) {
            speed = kCruise;
            leaderS = std::min(route.Length(), leaderS + speed * dt);
        }
        const glm::vec2 p = route.At(leaderS);
        leader = glm::vec3(p.x, terrain.HeightAt(p.x, p.y) + kAltitude, p.y);
        leaderDir = glm::normalize(glm::mix(leaderDir, dir, std::min(1.0f, dt * 2.0f)));
        leaderVelocity = glm::vec3(dir.x, 0.0f, dir.y) * speed;
        // TODO (cerinta 3): liderul urca din timp: se uita ~60 m inainte pe traseu dupa teren si obstacole
        // (ClearHeight) si isi ajusteaza altitudinea treptat, cu urcarea mai rapida decat coborarea.
        // TODO (cerinta 1): misiunea e indeplinita cand liderul a ajuns la capat si dronele active si-au
        // ocupat locurile (banner, sunetul misiune.wav, phase = Phase::Done).
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 3: zborul fiecarei drone (urmarirea locului, distanta, evitarea obstacolelor) si coliziunile

    void UpdateDrone(Drone& d, float dt)
    {
        if (d.landed) {
            d.rotorSpeed = std::max(0.0f, d.rotorSpeed - 40.0f * dt);
            d.rotor += d.rotorSpeed * dt;
            return;
        }
        const glm::vec3 fwd(leaderDir.x, 0.0f, leaderDir.y);
        const glm::vec3 right = glm::normalize(glm::cross(fwd, kUp));
        d.target = leader + right * d.offset.x + kUp * d.offset.y - fwd * d.offset.z;
        glm::vec3 goal = d.target;
        if (forming && d.position.y < leader.y - 6.0f) goal = glm::vec3(d.position.x, leader.y, d.position.z); // decolarea: intai pe verticala

        // TODO (cerinta 3): altitudinea minima (kMinClear deasupra terenului si deasupra obstacolelor de sub
        // drona si din fata ei, la pozitia de peste 1,5 s si 3 s); distanta fata de celelalte drone
        // (separare); ocolirea obstacolelor langa care a ajuns sub varful lor.
        // TODO (cerinta 4): pasarile apropiate imping drona departe (si putin in sus); vantul o deplaseaza
        // (d.position += (d.velocity + wind * kWindDrift) * dt), iar viteza afisata e cea fata de sol.
        glm::vec3 desired = (goal - d.position) * 1.3f + leaderVelocity;
        desired = ClampLength(desired, kMaxSpeed);
        d.accel = ClampLength((desired - d.velocity) * 2.5f, kMaxAccel);
        d.velocity += d.accel * dt;
        d.position += d.velocity * dt;
        d.groundSpeed = glm::length(d.velocity);

        // orientarea: spre directia de mers; inclinata in fata dupa viteza si in lateral dupa viraj
        const glm::vec2 hvel(d.velocity.x, d.velocity.z);
        if (glm::length(hvel) > 1.5f) {
            const float want = std::atan2(-hvel.x, -hvel.y);
            float diff = want - d.yaw;
            diff = std::atan2(std::sin(diff), std::cos(diff));
            d.yaw += diff * std::min(1.0f, dt * 3.0f);
        }
        const glm::vec3 f(-std::sin(d.yaw), 0.0f, -std::cos(d.yaw)), r(std::cos(d.yaw), 0.0f, -std::sin(d.yaw));
        d.pitch = glm::mix(d.pitch, glm::clamp(-(glm::dot(d.velocity, f) * 0.018f + glm::dot(d.accel, f) * 0.03f), -0.45f, 0.45f), std::min(1.0f, dt * 4.0f));
        d.roll = glm::mix(d.roll, glm::clamp(-glm::dot(d.accel, r) * 0.04f, -0.45f, 0.45f), std::min(1.0f, dt * 4.0f));
        d.rotorSpeed = glm::mix(d.rotorSpeed, 70.0f + glm::length(d.accel) * 2.0f, std::min(1.0f, dt * 2.0f));
        d.rotor += d.rotorSpeed * dt;

        // TODO (cerinta 3): coliziunile cu terenul, cladirile si copacii (obstacles[i].Contains) si intre
        // drone doboara drona: alive = false, cade (gravitatie, se rostogoleste: d.spin), iar la sol se
        // opreste (crashed), cu sunetul explozie.wav. Cauza apare in panou. TODO (cerinta 4): si cu pasarile.
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 4: pasarile (stol "boids") si vantul

    void InitBirds()
    {
        std::uint32_t rng = 4242;
        for (int i = 0; i < kBirds; ++i) {
            Bird b;
            b.flock = i % 2;
            const glm::vec2 c = b.flock == 0 ? glm::vec2(-60.0f, 0.0f) : glm::vec2(80.0f, 80.0f);
            b.position = {c.x + (Random01(rng) - 0.5f) * 20.0f, 45.0f + Random01(rng) * 10.0f, c.y + (Random01(rng) - 0.5f) * 20.0f};
            b.velocity = glm::vec3(Random01(rng) - 0.5f, 0.0f, Random01(rng) - 0.5f) * 10.0f;
            b.phase = Random01(rng) * 6.28f;
            birds.push_back(b);
        }
    }

    glm::vec3 FlockGoal(int flock, float t) const // fiecare stol da ocol unei zone, la altitudinea dronelor
    {
        const float a = t * (flock == 0 ? 0.05f : -0.04f) + static_cast<float>(flock) * 2.0f;
        const glm::vec2 c = flock == 0 ? glm::vec2(-80.0f, 40.0f) : glm::vec2(60.0f, 40.0f);
        const float r = flock == 0 ? 110.0f : 130.0f;
        const glm::vec2 p = c + glm::vec2(std::cos(a), std::sin(a)) * r;
        return {p.x, terrain.HeightAt(p.x, p.y) + 26.0f + 10.0f * std::sin(t * 0.13f + static_cast<float>(flock)), p.y};
    }

    void UpdateBirds(float dt, float t)
    {
        // Deocamdata pasarile zboara in cerc in jurul tintei stolului, fiecare cu decalajul ei.
        // Extindere: stolul "boids" (coeziune, aliniere, separare) si vantul care le impinge.
        for (std::size_t i = 0; i < birds.size(); ++i) {
            Bird& b = birds[i];
            const float a = t * 0.6f + static_cast<float>(i) * 0.5f;
            const glm::vec3 goal = FlockGoal(b.flock, t) + glm::vec3(std::cos(a) * 10.0f, std::sin(a * 1.3f) * 3.0f, std::sin(a) * 10.0f);
            const glm::vec3 v = (goal - b.position) * 1.5f;
            b.velocity = glm::length(v) > 0.5f ? v : b.velocity;
            b.position += b.velocity * dt;
        }
    }

    void UpdateWind(float dt, float t)
    {
        if (variableWind) windAngle += dt * 0.05f * std::sin(t * 0.07f);
        const float gust = 1.0f + 0.35f * std::sin(t * 0.7f) + 0.2f * std::sin(t * 1.9f + 1.0f);
        wind = glm::vec3(std::cos(windAngle), 0.0f, std::sin(windAngle)) * windStrength * gust;
    }

    // ---------------------------------------------------------------------------------------------

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        const float t = static_cast<float>(Time());
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_ENTER)) StartMission();
            if (in.WasKeyPressed(GLFW_KEY_N)) {
                NewMission();
                DemoRoute();
            }
            if (in.WasKeyPressed(GLFW_KEY_TAB)) selected = (selected + 1) % kDrones;
            if (in.WasKeyPressed(GLFW_KEY_T)) TopView();
            // TODO (cerinta 5): tastele pentru formatie (F), traseul vizibil (P) si pauza (Spatiu), pe langa butoane
        }
        UpdateDrawing(in);

        // simularea in pasi mici (cel mult 25 ms)
        const int steps = static_cast<int>(std::ceil(dt / 0.025f));
        for (int k = 0; k < steps; ++k) {
            const float sdt = dt / static_cast<float>(steps);
            UpdateWind(sdt, t);
            UpdateBirds(sdt, t);
            if (phase == Phase::Flying) {
                missionTime += sdt;
                UpdateFormation(sdt);
                UpdateLeader(sdt);
            }
            for (auto& d : drones) UpdateDrone(d, sdt);
        }
        if (routeMesh && phase == Phase::Flying && leaderS - routeMeshS > 6.0f) RebuildRouteMesh();
        UpdateTreeInstances(t);

        // camera: libera (WASD + click dreapta), din spatele grupului, sau din drona selectata (C)
        glm::mat4 target = DroneMatrix(drones[static_cast<std::size_t>(selected)]);
        if (rig.mode == CameraRig::Mode::Follow && phase != Phase::Plan && phase != Phase::Ready) {
            const glm::vec3 z(-leaderDir.x, 0.0f, -leaderDir.y);
            target = Basis(glm::cross(kUp, z), kUp, z, leader);
        }
        rig.Update(in, dt, target);
        audio.SetListener(camera);

        glm::vec3 center(0.0f);
        float speed = 0.0f;
        int flying = 0;
        for (const auto& d : drones) {
            if (!d.alive || d.landed) continue;
            center += d.position;
            speed += d.groundSpeed;
            ++flying;
        }
        if (flying > 0) {
            center /= static_cast<float>(flying);
            speed /= static_cast<float>(flying);
            audio.SetPosition(rotorVoice, center);
        }
        audio.SetVolume(rotorVoice, flying > 0 ? 0.3f + 0.04f * static_cast<float>(flying) : 0.0f);
        audio.SetPitch(rotorVoice, 0.9f + speed * 0.02f);
        audio.SetVolume(windVoice, 0.1f + 0.05f * glm::length(wind));
        glm::vec3 flock(0.0f);
        for (const auto& b : birds) flock += b.position;
        audio.SetPosition(birdVoice, flock / static_cast<float>(birds.size()));
        bannerTime = std::max(0.0f, bannerTime - dt);
    }

    void TopView()
    {
        rig.mode = CameraRig::Mode::Free;
        camera.SetPosition({0.0f, 380.0f, 330.0f});
        camera.LookAt({-30.0f, 0.0f, 20.0f});
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea

    static glm::mat4 DroneMatrix(const Drone& d)
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), d.position);
        m = glm::rotate(m, d.yaw, kUp);
        if (d.falling || d.crashed) {
            m = glm::rotate(m, d.spin.x, glm::vec3(1, 0, 0));
            m = glm::rotate(m, d.spin.z, glm::vec3(0, 0, 1));
        }
        m = glm::rotate(m, d.pitch, glm::vec3(1, 0, 0));
        m = glm::rotate(m, d.roll, glm::vec3(0, 0, 1));
        return glm::scale(m, glm::vec3(kDroneScale)); // drona e desenata putin mai mare, sa se vada de departe
    }

    void UpdateInstances(float t)
    {
        const auto& shown = drones;
        std::vector<glm::mat4> body, props;
        std::vector<glm::vec4> bodyColor, propColor;
        for (const auto& d : shown) {
            const glm::mat4 m = DroneMatrix(d);
            body.push_back(m);
            bodyColor.push_back(d.crashed ? d.color * glm::vec4(0.25f, 0.25f, 0.25f, 1.0f) : d.color);
            for (int k = 0; k < 4; ++k) {
                const float x = (k & 1) ? 0.45f : -0.45f, z = (k & 2) ? 0.45f : -0.45f;
                const float dir = (k == 0 || k == 3) ? 1.0f : -1.0f;
                props.push_back(glm::rotate(glm::translate(m, {x, 0.13f, z}), d.rotor * dir + static_cast<float>(k), kUp));
                propColor.push_back(glm::vec4(1.0f));
            }
        }
        droneInstances.Set(body, bodyColor);
        propInstances.Set(props, propColor);

        std::vector<glm::mat4> bodies, wings;
        std::vector<glm::vec4> bc, wc;
        for (const auto& b : birds) {
            const glm::vec3 z = -glm::normalize(b.velocity);
            const glm::vec3 x = glm::normalize(glm::cross(kUp, z));
            const glm::mat4 m = Basis(x, glm::cross(z, x), z, b.position) * glm::scale(glm::mat4(1.0f), glm::vec3(1.6f));
            const float flap = std::sin(t * 11.0f + b.phase) * 0.6f;
            bodies.push_back(m);
            bc.push_back(glm::vec4(1.0f));
            wings.push_back(glm::rotate(glm::translate(m, {0.07f, 0.03f, 0.0f}), flap, glm::vec3(0, 0, 1)));
            wings.push_back(glm::scale(m, glm::vec3(-1.0f, 1.0f, 1.0f)) * glm::rotate(glm::translate(glm::mat4(1.0f), {0.07f, 0.03f, 0.0f}), flap, glm::vec3(0, 0, 1)));
            wc.push_back(glm::vec4(1.0f));
            wc.push_back(glm::vec4(1.0f));
        }
        birdInstances.Set(bodies, bc);
        wingInstances.Set(wings, wc);
    }

    glm::mat4 SockMatrix() const // maneca de vant: se intinde dupa vant
    {
        const float s = glm::clamp(glm::length(wind) / 10.0f, 0.15f, 1.0f);
        const float a = std::atan2(-wind.x, -wind.z);
        glm::mat4 m = glm::translate(glm::mat4(1.0f), sockPole + glm::vec3(0.0f, 5.6f, 0.0f));
        m = glm::rotate(m, a + glm::pi<float>(), kUp);
        m = glm::rotate(m, -(1.0f - s) * 1.2f, glm::vec3(1, 0, 0));
        return m;
    }

    void DrawWorld()
    {
        lit.Draw(*terrainMesh, glm::mat4(1.0f), Material{.texture = &grass, .uvScale = glm::vec2(90.0f), .specular = 0.05f});
        lit.Draw(*villageMesh, glm::mat4(1.0f), Material{.texture = &facade, .specular = 0.15f, .vertexColor = true});
        lit.Draw(*padMesh, glm::mat4(1.0f), Material{.texture = &padTexture, .specular = 0.1f});
        lit.Draw(*poleMesh, glm::translate(glm::mat4(1.0f), sockPole), Material{.color = {0.7f, 0.7f, 0.72f, 1.0f}, .specular = 0.6f});
        lit.Draw(*sockMesh, SockMatrix(), Material{.color = {1.0f, 0.45f, 0.1f, 1.0f}, .emissive = {0.15f, 0.05f, 0.0f}});
        for (int k = 0; k < 2; ++k) lit.DrawInstanced(*treeMeshes[k], treeInstances[k], Material{.texture = &atlas, .specular = 0.05f, .vertexColor = true});
        lit.DrawInstanced(*droneMesh, droneInstances, Material{.texture = &atlas, .shininess = 48.0f, .specular = 0.6f, .vertexColor = true});
        lit.DrawInstanced(*propMesh, propInstances, Material{.texture = &atlas, .specular = 0.3f});
        lit.DrawInstanced(*birdMesh, birdInstances, Material{.texture = &atlas, .specular = 0.05f});
        lit.DrawInstanced(*wingMesh, wingInstances, Material{.texture = &atlas, .specular = 0.05f});
    }

    void DrawOverlays()
    {
        // traseul (P il ascunde), liderul virtual si punctul de sub mouse
        if (routeMesh && showRoute) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            lit.Draw(*routeMesh, glm::mat4(1.0f), Material{.vertexColor = true, .unlit = true, .fog = false});
            if (phase == Phase::Flying)
                lit.Draw(*markerMesh, glm::scale(glm::translate(glm::mat4(1.0f), leader), glm::vec3(0.35f)), Material{.color = {1.0f, 0.9f, 0.2f, 0.6f}, .emissive = {0.6f, 0.5f, 0.1f}, .unlit = true});
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
        if (hover && (phase == Phase::Plan || phase == Phase::Ready))
            lit.Draw(*markerMesh, glm::scale(glm::translate(glm::mat4(1.0f), *hover), glm::vec3(1.5f)), Material{.color = {1.0f, 0.3f, 0.2f, 1.0f}, .emissive = {1.5f, 0.3f, 0.1f}, .unlit = true});
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        UpdateInstances(t);
        env = DayNight(hours, 0.0f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights(LightSet{});
        // TODO (cerintele comune): umbrele soarelui (shadow mapping) pe teren, cladiri, copaci, drone si pasari.
        frame->Upload();

        // TODO (cerinta 5): camera fiecarei drone: scena randata intr-o textura (gl::Framebuffer mic, de
        // exemplu 192 x 128), din drona (sub bot, privind in fata si putin in jos), cate cateva drone pe cadru.
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawWorld();
        sky.Draw(env, t, cloudCover);
        DrawOverlays();
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 5: panoul de control si tabla dronelor (cu imaginea fiecarei camere)

    void OnGui() override
    {
        static const char* kPhase[] = {"desenati traseul", "gata de start", "in zbor", "indeplinita", "esuata"};
        char line[200];
        std::snprintf(line, sizeof line, "misiune: %s   active: %d/%d   formatie: %s   vant %.1f m/s   camera: %s", kPhase[static_cast<int>(phase)], ActiveCount(), kDrones,
                      kFormationNames[static_cast<int>(formation)], glm::length(wind), rig.ModeName());
        Hud("Proiect 27 - Misiuni cu drone",
            {"Enter: start   N: misiune noua (traseul de proba)   Tab: drona urmatoare   T: vedere de sus",
             "WASD + click dreapta: camera libera   C: camera (libera / dupa grup / din drona)", line});
        if (bannerTime > 0.0f) HudBanner(banner, {1.0f, 0.9f, 0.4f, std::min(1.0f, bannerTime)});

        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 300.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(290.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Misiune");
        audio.Gui();
        // TODO (cerinta 5): panoul de control: butoanele "Misiune noua" si "Start", butoanele formatiilor,
        // toggle-ul traseului (showRoute), vantul (taria, directia) si tabla dronelor: pentru fiecare drona
        // starea (activa / inactiva si cauza), viteza si imaginea camerei ei (ImGui::Image cu textura
        // framebuffer-ului; v e intors: uv0 = (0, 1), uv1 = (1, 0)). Click pe o imagine selecteaza drona.
        ImGui::Text("traseu %.0f m   parcurs %.0f m   timp %.0f s", route.Length(), leaderS, missionTime);
        ImGui::SliderFloat("ora", &hours, 6.0f, 19.0f, "%.1f");
        ImGui::SliderFloat("nori", &cloudCover, 0.0f, 1.0f, "%.2f");
        ImGui::End();
    }

    struct Tree {
        glm::vec3 position;
        int kind;
        float scale, phase;
        glm::vec4 color;
    };

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    struct { int rotors = -1, wind = -1, birds = -1; } sounds;
    int rotorVoice = -1, windVoice = -1, birdVoice = -1;
    Environment env;

    Heightfield terrain;
    gl::Texture2D grass, facade, padTexture, atlas;
    std::optional<Mesh> terrainMesh, villageMesh, padMesh, droneMesh, propMesh, birdMesh, wingMesh, markerMesh, poleMesh, sockMesh, routeMesh;
    std::array<std::optional<Mesh>, 2> treeMeshes;
    InstanceBuffer droneInstances, propInstances, birdInstances, wingInstances;
    std::array<InstanceBuffer, 2> treeInstances;
    glm::vec3 sockPole{0.0f};

    std::vector<Obstacle> obstacles;
    std::vector<Tree> trees;
    std::vector<Bird> birds;
    std::array<Drone, kDrones> drones;

    Phase phase = Phase::Plan;
    Formation formation = Formation::Line;
    std::vector<glm::vec2> drawn;
    Route route;
    float routeMeshS = 0.0f;
    bool drawing = false;
    std::optional<glm::vec3> hover;
    glm::vec3 leader{0.0f}, leaderVelocity{0.0f};
    glm::vec2 leaderDir{0.0f, -1.0f};
    float leaderS = 0.0f;
    bool forming = false;
    float formTime = 0.0f, missionTime = 0.0f;

    glm::vec3 wind{0.0f};
    float windStrength = 4.0f, windAngle = 0.6f;
    bool variableWind = true;
    bool showRoute = true;
    float hours = 15.5f, cloudCover = 0.45f;
    int selected = 0;
    std::string banner;
    float bannerTime = 0.0f;

    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static DroneApp app;
    return app.Run();
}
