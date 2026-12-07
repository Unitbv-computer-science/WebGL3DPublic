// Proiect 17 - Karting la Prejmer (cod de baza)
//
// Un circuit de karting (spline inchis, cca 1 km) pe campia de langa Prejmer, cu relieful real din jur (SRTM) si
// biserica fortificata ca reper. Sunt gata: terenul, decorul (tribuna cu public, portalul de start cu semaforul,
// satul, copacii), esantionarea pistei (pozitie, tangenta, dreapta, curbura, viteza maxima), karturile
// (desenarea, grila de start, semaforul, turul si clasamentul), camerele din spate / TV / libera, sunetul.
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

// Pista: puncte de control (x, z in metri; -Z = nord). Linia de start e pe dreapta lunga de la sud (spre est).
const std::vector<glm::vec3> kTrackPoints = {
    {-80, 0, 60}, {0, 0, 60}, {80, 0, 60}, {120, 0, 50}, {135, 0, 20}, {120, 0, -5}, {90, 0, -10}, {70, 0, -30},
    {80, 0, -60}, {115, 0, -75}, {140, 0, -100}, {125, 0, -130}, {90, 0, -135}, {40, 0, -110}, {0, 0, -120},
    {-30, 0, -145}, {-70, 0, -135}, {-85, 0, -100}, {-60, 0, -70}, {-20, 0, -60}, {0, 0, -30}, {-30, 0, 0},
    {-80, 0, 5}, {-115, 0, 20}, {-115, 0, 50}};
const glm::vec2 kStartPoint(0.0f, 60.0f);
const glm::vec2 kTrackCenter(12.0f, -40.0f), kTrackHalfSize(150.0f, 125.0f);
const glm::vec3 kChurch(260.0f, 0.0f, -290.0f);
const glm::vec3 kStand(0.0f, 0.0f, 72.0f); // tribuna, la sud de linia de start

constexpr float kTrackHalf = 4.0f;  // jumatatea latimii asfaltului
constexpr float kKerb = 1.2f;       // latimea bordurilor
constexpr float kRail = 8.9f;       // parapetul (de la axa pistei)
constexpr float kTyres = 8.4f;      // zidurile de anvelope din viraje
constexpr float kLimit = 7.4f;      // cat se poate departa centrul kartului de axa (coliziunea cu parapetul)
constexpr int kLaps = 5;
constexpr int kKarts = 6;           // jucatorul + 5 adversari

// Fizica kartului (kart + pilot ~165 kg).
constexpr float kMass = 165.0f;
constexpr float kEngineForce = 2000.0f; // N
constexpr float kDrag = 3.2f;           // rezistenta aerului: F = kDrag * v^2 => viteza maxima ~25 m/s
constexpr float kBrake = 10.0f;         // m/s^2
constexpr float kWheelBase = 1.05f;
constexpr float kGrip = 14.0f;          // acceleratia laterala maxima pe asfalt (m/s^2)
constexpr float kTopSpeed = 25.0f;

float Cross2(glm::vec2 a, glm::vec2 b) { return a.x * b.y - a.y * b.x; }
glm::vec3 To3(glm::vec2 p, float y = 0.0f) { return {p.x, y, p.y}; }
float Hash1(float x) { return glm::fract(std::sin(x * 91.7f) * 43758.55f); }

struct Controls {
    float throttle = 0.0f, brake = 0.0f, steer = 0.0f; // steer: -1 stanga .. 1 dreapta
    bool handbrake = false;
};

struct Kart {
    glm::vec2 pos{0.0f}, vel{0.0f};
    float yaw = 0.0f, yawRate = 0.0f, steer = 0.0f; // steer: unghiul rotilor din fata (rad)
    float wheelSpin = 0.0f, slip = 0.0f, latAcc = 0.0f, lonAcc = 0.0f, speed = 0.0f;
    Controls in;
    bool ai = false, offTrack = false, skidding = false;
    glm::vec4 color{1.0f};
    const char* name = "";
    // pe pista
    int idx = 0, rel = 0, lap = 0;
    bool started = false, halfway = false, finished = false;
    float lapTime = 0.0f, lastLap = 0.0f, bestLap = 0.0f, raceTime = 0.0f;
    // AI
    float lane = 0.0f, laneTarget = 0.0f, laneTimer = 0.0f, skill = 1.0f;
    // efecte
    int voice = -1;
    glm::vec2 lastMark[2]{};
    bool marking = false;
    float hitCooldown = 0.0f;

    glm::vec2 Fwd() const { return {-std::sin(yaw), -std::cos(yaw)}; }
    glm::vec2 Right() const { return {std::cos(yaw), -std::sin(yaw)}; }
    glm::mat4 Model() const { return glm::rotate(glm::translate(glm::mat4(1.0f), To3(pos)), yaw, kUp); }
    // caroseria se inclina putin: in fata la acceleratie, in lateral in viraje
    glm::mat4 Body() const
    {
        return glm::rotate(glm::rotate(Model(), glm::clamp(lonAcc * 0.003f, -0.03f, 0.03f), glm::vec3(1, 0, 0)),
                           glm::clamp(latAcc * 0.004f, -0.06f, 0.06f), glm::vec3(0, 0, 1));
    }
    float Progress(int n) const { return started ? static_cast<float>(lap * n + rel) : static_cast<float>(rel - n); }
};

std::string LapString(float t)
{
    if (t <= 0.0f) return "--:--.---";
    char b[32];
    const int m = static_cast<int>(t / 60.0f);
    std::snprintf(b, sizeof b, "%d:%06.3f", m, t - static_cast<float>(m) * 60.0f);
    return b;
}

} // namespace

class KartingApp : public Application {
public:
    KartingApp() : Application({.title = "Proiect 17 - Karting la Prejmer"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(17, 256);
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->AddFontDefault();
        ImFontConfig cfg;
        cfg.SizePixels = 26.0f;
        bigFont = io.Fonts->AddFontDefault(&cfg);

        atlas = LoadTexture(Asset("kart.png"));
        asphalt = LoadTexture(Asset("asfalt.png"));
        kerbTexture = LoadTexture(Asset("bordura.png"));
        grass = LoadTexture(Asset("iarba.png"));
        checker = LoadTexture(Asset("start.png"));
        auto mesh = [&](const char* name) { return std::make_unique<Mesh>(LoadObj(Asset(name))); };
        kartMesh = mesh("kart.obj");
        wheelMesh = mesh("roata.obj");
        steeringMesh = mesh("volan.obj");
        driverMesh = mesh("pilot.obj");
        tyreMesh = mesh("cauciucuri.obj");
        standMesh = mesh("tribuna.obj");
        gantryMesh = mesh("portal.obj");
        lampMesh = mesh("lumina.obj");
        churchMesh = mesh("biserica.obj");
        treeMesh = mesh("copac.obj");
        boxMesh.emplace(geometry::Box(1.0f, 1.0f, 1.0f));
        roofMesh.emplace(shapes::Transformed(shapes::Cone(0.75f, 1.0f, 4), glm::rotate(glm::mat4(1.0f), glm::quarter_pi<float>(), kUp)));
        for (InstanceBuffer* b : {&railInstances, &crowdInstances, &houseInstances}) b->Attach(*boxMesh);
        tyreInstances.Attach(*tyreMesh);
        treeInstances.Attach(*treeMesh);
        roofInstances.Attach(*roofMesh);

        BuildTerrain();
        BuildTrack();
        BuildScenery();

        camera.nearPlane = 0.05f;
        camera.farPlane = 25000.0f;
        rig.mode = CameraRig::Mode::Free;
        rig.controller.moveSpeed = 30.0f;

        // Sunetul: motoarele (jucatorul in stereo, adversarii 3D, pitch dupa viteza), derapajul, loviturile,
        // semaforul, finalul, multimea din tribuna (3D), vantul (dupa viteza), pasarile.
        audio.Init();
        sounds.engine = audio.Load(Asset("sunete/motor.wav"));
        sounds.squeal = audio.Load(Asset("sunete/derapaj.wav"));
        sounds.hit = audio.Load(Asset("sunete/lovitura.wav"));
        sounds.beep = audio.Load(Asset("sunete/start.wav"));
        sounds.finish = audio.Load(Asset("sunete/final.wav"));
        sounds.wind = audio.Load(Asset("sunete/vant.wav"));
        sounds.birds = audio.Load(Asset("sunete/pasari.wav"));
        sounds.crowd = audio.Load(Asset("sunete/multime.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        voices.squeal = audio.Play(sounds.squeal, 0.0f, 1.0f, true);
        voices.wind = audio.Play(sounds.wind, 0.05f, 1.0f, true);
        voices.birds = audio.Play(sounds.birds, 0.25f, 1.0f, true);
        voices.crowd = audio.Play3D(sounds.crowd, kStand + glm::vec3(0.0f, 3.0f, 3.0f), 0.9f, 1.0f, true, 15.0f);

        ResetRace();
        glEnable(GL_DEPTH_TEST);
    }

    // ---------------------------------------------------------------------------------------------
    // Lumea: relieful SRTM (aplatizat sub circuit), pista, decorul

    void BuildTerrain()
    {
        terrain = Heightfield::FromPng16(Asset("relief.png"), 78.125f);
        const float base = terrain.HeightAt(kTrackCenter.x, kTrackCenter.y);
        for (int z = 0; z < terrain.Depth(); ++z)
            for (int x = 0; x < terrain.Width(); ++x) terrain.At(x, z) -= base;
        terrain.Flatten(kTrackCenter, kTrackHalfSize, 0.0f, 300.0f);
        terrain.UpdateRange();
        MeshData data = terrain.BuildMesh();
        // culorile: campia (iarba si parcele de culturi), padurea pe pante, pajistile alpine, stanca
        for (Vertex& v : data.vertices) {
            const glm::vec3 p = v.position;
            const float slope = 1.0f - v.normal.y;
            const glm::vec2 field(std::floor(p.x / 180.0f), std::floor(p.z / 260.0f));
            const float h = Hash1(field.x * 13.1f + field.y * 7.7f);
            glm::vec3 c = glm::vec3(0.36f, 0.5f, 0.2f);
            if (glm::length(glm::vec2(p.x, p.z) - kTrackCenter) > 380.0f && p.y < 120.0f)
                c = h < 0.3f ? glm::vec3(0.62f, 0.56f, 0.3f) : h < 0.55f ? glm::vec3(0.45f, 0.52f, 0.22f) : h < 0.7f ? glm::vec3(0.4f, 0.32f, 0.22f) : c;
            const float forest = glm::smoothstep(0.04f, 0.12f, slope) * glm::smoothstep(60.0f, 200.0f, p.y);
            c = glm::mix(c, glm::vec3(0.13f, 0.25f, 0.12f), forest);
            c = glm::mix(c, glm::vec3(0.45f, 0.5f, 0.3f), glm::smoothstep(1050.0f, 1200.0f, p.y) * (1.0f - glm::smoothstep(0.25f, 0.4f, slope)));
            c = glm::mix(c, glm::vec3(0.5f, 0.48f, 0.45f), glm::smoothstep(0.35f, 0.55f, slope) * glm::smoothstep(700.0f, 900.0f, p.y));
            v.color = glm::vec4(c, 1.0f);
        }
        terrainMesh.emplace(data);
    }

    // Esantioneaza spline-ul la ~1 m: pozitia, tangenta, dreapta, curbura (cu semn: + = viraj la dreapta)
    // si viteza maxima (din acceleratia laterala maxima si distanta de franare pana la virajul urmator).
    void BuildTrack()
    {
        track = Spline(kTrackPoints, true);
        n = static_cast<int>(track.Length());
        ds = track.Length() / static_cast<float>(n);
        cp.resize(n), tg.resize(n), rt.resize(n), curv.resize(n), vmax.resize(n);
        for (int i = 0; i < n; ++i) {
            const float s = static_cast<float>(i) * ds;
            const glm::vec3 p = track.PositionAt(s), t = glm::normalize(track.TangentAt(s));
            cp[i] = {p.x, p.z};
            tg[i] = glm::normalize(glm::vec2(t.x, t.z));
            rt[i] = {-tg[i].y, tg[i].x};
        }
        for (int i = 0; i < n; ++i) {
            const glm::vec2 a = tg[Wrap(i - 3)], b = tg[Wrap(i + 3)];
            curv[i] = glm::dot(b - a, rt[i]) / (6.0f * ds);
            vmax[i] = std::min(kTopSpeed, std::sqrt(kGrip * 0.85f / std::max(std::abs(curv[i]), 1e-4f)));
        }
        for (int pass = 0; pass < 2; ++pass) // franarea: v^2 = v_urm^2 + 2 a d (pe cerc, de doua ori)
            for (int i = n - 1; i >= 0; --i) vmax[i] = std::min(vmax[i], std::sqrt(vmax[Wrap(i + 1)] * vmax[Wrap(i + 1)] + 2.0f * 8.0f * ds));
        startIdx = Nearest(kStartPoint, 0, 0, n);

        asphaltMesh.emplace(Strip(-kTrackHalf, kTrackHalf, 0.0f, 8.0f, 8.0f));
        // TODO (cerinta 1): bordurile (kerbMesh): doua fasii Strip de latime kKerb, la marginile asfaltului
        // (textura bordura.png se repeta la 4 m).
        // linia de start (tabla de sah) si casutele grilei
        MeshData line;
        const glm::vec2 c = cp[startIdx], f = tg[startIdx], r = rt[startIdx];
        AddQuad(line, c, f, r, kTrackHalf, 0.6f, {0.0f, 0.0f, 8.0f, 1.2f});
        for (int k = 0; k < kKarts; ++k) {
            const auto [gp, gyaw] = GridSlot(k);
            const glm::vec2 gf{-std::sin(gyaw), -std::cos(gyaw)}, gr{std::cos(gyaw), -std::sin(gyaw)};
            AddQuad(line, gp - gf * 1.2f, gf, gr, 0.75f, 0.06f, {0.27f, 0.02f, 0.48f, 0.23f}); // linia alba (dintr-un patrat alb al texturii)
        }
        startMesh.emplace(line);
    }

    int Wrap(int i) const { return (i % n + n) % n; }

    // Cerinta 1: fasia dintre distantele laterale a si b (de la axa pistei), la inaltimea y; u pe latime, v pe lungime.
    MeshData Strip(float a, float b, float y, float uLength, float vLength) const
    {
        // TODO (cerinta 1): pentru fiecare esantion i = 0..n (ultimul = primul, pista e inchisa) doua varfuri:
        // cp[i] + rt[i] * a si cp[i] + rt[i] * b (inaltimea y), cu normala in sus si coordonatele de textura
        // ((off - a) / uLength, i * ds / vLength); apoi cate doua triunghiuri intre esantioanele vecine.
        // Deocamdata: o panglica centrata, de latimea b - a.
        (void)uLength;
        return track.BuildRibbon(b - a, ds, vLength, y);
    }

    static void AddQuad(MeshData& d, glm::vec2 c, glm::vec2 f, glm::vec2 r, float halfW, float halfL, glm::vec4 uv)
    {
        const auto base = static_cast<std::uint32_t>(d.vertices.size());
        const glm::vec2 corners[4] = {c - r * halfW - f * halfL, c + r * halfW - f * halfL, c + r * halfW + f * halfL, c - r * halfW + f * halfL};
        const glm::vec2 uvs[4] = {{uv.x, uv.y}, {uv.z, uv.y}, {uv.z, uv.w}, {uv.x, uv.w}};
        for (int k = 0; k < 4; ++k) {
            Vertex v;
            v.position = To3(corners[k]);
            v.texCoords = uvs[k];
            v.normal = kUp;
            d.vertices.push_back(v);
        }
        d.indices.insert(d.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }

    // Cel mai apropiat esantion al pistei de p, cautat de la hint - back la hint + fwd.
    int Nearest(glm::vec2 p, int hint, int back, int fwd) const
    {
        int best = hint;
        float bestD = 1e30f;
        for (int k = -back; k <= fwd; ++k) {
            const int i = Wrap(hint + k);
            const float d = glm::dot(p - cp[i], p - cp[i]);
            if (d < bestD) bestD = d, best = i;
        }
        return best;
    }

    // Pozitia de start k: doua coloane decalate, in spatele liniei.
    std::pair<glm::vec2, float> GridSlot(int k) const
    {
        const int i = Wrap(startIdx - 5 - static_cast<int>(static_cast<float>(k) * 4.0f / ds));
        const glm::vec2 p = cp[i] + rt[i] * (k % 2 == 0 ? -1.8f : 1.8f);
        return {p, std::atan2(-tg[i].x, -tg[i].y)};
    }

    void BuildScenery()
    {
        std::uint32_t rng = 17;
        // parapetul: segmente de 2 m pe ambele parti; zidurile de anvelope la exteriorul virajelor
        std::vector<glm::mat4> rails, tyres;
        // TODO (cerinta 1): parapetul: la fiecare 2 m, pe ambele parti, la distanta kRail de axa, o cutie
        // (boxMesh) de 0.15 x 0.9 x 2 m rotita dupa tangenta (unghiul atan2(-tg.x, -tg.y)). Zidurile de anvelope:
        // stive (tyreMesh) la 0.62 m una de alta, la distanta kTyres, doar unde |curv| > 1/45, la exteriorul
        // virajului (curv > 0 = viraj la dreapta => exteriorul e in stanga).
        railInstances.Set(rails);
        tyreInstances.Set(tyres);

        // tribuna, publicul (cutii colorate pe trepte), portalul de start
        std::vector<glm::mat4> crowd;
        std::vector<glm::vec4> crowdColors;
        for (int row = 0; row < 6; ++row)
            for (int s = 0; s < 30; ++s) {
                if (Random01(rng) < 0.25f) continue;
                const glm::vec3 p = kStand + glm::vec3(-11.0f + static_cast<float>(s) * 0.76f, 0.6f + static_cast<float>(row) + 0.4f, static_cast<float>(row) * 0.9f + 0.1f);
                crowd.push_back(glm::scale(glm::translate(glm::mat4(1.0f), p), {0.45f, 0.8f, 0.35f}));
                crowdColors.push_back(glm::vec4(0.3f + 0.7f * Random01(rng), 0.3f + 0.6f * Random01(rng), 0.3f + 0.7f * Random01(rng), 1.0f));
            }
        crowdInstances.Set(crowd, crowdColors);
        gantry = glm::rotate(glm::translate(glm::mat4(1.0f), To3(cp[startIdx])), std::atan2(-tg[startIdx].x, -tg[startIdx].y), kUp);

        // satul (case simple, cu acoperis in 4 ape) in jurul bisericii fortificate
        std::vector<glm::mat4> houses, roofs;
        std::vector<glm::vec4> houseColors;
        const glm::vec4 pastel[] = {{0.95f, 0.9f, 0.75f, 1}, {0.85f, 0.9f, 0.95f, 1}, {0.95f, 0.85f, 0.8f, 1}, {0.9f, 0.95f, 0.85f, 1}, {1, 1, 1, 1}};
        for (int k = 0; k < 120; ++k) {
            const float a = Random01(rng) * glm::two_pi<float>(), r = 50.0f + Random01(rng) * 260.0f;
            const glm::vec2 p = glm::vec2(kChurch.x, kChurch.z) + glm::vec2(std::cos(a), std::sin(a)) * r;
            if (glm::distance(cp[Nearest(p, 0, 0, n)], p) < 40.0f) continue;
            const float yaw = std::round(Random01(rng) * 3.0f) * glm::half_pi<float>() + 0.1f;
            const float y = terrain.HeightAt(p.x, p.y);
            const glm::vec3 size(7.0f + 3.0f * Random01(rng), 4.0f, 11.0f + 5.0f * Random01(rng));
            const glm::mat4 base = glm::rotate(glm::translate(glm::mat4(1.0f), {p.x, y, p.y}), yaw, kUp);
            houses.push_back(glm::scale(glm::translate(base, {0.0f, size.y * 0.5f, 0.0f}), size));
            roofs.push_back(glm::scale(glm::translate(base, {0.0f, size.y, 0.0f}), {size.x * 1.15f, 3.5f, size.z * 1.1f}));
            houseColors.push_back(pastel[k % 5]);
        }
        houseInstances.Set(houses, houseColors);
        roofInstances.Set(roofs);

        // copacii: departe de pista, de tribuna si de sat
        std::vector<glm::mat4> trees;
        std::vector<glm::vec4> treeColors;
        while (trees.size() < 650) {
            const glm::vec2 p = kTrackCenter + glm::vec2(Random01(rng) - 0.5f, Random01(rng) - 0.5f) * 1100.0f;
            if (glm::distance(cp[Nearest(p, 0, 0, n)], p) < 16.0f) continue;
            if (glm::distance(p, glm::vec2(kChurch.x, kChurch.z)) < 330.0f) continue;
            if (std::abs(p.x - kStand.x) < 20.0f && std::abs(p.y - kStand.z - 6.0f) < 10.0f) continue;
            const float s = 0.7f + 0.7f * Random01(rng);
            trees.push_back(glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), {p.x, terrain.HeightAt(p.x, p.y), p.y}), Random01(rng) * 6.28f, kUp), glm::vec3(s, s * (0.8f + 0.5f * Random01(rng)), s)));
            treeColors.push_back(glm::vec4(0.75f + 0.4f * Random01(rng), 0.85f + 0.3f * Random01(rng), 0.7f + 0.3f * Random01(rng), 1.0f));
        }
        treeInstances.Set(trees, treeColors);

        // camerele TV: pe stalpi, la exteriorul pistei
        for (int k = 0; k < 7; ++k) {
            const int i = Wrap(startIdx + k * n / 7 + 20);
            const float side = curv[i] > 0.0f ? -1.0f : 1.0f;
            tvSpots.push_back(To3(cp[i] + rt[i] * (side * 16.0f), 6.0f));
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Cursa

    void ResetRace()
    {
        const glm::vec4 colors[kKarts] = {{0.95f, 0.75f, 0.1f, 1}, {0.85f, 0.15f, 0.12f, 1}, {0.15f, 0.35f, 0.9f, 1}, {0.15f, 0.7f, 0.3f, 1}, {0.95f, 0.95f, 0.95f, 1}, {0.6f, 0.2f, 0.75f, 1}};
        const char* names[kKarts] = {"Tu", "Ana", "Mihai", "Ioana", "Radu", "Elena"};
        const int playerSlot = 3; // la mijlocul grilei: adversari si in fata, si in spate
        std::uint32_t rng = 5;
        for (int k = 0; k < kKarts; ++k) {
            Kart& kart = karts[k];
            const int voice = kart.voice;
            kart = Kart{};
            kart.voice = voice;
            const int slot = k == 0 ? playerSlot : (k <= playerSlot ? k - 1 : k);
            const auto [p, yaw] = GridSlot(slot);
            kart.pos = p;
            kart.yaw = yaw;
            kart.idx = Nearest(p, 0, 0, n);
            kart.rel = Wrap(kart.idx - startIdx);
            kart.color = colors[k];
            kart.name = names[k];
            kart.ai = k != 0;
            kart.skill = glm::mix(0.9f, 0.99f, Random01(rng)) * aiLevel;
            kart.lane = kart.laneTarget = glm::dot(p - cp[kart.idx], rt[kart.idx]);
            if (kart.voice < 0 && sounds.engine >= 0)
                kart.voice = k == 0 ? audio.Play(sounds.engine, 0.45f, 0.6f, true) : audio.Play3D(sounds.engine, To3(p), 0.7f, 0.6f, true, 6.0f);
        }
        phase = Phase::Countdown;
        phaseTime = -1.5f;
        lightsOn = 0;
        holdTime = 0.6f + Random01(rng) * 0.9f;
        finishOrder.clear();
        bannerTimer = 0.0f;
        chaseInit = true;
    }

    void UpdateRace(float dt)
    {
        if (phase == Phase::Countdown) {
            phaseTime += dt;
            const int lights = phaseTime < 0.0f ? 0 : std::min(5, static_cast<int>(phaseTime) + 1);
            if (lights != lightsOn) {
                lightsOn = lights;
                audio.Play(sounds.beep, 0.6f, 1.0f);
            }
            if (phaseTime >= 5.0f + holdTime) { // toate se sting: START
                phase = Phase::Racing;
                lightsOn = 0;
                audio.Play(sounds.beep, 0.8f, 1.6f);
                bannerTimer = 1.5f;
                banner = "START!";
            }
        }
        if (bannerTimer > 0.0f) bannerTimer -= dt;
    }

    // ---------------------------------------------------------------------------------------------
    // Fizica: modelul bicicletei + aderenta laterala limitata (frecarea): cand acceleratia laterala ceruta
    // (v * omega) depaseste aderenta, kartul aluneca (derapaj).

    // Cerinta 2: fizica kartului. Cerinta 3: coliziunea cu parapetul.
    void StepKart(Kart& k, float dt)
    {
        const float lateral = glm::dot(k.pos - cp[k.idx], rt[k.idx]);
        k.offTrack = std::abs(lateral) > kTrackHalf + kKerb;
        // TODO (cerinta 2): viteza pe directia kartului (vf) si laterala (vr) din k.vel. Longitudinal: forta
        // motorului (kEngineForce * throttle / kMass), aerul (kDrag * vf^2 / kMass), rularea (mult mai mare pe
        // iarba), franele (kBrake; sub 0.3 m/s frana devine mers inapoi, incet). Directia: unghiul rotilor
        // k.steer tinde spre in.steer * 0.38 / (1 + v / 14), viteza unghiulara tinta = -vf * tan(steer) / kWheelBase.
        // Lateral: frecarea anuleaza vr, dar cel mult cu kGrip * dt (pe iarba si cu frana de mana mai putin):
        // cand viteza laterala nu poate fi anulata, kartul derapeaza (k.slip, k.skidding). Apoi yaw, pos.
        // Deocamdata: fara inertie laterala si fara derapaj.
        float v = glm::dot(k.vel, k.Fwd());
        v = glm::clamp(v + (k.in.throttle * 8.0f - k.in.brake * 10.0f - 0.1f * v) * dt, -3.0f, kTopSpeed);
        k.steer = k.in.steer * 0.3f;
        k.yawRate = -v * std::tan(k.steer) / kWheelBase;
        k.yaw += k.yawRate * dt;
        k.vel = k.Fwd() * v;
        k.pos += k.vel * dt;
        k.speed = v;
        k.wheelSpin += v / 0.14f * dt;
        k.idx = Nearest(k.pos, k.idx, 8, 16);
        // TODO (cerinta 3): distanta laterala fata de axa (dot(pos - cp[idx], rt[idx])); daca depaseste kLimit,
        // kartul e impins inapoi, componenta vitezei spre parapet se inverseaza (ricoseu mic), viteza scade,
        // si se aude lovitura (Hit) daca impactul e puternic.
        k.hitCooldown -= dt;
    }

    void Hit(Kart& k, float strength)
    {
        k.hitCooldown = 0.4f;
        audio.Play3D(sounds.hit, To3(k.pos, 0.5f), std::min(1.0f, strength / 6.0f), 0.9f + 0.2f * Random01(rng), false, 6.0f);
    }

    // Cerinta 3: karturile se ating (doua cercuri de 0.75 m).
    void Collide(Kart& a, Kart& b)
    {
        // TODO (cerinta 3): daca distanta dintre a.pos si b.pos e sub 1.5 m, se despart pe directia normalei, iar
        // daca se apropie, schimba viteza pe normala (mase egale, restitutie ~0.3); Hit la impact puternic.
        (void)a;
        (void)b;
    }

    void UpdateLap(Kart& k, int oldRel, float dt)
    {
        k.rel = Wrap(k.idx - startIdx);
        if (k.started && !k.finished) k.lapTime += dt, k.raceTime += dt;
        if (std::abs(k.rel - n / 2) < 25) k.halfway = true;
        if (oldRel > n - 40 && k.rel < 40) { // a trecut linia de start
            if (!k.started) {
                k.started = true;
                k.lapTime = 0.0f;
            } else if (k.halfway) {
                CompleteLap(k);
            }
            k.halfway = false;
        } else if (oldRel < 40 && k.rel > n - 40 && k.started) {
            k.halfway = false; // a dat inapoi peste linie
        }
    }

    void CompleteLap(Kart& k)
    {
        const bool player = &k == &karts[0];
        k.lastLap = k.lapTime;
        const bool best = k.bestLap <= 0.0f || k.lapTime < k.bestLap;
        if (best) k.bestLap = k.lapTime;
        k.lapTime = 0.0f;
        if (!practice && !k.finished && ++k.lap >= kLaps) {
            k.finished = true;
            finishOrder.push_back(static_cast<int>(&k - karts.data()));
            if (player) {
                audio.Play(sounds.finish, 0.8f);
                banner = "FINAL!  Locul " + std::to_string(finishOrder.size());
                bannerTimer = 4.0f;
            }
        } else if (player) {
            banner = std::string(best ? "Cel mai bun tur  " : "Tur  ") + LapString(k.lastLap);
            bannerTimer = 2.5f;
            if (practice) ++k.lap;
        }
    }

    // ---------------------------------------------------------------------------------------------
    // AI: urmarire "pure pursuit" a unui punct de pe pista (cu o banda laterala proprie) si viteza tinta din
    // tabelul vmax (curbura + franare), scalata cu indemanarea; depaseste schimband banda.

    // Extindere (vezi README): adversarii AI. Deocamdata stau pe grila.
    void DriveAI(Kart& k, int self, float dt)
    {
        (void)self;
        (void)dt;
        k.in = Controls{};
    }

    // Comenzile jucatorului: tastatura (sagetile / WASD, Spatiu = frana de mana) si gamepad-ul.
    void ReadPlayer(const Input& in, float dt)
    {
        Controls c;
        float steer = 0.0f;
        if (!in.GuiWantsKeyboard()) {
            c.throttle = (in.IsKeyDown(GLFW_KEY_W) || in.IsKeyDown(GLFW_KEY_UP)) ? 1.0f : 0.0f;
            c.brake = (in.IsKeyDown(GLFW_KEY_S) || in.IsKeyDown(GLFW_KEY_DOWN)) ? 1.0f : 0.0f;
            steer = ((in.IsKeyDown(GLFW_KEY_D) || in.IsKeyDown(GLFW_KEY_RIGHT)) ? 1.0f : 0.0f) - ((in.IsKeyDown(GLFW_KEY_A) || in.IsKeyDown(GLFW_KEY_LEFT)) ? 1.0f : 0.0f);
            c.handbrake = in.IsKeyDown(GLFW_KEY_SPACE);
        }
        // tastatura: volanul se roteste treptat (si revine), nu instantaneu
        if (steer != 0.0f) keySteer = glm::clamp(keySteer + steer * 3.5f * dt, -1.0f, 1.0f);
        else keySteer -= glm::clamp(keySteer, -5.0f * dt, 5.0f * dt);
        c.steer = keySteer;
        ReadGamepad(c);
        karts[0].in = c;
    }

    // Extindere (vezi README): controlul cu gamepad (emscripten/html5.h: emscripten_get_gamepad_status).
    void ReadGamepad(Controls& c) { (void)c; }

    // ---------------------------------------------------------------------------------------------

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_C)) CycleCamera();
            if (in.WasKeyPressed(GLFW_KEY_R)) ResetRace();
            if (in.WasKeyPressed(GLFW_KEY_P)) practice = !practice, ResetRace();
        }
        ReadPlayer(in, dt);
        karts[0].ai = karts[0].finished;
        UpdateRace(dt);

        // pasi fixi de 1/120 s (fizica stabila indiferent de FPS)
        accumulator += dt;
        while (accumulator >= kStep) {
            accumulator -= kStep;
            const bool frozen = phase == Phase::Countdown;
            for (int k = 0; k < kKarts; ++k) {
                if (practice && k != 0) continue;
                Kart& kart = karts[k];
                if (kart.ai) DriveAI(kart, k, kStep);
                if (frozen) kart.in = Controls{}, kart.vel = glm::vec2(0.0f), kart.yawRate = 0.0f; // asteapta semaforul
                const int oldRel = kart.rel;
                StepKart(kart, kStep);
                UpdateLap(kart, oldRel, kStep);
            }
            for (int a = 0; a < kKarts; ++a)
                for (int b = a + 1; b < kKarts; ++b)
                    if (!practice) Collide(karts[a], karts[b]);
        }

        RecordGhost(dt);
        UpdateCamera(in, dt);
        UpdateSound();
    }

    // Extindere (vezi README): fantoma celui mai bun tur.
    void RecordGhost(float /*dt*/) {}



    bool GhostDelta(float& delta) const
    {
        (void)delta;
        return false;
    }

    // ---------------------------------------------------------------------------------------------
    // Camerele: din kart (cu volanul si bordul), din spate, TV (de pe stalpi, cu zoom), libera

    void CycleCamera()
    {
        camMode = static_cast<CamMode>((static_cast<int>(camMode) + 1) % 4);
        chaseInit = true;
        audio.Play(sounds.click, 0.4f);
    }

    void UpdateCamera(const Input& in, float dt)
    {
        const Kart& p = karts[0];
        const glm::mat4 body = p.Body();
        camera.nearPlane = camMode == CamMode::Cockpit ? 0.05f : 0.3f;
        camera.fovDegrees = 70.0f;
        switch (camMode) {
        case CamMode::Cockpit:
            // TODO (cerinta 4): camera din kart: ochii pilotului (body * (0, 0.9, 0.12)), privirea inainte si putin
            // in jos (ca sa se vada volanul si bordul), intorsa putin in viraj (dupa p.steer); nearPlane mic.
            // Deocamdata: ca din spate.
            [[fallthrough]];
        case CamMode::Chase: {
            const glm::vec3 target = To3(p.pos - p.Fwd() * 4.2f, 1.7f);
            chasePos = chaseInit ? target : glm::mix(chasePos, target, std::min(1.0f, 6.0f * dt));
            chaseInit = false;
            camera.fovDegrees = 62.0f;
            camera.SetPosition(chasePos);
            camera.LookAt(To3(p.pos + p.Fwd() * 3.0f, 0.6f));
            break;
        }
        case CamMode::TV: {
            glm::vec3 best = tvSpots[0];
            for (const glm::vec3& s : tvSpots)
                if (glm::distance(glm::vec2(s.x, s.z), p.pos) < glm::distance(glm::vec2(best.x, best.z), p.pos)) best = s;
            const float dist = glm::distance(best, To3(p.pos));
            camera.fovDegrees = glm::clamp(glm::degrees(2.0f * std::atan(5.0f / dist)), 6.0f, 60.0f);
            camera.SetPosition(best);
            camera.LookAt(To3(p.pos, 0.5f));
            break;
        }
        case CamMode::Free:
            rig.Update(in, dt, glm::mat4(1.0f));
            break;
        }
        audio.SetListener(camera);
    }

    void UpdateSound()
    {
        for (int k = 0; k < kKarts; ++k) {
            const Kart& kart = karts[k];
            if (kart.voice < 0) continue;
            const bool active = !(practice && k != 0);
            const float rpm = 0.55f + std::abs(kart.speed) / kTopSpeed * 1.3f + kart.in.throttle * 0.12f;
            audio.SetPitch(kart.voice, rpm);
            audio.SetVolume(kart.voice, active ? (k == 0 ? 0.35f + 0.15f * kart.in.throttle : 0.7f) : 0.0f);
            if (k != 0) audio.SetPosition(kart.voice, To3(kart.pos, 0.4f));
        }
        const Kart& p = karts[0];
        audio.SetVolume(voices.squeal, p.skidding ? glm::clamp((p.slip - 1.6f) / 4.0f, 0.15f, 0.7f) : 0.0f);
        audio.SetPitch(voices.squeal, 0.9f + 0.1f * std::sin(static_cast<float>(Time()) * 7.0f));
        audio.SetVolume(voices.wind, 0.03f + 0.25f * glm::clamp(std::abs(p.speed) / kTopSpeed, 0.0f, 1.0f));
        audio.SetVolume(voices.crowd, phase == Phase::Countdown ? 0.5f : 0.9f);
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea

    void DrawKart(const Kart& k, bool shadowPass, bool cockpit, float alpha = 1.0f, glm::vec2 pos = glm::vec2(1e9f), float yaw = 0.0f)
    {
        Kart copy = k;
        if (pos.x < 1e8f) copy.pos = pos, copy.yaw = yaw, copy.lonAcc = copy.latAcc = 0.0f;
        const glm::mat4 model = copy.Model(), body = copy.Body();
        const glm::vec4 tint(glm::vec3(copy.color), alpha);
        const auto draw = [&](const Mesh& m, const glm::mat4& mm, const Material& mat) {
            if (!shadowPass) lit.Draw(m, mm, mat);
        };
        draw(*kartMesh, body, Material{.color = tint, .texture = &atlas, .shininess = 48.0f, .specular = 0.4f});
        // rotile: cele din fata virate, toate se rotesc cu viteza
        const glm::vec3 wheels[4] = {{-0.5f, 0.14f, -0.62f}, {0.5f, 0.14f, -0.62f}, {-0.58f, 0.14f, 0.55f}, {0.58f, 0.14f, 0.55f}};
        for (int w = 0; w < 4; ++w) {
            glm::mat4 m = glm::translate(model, wheels[w]);
            if (w < 2) m = glm::rotate(m, -copy.steer, kUp);
            m = glm::rotate(m, -copy.wheelSpin, glm::vec3(1, 0, 0));
            if (w == 2 || w == 3) m = glm::scale(m, {1.25f, 1.0f, 1.0f}); // rotile din spate sunt mai late
            draw(*wheelMesh, m, Material{.color = glm::vec4(1, 1, 1, alpha), .texture = &atlas, .specular = 0.1f});
        }
        // volanul (pe coloana de directie, inclinat spre pilot)
        glm::mat4 sw = glm::translate(body, {0.0f, 0.62f, -0.32f});
        sw = glm::rotate(sw, glm::radians(25.0f), glm::vec3(1, 0, 0));
        // TODO (cerinta 4): volanul se roteste in jurul axei lui (Z) cu unghiul rotilor (copy.steer) inmultit
        // (volanul se intoarce mai mult decat rotile).
        draw(*steeringMesh, sw, Material{.color = glm::vec4(1, 1, 1, alpha), .texture = &atlas, .shininess = 32.0f, .specular = 0.3f});
        if (!cockpit) draw(*driverMesh, body, Material{.color = tint, .texture = &atlas, .specular = 0.25f});
    }

    void DrawScene(bool shadowPass, bool cockpit)
    {
        if (!shadowPass) {
            lit.Draw(*terrainMesh, glm::mat4(1.0f), Material{.texture = &grass, .uvScale = glm::vec2(2600.0f), .specular = 0.02f, .vertexColor = true});
            // pista: straturi deasupra terenului, cu glPolygonOffset (fara z-fighting la orice distanta)
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(-1.0f, -2.0f);
            lit.Draw(*asphaltMesh, glm::mat4(1.0f), Material{.texture = &asphalt, .shininess = 16.0f, .specular = 0.12f});
            glPolygonOffset(-1.0f, -4.0f);
            if (kerbMesh) lit.Draw(*kerbMesh, glm::mat4(1.0f), Material{.texture = &kerbTexture, .specular = 0.2f});
            glPolygonOffset(-2.0f, -6.0f);
            lit.Draw(*startMesh, glm::mat4(1.0f), Material{.texture = &checker, .specular = 0.1f});
            glDisable(GL_POLYGON_OFFSET_FILL);
        }
        const auto drawInst = [&](const Mesh& m, const InstanceBuffer& ib, const Material& mat) {
            if (!shadowPass && ib.Count() > 0) lit.DrawInstanced(m, ib, mat);
        };
        const auto draw = [&](const Mesh& m, const glm::mat4& model, const Material& mat) {
            if (!shadowPass) lit.Draw(m, model, mat);
        };
        drawInst(*boxMesh, railInstances, Material{.color = glm::vec4(0.75f, 0.77f, 0.8f, 1.0f), .shininess = 64.0f, .specular = 0.6f});
        drawInst(*tyreMesh, tyreInstances, Material{.texture = &atlas, .specular = 0.1f});
        drawInst(*treeMesh, treeInstances, Material{.texture = &atlas, .specular = 0.05f});
        drawInst(*boxMesh, crowdInstances, Material{.specular = 0.1f});
        drawInst(*boxMesh, houseInstances, Material{.texture = &atlas, .uvScale = glm::vec2(0.2f), .specular = 0.05f});
        drawInst(*roofMesh, roofInstances, Material{.color = glm::vec4(0.65f, 0.3f, 0.2f, 1.0f), .specular = 0.1f});
        draw(*standMesh, glm::translate(glm::mat4(1.0f), kStand), Material{.texture = &atlas, .specular = 0.2f});
        draw(*gantryMesh, gantry, Material{.texture = &atlas, .specular = 0.4f});
        draw(*churchMesh, glm::translate(glm::mat4(1.0f), kChurch + glm::vec3(0.0f, terrain.HeightAt(kChurch.x, kChurch.z), 0.0f)), Material{.texture = &atlas, .specular = 0.05f});
        // semaforul de start: 5 lumini rosii (pe ambele fete ale panoului)
        if (!shadowPass)
            for (int k = 0; k < 5; ++k)
                for (float face : {-0.17f, 0.17f}) {
                    const bool on = k < lightsOn;
                    lit.Draw(*lampMesh, glm::translate(gantry, {-1.0f + 0.5f * static_cast<float>(k), 4.75f, face}),
                             Material{.color = on ? glm::vec4(1.0f, 0.1f, 0.05f, 1.0f) : glm::vec4(0.15f, 0.05f, 0.05f, 1.0f), .texture = &atlas, .emissive = on ? glm::vec3(4.0f, 0.3f, 0.1f) : glm::vec3(0.0f)});
                }
        for (int k = 0; k < kKarts; ++k) {
            if (practice && k != 0) continue;
            DrawKart(karts[k], shadowPass, k == 0 && cockpit);
        }
    }



    bool MirrorVisible() const { return false; } // extindere (vezi README): oglinda retrovizoare

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        Environment env = DayNight(16.0f);
        env.fogDensity = 0.00009f;
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights(LightSet{});
        frame->SetClipPlane(glm::vec4(0.0f));
        // TODO (cerintele comune): umbrele (shadow mapping din soare, in jurul kartului jucatorului): DrawScene(true)
        // deseneaza in harta de adancime; apoi frame->SetShadow(true, lightMatrix).
        frame->Upload();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawScene(false, camMode == CamMode::Cockpit);
        sky.Draw(env, t, 0.45f);
    }

    // ---------------------------------------------------------------------------------------------
    // HUD: turul, pozitia, timpii, diferenta fata de fantoma, semaforul, bordul (in camera din kart)

    int PlayerPosition() const
    {
        int pos = 1;
        const auto order = [&](int k) { return karts[k].finished ? 1e9f - static_cast<float>(std::find(finishOrder.begin(), finishOrder.end(), k) - finishOrder.begin()) : karts[k].Progress(n); };
        for (int k = 1; k < kKarts; ++k)
            if (order(k) > order(0)) ++pos;
        return pos;
    }

    void OnGui() override
    {
        const Kart& p = karts[0];
        const char* camNames[] = {"din kart", "din spate", "TV", "libera"};
        char line[200];
        std::snprintf(line, sizeof line, "camera: %s, %s %s", camNames[static_cast<int>(camMode)], practice ? "antrenament (P)" : "cursa", gamepadName.empty() ? "" : "gamepad conectat");
        Hud("Proiect 17 - Karting la Prejmer", {"W/S, A/D (sagetile): pedalele, volanul", "Spatiu: frana de mana   C: camera", "R: cursa noua   P: antrenament", line});

        ImDrawList* dl = ImGui::GetForegroundDrawList();
        const float W = static_cast<float>(Width()), H = static_cast<float>(Height());
        // panoul cu timpii (stanga jos)
        ImGui::SetNextWindowPos(ImVec2(14.0f, H - 14.0f), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
        ImGui::SetNextWindowBgAlpha(0.55f);
        ImGui::Begin("##timpi", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::PushFont(bigFont);
        if (practice) ImGui::Text("Antrenament  tur %d", p.lap + 1);
        else ImGui::Text("Tur %d / %d    Locul %d / %d", std::min(p.lap + 1, kLaps), kLaps, PlayerPosition(), kKarts);
        ImGui::Text("%s", LapString(p.started ? p.lapTime : 0.0f).c_str());
        ImGui::PopFont();
        ImGui::Text("ultimul tur  %s", LapString(p.lastLap).c_str());
        ImGui::Text("cel mai bun  %s", LapString(p.bestLap).c_str());
        float delta = 0.0f;
        if (GhostDelta(delta)) ImGui::TextColored(delta <= 0.0f ? ImVec4(0.4f, 1.0f, 0.4f, 1.0f) : ImVec4(1.0f, 0.4f, 0.35f, 1.0f), "fata de fantoma  %+.2f s", delta);
        ImGui::End();

        // bordul: in camera din kart afisajul e pe bord (proiectat din 3D), altfel in dreapta jos
        char speed[32];
        std::snprintf(speed, sizeof speed, "%3.0f km/h", std::abs(p.speed) * 3.6f);
        ImVec2 dash(W - 170.0f, H - 70.0f);
        // TODO (cerinta 4): in camera din kart, afisajul se deseneaza pe bord: punctul body * (0, 0.47, -0.6)
        // proiectat cu frame->Projection() * frame->View() si transformat in pixeli.
        dl->AddRectFilled(dash, ImVec2(dash.x + 120.0f, dash.y + 44.0f), IM_COL32(10, 20, 14, 220), 5.0f);
        dl->AddText(bigFont, 26.0f, ImVec2(dash.x + 8.0f, dash.y + 2.0f), IM_COL32(120, 255, 140, 255), speed);
        const float rpm = glm::clamp(std::abs(p.speed) / kTopSpeed * 0.85f + p.in.throttle * 0.15f, 0.0f, 1.0f); // turatia (bara)
        dl->AddRectFilled(ImVec2(dash.x + 8.0f, dash.y + 34.0f), ImVec2(dash.x + 8.0f + 104.0f * rpm, dash.y + 40.0f), rpm > 0.9f ? IM_COL32(255, 80, 60, 255) : IM_COL32(120, 255, 140, 255));

        // semaforul de start (si pe ecran)
        if (phase == Phase::Countdown && phaseTime >= 0.0f) {
            const float cx = W * 0.5f, cy = H * 0.3f;
            dl->AddRectFilled(ImVec2(cx - 150.0f, cy - 32.0f), ImVec2(cx + 150.0f, cy + 32.0f), IM_COL32(15, 15, 15, 220), 8.0f);
            for (int k = 0; k < 5; ++k)
                dl->AddCircleFilled(ImVec2(cx - 120.0f + 60.0f * static_cast<float>(k), cy), 22.0f, k < lightsOn ? IM_COL32(255, 30, 20, 255) : IM_COL32(60, 20, 20, 255));
        }
        if (bannerTimer > 0.0f) HudBanner(banner, glm::vec4(1.0f, 0.9f, 0.3f, std::min(1.0f, bannerTimer)));

        // clasamentul final
        if (p.finished) {
            ImGui::SetNextWindowPos(ImVec2(W * 0.5f, H * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            ImGui::Begin("Clasament", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse);
            for (std::size_t i = 0; i < finishOrder.size(); ++i) {
                const Kart& k = karts[static_cast<std::size_t>(finishOrder[i])];
                ImGui::Text("%zu. %-6s  %s   (cel mai bun tur %s)", i + 1, k.name, LapString(k.raceTime).c_str(), LapString(k.bestLap).c_str());
            }
            if (ImGui::Button("Cursa noua (R)")) ResetRace();
            ImGui::End();
        }

        ImGui::SetNextWindowPos(ImVec2(W - 310.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(300.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);
        ImGui::Begin("Karting");
        audio.Gui();
        int cm = static_cast<int>(camMode);
        if (ImGui::Combo("camera (C)", &cm, camNames, 4)) camMode = static_cast<CamMode>(cm), chaseInit = true;
        if (ImGui::SliderFloat("adversarii", &aiLevel, 0.8f, 1.05f, "%.2f")) ResetRace();
        if (ImGui::Button("Cursa noua (R)")) ResetRace();
        ImGui::SameLine();
        if (ImGui::Button(practice ? "Cursa" : "Antrenament (P)")) practice = !practice, ResetRace();
        ImGui::Text("viteza %.1f m/s, alunecare %.1f m/s %s", p.speed, p.slip, p.offTrack ? "(pe iarba)" : "");
        ImGui::Text("gamepad: %s", gamepadName.empty() ? "- (RT/LT, stick, A, Y, Start)" : gamepadName.c_str());
        ImGui::Text("pista %.0f m, %.0f FPS", track.Length(), ImGui::GetIO().Framerate);
        ImGui::End();
    }

    enum class Phase { Countdown, Racing };
    enum class CamMode { Cockpit, Chase, TV, Free };
    static constexpr float kStep = 1.0f / 120.0f;

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    ImFont* bigFont = nullptr;
    struct { int engine = -1, squeal = -1, hit = -1, beep = -1, finish = -1, wind = -1, birds = -1, crowd = -1, click = -1; } sounds;
    struct { int squeal = -1, wind = -1, birds = -1, crowd = -1; } voices;

    gl::Texture2D atlas, asphalt, kerbTexture, grass, checker;
    std::unique_ptr<Mesh> kartMesh, wheelMesh, steeringMesh, driverMesh, tyreMesh, standMesh, gantryMesh, lampMesh, churchMesh, treeMesh;
    std::optional<Mesh> terrainMesh, asphaltMesh, kerbMesh, startMesh, boxMesh, roofMesh;
    InstanceBuffer railInstances, tyreInstances, treeInstances, crowdInstances, houseInstances, roofInstances;

    Heightfield terrain;
    Spline track;
    int n = 0, startIdx = 0;
    float ds = 1.0f;
    std::vector<glm::vec2> cp, tg, rt;
    std::vector<float> curv, vmax;
    glm::mat4 gantry{1.0f};
    std::vector<glm::vec3> tvSpots;

    std::array<Kart, kKarts> karts{};
    std::vector<int> finishOrder;
    Phase phase = Phase::Countdown;
    float phaseTime = 0.0f, holdTime = 1.0f, bannerTimer = 0.0f, accumulator = 0.0f, keySteer = 0.0f, aiLevel = 1.0f;
    int lightsOn = 0;
    std::string banner, gamepadName;
    bool practice = false, padCamera = false, padRestart = false;
    std::uint32_t rng = 17;

    CamMode camMode = CamMode::Cockpit;
    glm::vec3 chasePos{0.0f};
    bool chaseInit = true;
    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static KartingApp app;
    return app.Run();
}
