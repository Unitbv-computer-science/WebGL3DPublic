// Proiect 31 - Sistem meteo (cod de baza)
//
// O vale cu un sat, o moara de vant, livezi si brazi pe dealuri. Sistemul meteo (WeatherSystem) are 8
// conditii (senin, innorat, ploaie, ploaie torentiala, furtuna, ninsoare, ceata, vant), fiecare cu un set de
// parametri. Deocamdata vremea se schimba brusc, nu exista efecte vizuale (ploaie, zapada, ceata), lumina nu
// depinde de vreme, iar copacii stau nemiscati. Sunetele urmeaza deja parametrii curenti.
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

// ---------------------------------------------------------------------------------------------
// Sistemul meteo (independent de scena: primeste dt si ora, da parametrii curenti)

enum Cond { Clear, Cloudy, Rain, Downpour, Storm, Snow, Fog, Windy, kConds };
const char* kCondNames[kConds] = {"senin", "innorat", "ploaie", "ploaie torentiala", "furtuna", "ninsoare", "ceata", "vant"};

struct WeatherParams {
    float clouds = 0.0f;    // 0..1 acoperirea cerului
    float darkness = 0.0f;  // 0..1 cat de mult scade lumina
    float rain = 0.0f;      // 0..1
    float snow = 0.0f;      // 0..1
    float fog = 0.0f;       // 0..1
    float wind = 0.0f;      // m/s
    float lightning = 0.0f; // fulgere pe minut
};
const WeatherParams kPresets[kConds] = {
    {0.12f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f},   // senin
    {0.78f, 0.35f, 0.0f, 0.0f, 0.06f, 5.0f, 0.0f}, // innorat
    {0.95f, 0.55f, 0.5f, 0.0f, 0.15f, 6.0f, 0.0f}, // ploaie
    {1.0f, 0.75f, 1.0f, 0.0f, 0.3f, 9.0f, 0.6f},   // ploaie torentiala
    {1.0f, 0.85f, 0.85f, 0.0f, 0.2f, 16.0f, 7.0f}, // furtuna
    {0.9f, 0.4f, 0.0f, 0.85f, 0.25f, 4.0f, 0.0f},  // ninsoare
    {0.6f, 0.3f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f},    // ceata
    {0.45f, 0.15f, 0.0f, 0.0f, 0.0f, 18.0f, 0.0f}, // vant
};

WeatherParams Mix(const WeatherParams& a, const WeatherParams& b, float t)
{
    return {glm::mix(a.clouds, b.clouds, t), glm::mix(a.darkness, b.darkness, t), glm::mix(a.rain, b.rain, t), glm::mix(a.snow, b.snow, t),
            glm::mix(a.fog, b.fog, t), glm::mix(a.wind, b.wind, t), glm::mix(a.lightning, b.lightning, t)};
}

// Cerinta 1: intensitatea (0..1) scaleaza efectele conditiei.
WeatherParams Scaled(const WeatherParams& p, float k)
{
    (void)k;
    // TODO (cerinta 1): ploaia, zapada, ceata si fulgerele se inmultesc cu k; vantul scade spre o adiere
    // (1.5 m/s); norii scad spre un cer partial noros, intunecarea scade si ea.
    return p;
}

float Noise1(float x) // zgomot 1D neted
{
    const float i = std::floor(x), f = x - i;
    auto h = [](float n) { return std::fmod(std::sin(n * 127.1f) * 43758.5453f, 1.0f); };
    const float a = std::abs(h(i)), b = std::abs(h(i + 1.0f));
    return glm::mix(a, b, f * f * (3.0f - 2.0f * f));
}

class WeatherSystem {
public:
    Cond target = Clear;
    float progress = 1.0f;   // 0..1 tranzitia curenta
    float duration = 12.0f;  // secunde
    float intensity = 1.0f;
    WeatherParams start = kPresets[Clear], current = kPresets[Clear];
    float wetness = 0.0f, snowCover = 0.0f, puddles = 0.0f; // starea mediului (se schimba incet)
    float windAngle = 0.6f, gust = 0.0f;
    float temperature = 18.0f;

    void SetTarget(Cond c)
    {
        start = current;
        target = c;
        progress = 0.0f;
    }
    void Reset(Cond c)
    {
        target = c;
        progress = 1.0f;
        start = current = Scaled(kPresets[c], intensity);
        wetness = snowCover = puddles = 0.0f;
    }
    Cond Dominant() const { return progress < 0.5f ? Closest(start) : target; }
    static Cond Closest(const WeatherParams& p)
    {
        int best = 0;
        float bd = 1e9f;
        for (int c = 0; c < kConds; ++c) {
            const WeatherParams& q = kPresets[c];
            const float d = std::abs(p.clouds - q.clouds) + std::abs(p.rain - q.rain) * 2.0f + std::abs(p.snow - q.snow) * 2.0f + std::abs(p.fog - q.fog) + std::abs(p.wind - q.wind) * 0.05f +
                            std::abs(p.lightning - q.lightning) * 0.2f;
            if (d < bd) bd = d, best = c;
        }
        return static_cast<Cond>(best);
    }

    // Cerinta 1: tranzitia treptata si starea mediului (se apeleaza in fiecare cadru).
    void Update(float dt, float time)
    {
        (void)dt;
        (void)time;
        // TODO (cerinta 1): progress creste cu dt / duration; current = Mix(start, Scaled(kPresets[target],
        // intensity), smoothstep(progress)) - astfel trecerea de la o conditie la alta e treptata. Peste 2 grade,
        // ninsoarea devine ploaie.
        // TODO (cerinta 1): starea mediului, care se schimba incet: wetness (creste in ploaie, scade dupa ea,
        // mai repede la soare si vant), puddles (baltile), snowCover (zapada depusa: creste cand ninge si e
        // frig, se topeste la cald si in ploaie).
        // TODO (cerinta 4): vantul: windAngle se roteste incet (zgomot), gust = rafale in jurul lui current.wind
        // (vedeti Noise1).
        progress = 1.0f;
        current = Scaled(kPresets[target], intensity);
        gust = current.wind;
    }
    glm::vec3 Wind() const { return glm::vec3(std::cos(windAngle), 0.0f, std::sin(windAngle)) * gust; }
};

// Prognoza: 8 intervale de 3 ore; lant Markov (de la o conditie la urmatoarea), cu temperatura dupa
// anotimp si ora (ninsoarea doar la frig, furtuna doar la cald).
struct Forecast {
    std::array<Cond, 8> slots{};
    std::array<float, 8> temps{};
};

float TemperatureAt(int season, float hour, float clouds)
{
    const float base[] = {22.0f, 10.0f, -3.0f, 12.0f}; // vara, toamna, iarna, primavara
    const float daily = 5.5f * std::sin((hour - 9.0f) / 24.0f * 6.2832f);
    return base[season] + daily * (1.0f - 0.6f * clouds);
}

// Cerinta 5: prognoza pe o zi (8 intervale de 3 ore).
Forecast MakeForecast(std::uint32_t seed, int season, Cond start)
{
    (void)seed;
    // TODO (cerinta 5): un lant Markov: din conditia curenta se alege urmatoarea dupa o matrice de ponderi
    // (dupa senin vine des tot senin sau innorat, dupa ploaie vine ploaie sau innorat...). Ponderile depind
    // de temperatura (TemperatureAt): ninsoare doar sub 1.5 grade, furtuni si ploi torentiale rar la frig,
    // ceata mai ales dimineata si seara, furtunile dupa-amiaza.
    Forecast f;
    for (int k = 0; k < 8; ++k) {
        f.slots[static_cast<std::size_t>(k)] = start;
        f.temps[static_cast<std::size_t>(k)] = TemperatureAt(season, k * 3.0f + 1.5f, kPresets[start].clouds);
    }
    return f;
}

// ---------------------------------------------------------------------------------------------
// Fulgerul: deplasarea punctului de mijloc, recursiv, cu ramificatii

struct Bolt {
    std::vector<std::pair<glm::vec3, glm::vec3>> segments;
    std::vector<float> widths;
    glm::vec3 ground{0.0f};
    float age = 0.0f;
};

// Cerinta 4: forma fulgerului.
void Subdivide(Bolt& b, glm::vec3 a, glm::vec3 c, float offset, int depth, float width, std::uint32_t& r, int& branches)
{
    (void)offset;
    (void)depth;
    (void)r;
    (void)branches;
    // TODO (cerinta 4): deplasarea punctului de mijloc, recursiv: mijlocul segmentului se muta aleator
    // perpendicular pe el (cu 'offset', care se injumatateste la fiecare nivel), apoi cele doua jumatati se
    // subdivid la randul lor (depth - 1). La depth == 0 se adauga segmentul. Ramificatii: din unele mijloace
    // porneste un segment mai scurt si mai subtire, in jos si lateral.
    b.segments.push_back({a, c});
    b.widths.push_back(width);
}

glm::mat4 Shear(const glm::vec3& p, float yaw, float scale, glm::vec2 lean)
{
    glm::mat4 m = glm::translate(glm::mat4(1.0f), p);
    glm::mat4 s(1.0f);
    s[1][0] = lean.x; // x += lean.x * y
    s[1][2] = lean.y;
    return m * s * glm::rotate(glm::mat4(1.0f), yaw, kUp) * glm::scale(glm::mat4(1.0f), glm::vec3(scale));
}

} // namespace

class WeatherApp : public Application {
public:
    WeatherApp() : Application({.title = "Proiect 31 - Sistem meteo "}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(31, 256);

        atlas = LoadTexture(Asset("meteo.png"));
        grass = LoadTexture(Asset("iarba.png"));
        puddleTexture = LoadTexture(Asset("balta.png"));
        auto mesh = [&](const char* name) { return std::make_unique<Mesh>(LoadObj(Asset(name))); };
        houseMesh = mesh("casa.obj");
        roofMesh = mesh("casa_acoperis.obj");
        millMesh = mesh("moara.obj");
        bladesMesh = mesh("moara_palete.obj");
        treeMesh = mesh("copac.obj");
        pineMesh = mesh("brad.obj");
        tuftMesh = mesh("tufa.obj");
        fenceMesh = mesh("gard.obj");
        lampMesh = mesh("felinar.obj");
        benchMesh = mesh("banca.obj");
        rockMesh = mesh("stanca.obj");
        puddleMesh.emplace(shapes::Cylinder(1.0f, 0.02f, 24, true));
        treeInstances.Attach(*treeMesh);
        pineInstances.Attach(*pineMesh);
        tuftInstances.Attach(*tuftMesh);
        fenceInstances.Attach(*fenceMesh);
        houseInstances.Attach(*houseMesh);
        roofInstances.Attach(*roofMesh);
        BuildWorld();

        camera.nearPlane = 0.2f;
        camera.farPlane = 1500.0f;
        rig.mode = CameraRig::Mode::Free;
        rig.controller.moveSpeed = 15.0f;
        rig.ground = [this](float x, float z) { return terrain.HeightAt(x, z); };
        rig.clearance = 1.5f;
        HomeView();
        glEnable(GL_DEPTH_TEST);

        // Sunetul: ploaia si ploaia torentiala, vantul, tunetul (intarziat cu distanta / 343 m/s) si trasnetul
        // apropiat, ambianta de zapada, pasarile (senin, ziua), greierii (noaptea), moara (3D, dupa vant).
        audio.Init();
        sounds.rain = audio.Load(Asset("sunete/ploaie.wav"));
        sounds.heavy = audio.Load(Asset("sunete/ploaie_tare.wav"));
        sounds.wind = audio.Load(Asset("sunete/vant.wav"));
        sounds.thunder = audio.Load(Asset("sunete/tunet.wav"));
        sounds.crack = audio.Load(Asset("sunete/trasnet.wav"));
        sounds.snow = audio.Load(Asset("sunete/zapada.wav"));
        sounds.birds = audio.Load(Asset("sunete/pasari.wav"));
        sounds.crickets = audio.Load(Asset("sunete/greieri.wav"));
        sounds.mill = audio.Load(Asset("sunete/moara.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        voices.rain = audio.Play(sounds.rain, 0.0f, 1.0f, true);
        voices.heavy = audio.Play(sounds.heavy, 0.0f, 1.0f, true);
        voices.wind = audio.Play(sounds.wind, 0.0f, 1.0f, true);
        voices.snow = audio.Play(sounds.snow, 0.0f, 1.0f, true);
        voices.birds = audio.Play(sounds.birds, 0.0f, 1.0f, true);
        voices.crickets = audio.Play(sounds.crickets, 0.0f, 1.0f, true);
        voices.mill = audio.Play3D(sounds.mill, millPos + glm::vec3(0.0f, 8.0f, 0.0f), 0.0f, 1.0f, true, 12.0f);

        ResetSimulation();
    }

    void HomeView()
    {
        camera.SetPosition({-46.0f, 14.0f, 52.0f});
        camera.LookAt({8.0f, 5.0f, -8.0f});
    }

    // ---------------------------------------------------------------------------------------------
    // Lumea

    void BuildWorld()
    {
        terrain = Heightfield::FromNoise(161, 161, 2.5f, 14.0f, 0.012f, 4, 31);
        terrain.Flatten({0.0f, 0.0f}, {45.0f, 40.0f}, 2.0f, 30.0f);
        terrain.UpdateRange();
        terrainData = terrain.BuildMesh(1);
        baseColors.clear();
        std::uint32_t r = 77;
        for (auto& v : terrainData.vertices) {
            const float n = 0.9f + 0.2f * Random01(r);
            v.color = glm::vec4(glm::vec3(0.5f, 0.66f, 0.32f) * n, 1.0f); // iarba (textura e doar detaliul gri)
            baseColors.push_back(v.color);
            snowNoise.push_back(Random01(r));
        }
        terrainMesh.emplace(terrainData);

        std::vector<glm::mat4> houses;
        const glm::vec4 hp[] = {{-14.0f, 0.0f, -8.0f, 0.2f}, {6.0f, 0.0f, -18.0f, -0.1f}, {18.0f, 0.0f, 4.0f, 1.4f}, {-6.0f, 0.0f, 14.0f, 3.0f}, {-24.0f, 0.0f, 10.0f, 1.8f}, {26.0f, 0.0f, -16.0f, 0.5f}};
        for (const auto& h : hp) houses.push_back(glm::rotate(glm::translate(glm::mat4(1.0f), {h.x, Ground(h.x, h.z) - 0.2f, h.z}), h.w, kUp));
        houseModels = houses;
        houseInstances.Set(houses);
        roofInstances.Set(houses);
        millPos = {64.0f, 0.0f, -44.0f};
        millPos.y = Ground(millPos.x, millPos.z) - 0.3f;

        std::vector<glm::mat4> fences;
        for (int i = 0; i < 14; ++i) {
            const float a = static_cast<float>(i) / 14.0f * 6.2832f;
            if (i == 3) continue; // poarta
            const glm::vec3 p(-14.0f + std::cos(a) * 12.0f, 0.0f, -8.0f + std::sin(a) * 12.0f);
            fences.push_back(glm::rotate(glm::translate(glm::mat4(1.0f), {p.x, Ground(p.x, p.z), p.z}), -a + 1.5708f, kUp));
        }
        fenceInstances.Set(fences);
        lamps = {{-2.0f, 0.0f, -2.0f}, {8.0f, 0.0f, 6.0f}, {-10.0f, 0.0f, 4.0f}, {12.0f, 0.0f, -8.0f}};
        for (auto& l : lamps) l.y = Ground(l.x, l.z);

        // copaci (livada in sat, paduri pe dealuri), smocuri de iarba, balti in locurile joase si plate
        trees.clear();
        r = 3131;
        for (int i = 0; i < 4000 && trees.size() < 260; ++i) {
            const glm::vec2 p((Random01(r) - 0.5f) * 390.0f, (Random01(r) - 0.5f) * 390.0f);
            const float h = Ground(p.x, p.y);
            if (std::abs(p.x) < 36.0f && std::abs(p.y) < 30.0f && Random01(r) > 0.15f) continue;
            if (glm::distance(p, glm::vec2(millPos.x, millPos.z)) < 12.0f) continue;
            bool nearHouse = false;
            for (const auto& hh : hp) nearHouse |= glm::distance(p, glm::vec2(hh.x, hh.z)) < 6.0f;
            if (nearHouse) continue;
            Tree t;
            t.pos = {p.x, h - 0.2f, p.y};
            t.pine = h > 8.0f || Random01(r) < 0.25f;
            t.scale = 0.8f + 0.5f * Random01(r);
            t.yaw = Random01(r) * 6.28f;
            t.phase = Random01(r) * 6.28f;
            t.color = glm::vec4(0.85f + 0.25f * Random01(r), 0.9f + 0.15f * Random01(r), 0.8f, 1.0f);
            trees.push_back(t);
        }
        tufts.clear();
        for (int i = 0; i < 3500; ++i) {
            const glm::vec2 p((Random01(r) - 0.5f) * 140.0f, (Random01(r) - 0.5f) * 140.0f);
            Tree t;
            t.pos = {p.x, Ground(p.x, p.y), p.y};
            t.scale = 0.8f + 0.7f * Random01(r);
            t.yaw = Random01(r) * 6.28f;
            t.phase = Random01(r) * 6.28f;
            t.color = glm::vec4(1.3f + 0.3f * Random01(r), 1.6f + 0.3f * Random01(r), 1.1f, 1.0f); // lamele sunt subtiri: le luminam
            tufts.push_back(t);
        }
        puddles.clear();
        for (int i = 0; i < 400 && puddles.size() < 14; ++i) {
            const glm::vec2 p((Random01(r) - 0.5f) * 80.0f, (Random01(r) - 0.5f) * 70.0f);
            if (terrain.NormalAt(p.x, p.y).y < 0.995f) continue;
            bool clear = true;
            for (const auto& hh : hp) clear &= glm::distance(p, glm::vec2(hh.x, hh.z)) > 6.0f;
            if (!clear) continue;
            puddles.push_back(glm::vec4(p.x, Ground(p.x, p.y) + 0.03f, p.y, 1.0f + 2.5f * Random01(r)));
        }
    }

    float Ground(float x, float z) const { return terrain.HeightAt(x, z); }



    // ---------------------------------------------------------------------------------------------
    // Cerinta 4: fulgerele

    void Strike()
    {
        Bolt b;
        const glm::vec3 cam = camera.Position();
        const float a = Random01(rng) * 6.2832f, d = 60.0f + Random01(rng) * 260.0f;
        b.ground = {cam.x + std::cos(a) * d, 0.0f, cam.z + std::sin(a) * d};
        b.ground.y = Ground(b.ground.x, b.ground.z);
        const glm::vec3 top = b.ground + glm::vec3((Random01(rng) - 0.5f) * 60.0f, 150.0f, (Random01(rng) - 0.5f) * 60.0f);
        int branches = 0;
        Subdivide(b, top, b.ground, 22.0f, 7, 0.9f, rng, branches);
        bolts.push_back(b);
        ++strikes;
        // tunetul: lumina vine imediat, sunetul dupa distanta / 343 m/s
        const float dist = glm::distance(cam, b.ground);
        thunders.push_back({dist / 343.0f, b.ground, dist});
        if (dist < 140.0f) audio.Play(sounds.crack, 0.7f);
    }

    // Fulgerele vizibile ca benzi intoarse spre camera (liniile WebGL au 1 pixel).
    void BuildBoltMesh()
    {
        MeshData d;
        const glm::vec3 cam = camera.Position();
        for (const auto& b : bolts) {
            const float glow = BoltBrightness(b.age);
            for (std::size_t i = 0; i < b.segments.size(); ++i) {
                const auto& [p0, p1] = b.segments[i];
                const glm::vec3 dir = glm::normalize(p1 - p0);
                const glm::vec3 side = glm::normalize(glm::cross(dir, glm::normalize(cam - p0))) * b.widths[i];
                const std::uint32_t base = static_cast<std::uint32_t>(d.vertices.size());
                for (const glm::vec3& p : {p0 - side, p0 + side, p1 - side, p1 + side}) {
                    Vertex v;
                    v.position = p;
                    v.color = glm::vec4(glm::vec3(0.85f, 0.9f, 1.0f) * (2.0f + 4.0f * glow), glow);
                    d.vertices.push_back(v);
                }
                d.indices.insert(d.indices.end(), {base, base + 2, base + 1, base + 1, base + 2, base + 3});
            }
        }
        if (d.vertices.empty()) {
            boltMesh.reset();
            return;
        }
        boltMesh.emplace(d);
    }
    static float BoltBrightness(float age) // 2-3 clipiri, apoi se stinge
    {
        if (age < 0.06f) return 1.0f;
        if (age < 0.11f) return 0.25f;
        if (age < 0.17f) return 0.9f;
        if (age < 0.22f) return 0.2f;
        return std::max(0.0f, 0.7f - (age - 0.22f) * 3.0f);
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 5: simularea, prognoza, ciclul automat

    void ResetSimulation()
    {
        hour = 9.0f;
        day = 0;
        weather.intensity = 1.0f;
        weather.Reset(Clear);
        bolts.clear();
        thunders.clear();
        strikes = 0;
        nextStrike = 5.0f;
        forecast = MakeForecast(31u + static_cast<std::uint32_t>(day) * 7u, season, Clear);
        lastSlot = -1;
        ApplySnow(true);
    }

    // Alegerea manuala opreste ciclul automat; ninsoarea are nevoie de frig, deci trece pe iarna.
    void Choose(Cond c)
    {
        autoCycle = false;
        if (c == Snow && TemperatureAt(season, hour, 0.9f) > 1.0f) {
            season = 2;
            forecast = MakeForecast(31u + static_cast<std::uint32_t>(day) * 7u, season, Snow);
        }
        weather.SetTarget(c);
    }

    void UpdateSimulation(float dt)
    {
        const float before = hour;
        hour += dt * timeSpeed / 60.0f; // timeSpeed = minute de joc pe secunda
        if (hour >= 24.0f) {
            hour -= 24.0f;
            ++day;
            forecast = MakeForecast(31u + static_cast<std::uint32_t>(day) * 7u, season, forecast.slots[7]);
        }
        const int slot = static_cast<int>(hour / 3.0f) % 8;
        if (autoCycle && (slot != lastSlot || before > hour)) {
            weather.SetTarget(forecast.slots[static_cast<std::size_t>(slot)]);
        }
        lastSlot = slot;
        weather.temperature = TemperatureAt(season, hour, weather.current.clouds) - weather.current.rain * 2.0f - weather.current.snow * 1.0f;
        if (season == 2 && weather.current.snow > 0.0f) weather.temperature = std::min(weather.temperature, -1.0f);
        weather.Update(dt, simTime);
        simTime += dt;

        // fulgerele: proces Poisson (intervalul exponential, media 60 / fulgere pe minut)
        if (weather.current.lightning > 0.05f) {
            nextStrike -= dt;
            if (nextStrike <= 0.0f) {
                Strike();
                nextStrike = -std::log(std::max(1e-4f, Random01(rng))) * 60.0f / weather.current.lightning;
            }
        } else {
            nextStrike = std::max(nextStrike, 3.0f);
        }
        for (auto& th : thunders) th.delay -= dt;
        for (const auto& th : thunders) {
            if (th.delay <= 0.0f) audio.Play3D(sounds.thunder, th.pos + glm::vec3(0.0f, 60.0f, 0.0f), glm::clamp(1.4f - th.distance / 600.0f, 0.3f, 1.0f), 0.85f + 0.3f * Random01(rng), false, 200.0f);
        }
        thunders.erase(std::remove_if(thunders.begin(), thunders.end(), [](const Thunder& t) { return t.delay <= 0.0f; }), thunders.end());
    }

    // Cerinta 2: ploaia.
    void UpdateRain(float dt, const glm::vec3& wind, float amount)
    {
        (void)dt;
        (void)wind;
        (void)amount;
        // TODO (cerinta 2): stropi intr-o cutie (50 x 24 x 50 m) care urmeaza camera; fiecare cade cu viteza
        // (vantul il inclina) si reapare pe partea opusa a cutiei. Numarul lor urmeaza intensitatea ploii
        // (activeDrops din kMaxDrops). Desenati-i ca segmente (rainLines = Mesh(..., GL_LINES)): de la strop
        // inapoi pe directia vitezei, cu alpha descrescator (dara).
        activeDrops = 0;
    }

    // Cerinta 3: zapada depusa pe teren.
    void ApplySnow(bool force)
    {
        (void)force;
        // TODO (cerinta 3): culoarea varfurilor terenului (terrainData, baseColors) se amesteca spre alb dupa
        // weather.snowCover: mai mult pe suprafetele plate (normal.y), cu zgomot (snowNoise), ca zapada sa se
        // depuna neuniform; apoi terrainMesh->UpdateVertices(...). Actualizati doar cand snowCover s-a schimbat.
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        const float t = static_cast<float>(Time());
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_P)) paused = !paused;
            if (in.WasKeyPressed(GLFW_KEY_R)) ResetSimulation();
            if (in.WasKeyPressed(GLFW_KEY_H)) HomeView();
            for (int k = 0; k < kConds; ++k) {
                if (in.WasKeyPressed(GLFW_KEY_1 + k)) Choose(static_cast<Cond>(k));
            }
        }
        rig.Update(in, dt, glm::mat4(1.0f));
        audio.SetListener(camera);
        const float sdt = paused ? 0.0f : dt;
        if (!paused) UpdateSimulation(dt);
        for (auto& b : bolts) b.age += sdt;
        bolts.erase(std::remove_if(bolts.begin(), bolts.end(), [](const Bolt& b) { return b.age > 0.45f; }), bolts.end());
        flash = 0.0f;
        for (const auto& b : bolts) flash = std::max(flash, BoltBrightness(b.age) * glm::clamp(1.6f - glm::distance(b.ground, camera.Position()) / 300.0f, 0.4f, 1.0f));
        BuildBoltMesh();
        ApplySnow(false);
        cloudTime += sdt * (0.4f + weather.gust * 0.35f);

        // vantul: copacii si iarba se apleaca (forfecare) dupa vant + rafale, paletele morii se rotesc
        const WeatherParams& w = weather.current;
        const glm::vec3 wind = weather.Wind();
        const glm::vec2 wdir = glm::length(wind) > 0.01f ? glm::normalize(glm::vec2(wind.x, wind.z)) : glm::vec2(1.0f, 0.0f);
        const float strength = weather.gust;
        std::vector<glm::mat4> treeM, pineM, tuftM;
        std::vector<glm::vec4> treeC, pineC, tuftC;
        for (const auto& tr : trees) {
            // TODO (cerinta 4): copacii se apleaca dupa vant (strength) si se leagana (sin cu faza proprie);
            // brazii mai putin.
            const float sway = 0.0f;
            const glm::mat4 m = Shear(tr.pos, tr.yaw, tr.scale, wdir * sway);
            const glm::vec4 c = tr.color;
            (tr.pine ? pineM : treeM).push_back(m);
            (tr.pine ? pineC : treeC).push_back(c);
        }
        for (const auto& tf : tufts) {
            const float sway = 0.0f; // TODO (cerinta 4): iarba se misca in valuri (faza dupa pozitie si directia vantului)
            const float hide = 1.0f - glm::smoothstep(0.2f, 0.7f, weather.snowCover); // sub zapada
            if (hide < 0.05f) continue;
            glm::mat4 m = Shear(tf.pos, tf.yaw, tf.scale, wdir * sway);
            m = m * glm::scale(glm::mat4(1.0f), {1.0f, hide, 1.0f});
            tuftM.push_back(m);
            tuftC.push_back(glm::mix(tf.color, tf.color * 0.75f, weather.wetness));
        }
        treeInstances.Set(treeM, treeC);
        pineInstances.Set(pineM, pineC);
        tuftInstances.Set(tuftM, tuftC);
        millAngle += sdt * 0.3f; // TODO (cerinta 4): paletele morii se rotesc dupa vant

        UpdateRain(sdt, wind, w.rain);
        // TODO (cerinta 2): ninsoarea (fulgi care cad incet si plutesc in vant), ceata (pete mari, transparente,
        // aproape de sol) si norii joși, toate in jurul camerei, impinse de vant, dupa parametrii curenti.

        // sunetul dupa vreme si ora
        const float dayF = DayNight(hour).dayFactor;
        audio.SetVolume(voices.rain, glm::clamp(w.rain * 1.6f, 0.0f, 0.8f) * (1.0f - glm::smoothstep(0.6f, 1.0f, w.rain) * 0.5f));
        audio.SetVolume(voices.heavy, glm::smoothstep(0.5f, 1.0f, w.rain) * 0.9f);
        audio.SetVolume(voices.wind, glm::clamp(strength / 18.0f, 0.03f, 0.9f));
        audio.SetPitch(voices.wind, 0.8f + strength / 40.0f);
        audio.SetVolume(voices.snow, w.snow * 0.5f);
        audio.SetVolume(voices.birds, dayF * (1.0f - w.clouds) * (1.0f - w.rain) * (1.0f - w.snow) * 0.5f);
        audio.SetVolume(voices.crickets, (1.0f - dayF) * (weather.temperature > 12.0f ? 1.0f : 0.0f) * (1.0f - w.rain) * 0.3f);
        audio.SetVolume(voices.mill, glm::clamp(strength / 15.0f, 0.0f, 0.8f));
        (void)t;
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 3: lumina si mediul

    float Light() const // cat de luminata e scena (0..1), pentru culorile particulelor
    {
        const Environment e = DayNight(hour);
        return std::max(0.08f, e.dayFactor * (1.0f - 0.75f * weather.current.darkness));
    }

    // Cerinta 3: lumina si cerul dupa vreme.
    Environment WeatherEnvironment() const
    {
        Environment env = DayNight(hour, 0.0f);
        // TODO (cerinta 3): norii acopera soarele (sunColor scade cu darkness si fog), ambientul si cerul devin
        // cenusii (skyTop, skyHorizon spre gri, dayFactor mai mic => nori mai intunecati), ceata (fogColor,
        // fogDensity dupa ploaie, zapada si ceata), iar fulgerul (flash) lumineaza scurt cerul si ambientul.
        return env;
    }

    // Cerinta 3: materialele suprafetelor (umede in ploaie).
    Material Surface(const gl::Texture2D* tex, float baseSpecular, bool vertexColor = false) const
    {
        Material m;
        m.texture = tex;
        m.specular = baseSpecular;
        m.vertexColor = vertexColor;
        // TODO (cerinta 3): suprafetele ude (weather.wetness, dar nu sub zapada) sunt mai inchise la culoare si
        // mai lucioase (specular si shininess mai mari).
        return m;
    }

    void DrawScene(bool shadowPass, const Environment& env)
    {
        auto drawI = [&](const Mesh& m, const InstanceBuffer& ib, const Material& mat) {
            if (ib.Count() == 0) return;
            if (!shadowPass) lit.DrawInstanced(m, ib, mat);
        };
        auto draw = [&](const Mesh& m, const glm::mat4& model, const Material& mat) {
            if (!shadowPass) lit.Draw(m, model, mat);
        };
        Material ground = Surface(&grass, 0.03f, true);
        ground.uvScale = glm::vec2(60.0f);
        draw(*terrainMesh, glm::mat4(1.0f), ground);
        drawI(*houseMesh, houseInstances, Surface(&atlas, 0.08f));
        Material roof = Surface(&atlas, 0.1f);
        drawI(*roofMesh, roofInstances, roof);
        draw(*millMesh, glm::translate(glm::mat4(1.0f), millPos), Surface(&atlas, 0.08f));
        draw(*bladesMesh, glm::rotate(glm::translate(glm::mat4(1.0f), millPos + glm::vec3(0.0f, 8.5f, -2.25f)), millAngle, glm::vec3(0, 0, 1)), Surface(&atlas, 0.05f));
        drawI(*treeMesh, treeInstances, Surface(&atlas, 0.05f, true));
        drawI(*pineMesh, pineInstances, Surface(&atlas, 0.05f, true));
        drawI(*fenceMesh, fenceInstances, Surface(&atlas, 0.05f));
        const bool night = env.dayFactor < 0.35f || weather.current.darkness > 0.6f;
        for (const auto& l : lamps) {
            Material m = Surface(&atlas, 0.2f);
            if (night) m.emissive = glm::vec3(0.9f, 0.7f, 0.35f) * 0.6f;
            draw(*lampMesh, glm::translate(glm::mat4(1.0f), l), m);
        }
        draw(*benchMesh, glm::rotate(glm::translate(glm::mat4(1.0f), {2.0f, Ground(2.0f, -3.0f), -3.0f}), 0.4f, kUp), Surface(&atlas, 0.05f));
        draw(*rockMesh, glm::translate(glm::mat4(1.0f), {30.0f, Ground(30.0f, 20.0f) - 0.3f, 20.0f}), Surface(&atlas, 0.1f));
        if (shadowPass) return;
        // zapada depusa pe acoperisuri si copaci: un al doilea strat alb, transparent dupa grosimea zapezii
        // (polygon offset il aduce in fata suprafetei, fara z-fighting)
        if (weather.snowCover > 0.02f) {
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(-1.0f, -2.0f);
            const float k = glm::smoothstep(0.0f, 0.7f, weather.snowCover);
            Material white{.color = glm::vec4(1.1f, 1.12f, 1.18f, 0.92f * k), .specular = 0.1f};
            lit.DrawInstanced(*roofMesh, roofInstances, white);
            white.color.a = 0.55f * k;
            lit.DrawInstanced(*treeMesh, treeInstances, white);
            lit.DrawInstanced(*pineMesh, pineInstances, white);
            glDisable(GL_POLYGON_OFFSET_FILL);
        }
        Material tuft = Surface(&atlas, 0.05f, true);
        tuft.color *= glm::vec4(0.8f, 1.25f, 0.6f, 1.0f); // lamele subtiri primesc putina lumina: le inverzim
        lit.DrawInstanced(*tuftMesh, tuftInstances, tuft);
        // baltile: cresc cu ploaia; luciul lor reflecta (aproximativ) cerul
        if (weather.puddles > 0.02f && weather.snowCover < 0.5f) {
            const glm::vec3 skyRef = glm::mix(env.skyHorizon, env.skyTop, 0.4f);
            for (const auto& p : puddles) {
                const float r = p.w * glm::smoothstep(0.0f, 1.0f, weather.puddles);
                if (r < 0.1f) continue;
                const glm::mat4 m = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(p)), {r, 1.0f, r * 0.75f});
                lit.Draw(*puddleMesh, m, Material{.color = glm::vec4(0.35f, 0.38f, 0.42f, 0.9f), .texture = &puddleTexture, .emissive = skyRef * 0.55f, .shininess = 160.0f, .specular = 1.2f});
            }
        }
    }

    void DrawRainbow(const Environment& env)
    {
        (void)env;
        // Extindere: curcubeul (arc de 42 de grade in jurul punctului opus soarelui), dupa ploaie, cand soarele e
        // jos si norii s-au risipit.
    }

    void OnRender() override
    {
        const Environment env = WeatherEnvironment();
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(cloudTime); // norii cerului se rotesc mai repede cand bate vantul
        LightSet lights;
        const bool night = env.dayFactor < 0.35f || weather.current.darkness > 0.6f;
        if (night) {
            for (const auto& l : lamps) lights.points.push_back({l + glm::vec3(0.0f, 3.0f, 0.0f), 14.0f, {1.0f, 0.8f, 0.5f}, 1.2f});
        }
        for (const auto& b : bolts) { // lumina fulgerului
            const float g = BoltBrightness(b.age);
            if (g > 0.05f) lights.points.push_back({b.ground + glm::vec3(0.0f, 40.0f, 0.0f), 500.0f, {0.8f, 0.85f, 1.0f}, 6.0f * g});
        }
        frame->SetLights(lights);
        // TODO (cerintele comune): umbrele (shadow mapping din soare): DrawScene(true, env) deseneaza in harta de
        // adancime; apoi frame->SetShadow(true, lightMatrix).
        frame->Upload();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawScene(false, env);
        sky.Draw(env, cloudTime, glm::clamp(weather.current.clouds, 0.05f, 1.0f));
        DrawRainbow(env);
        if (boltMesh) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            lit.Draw(*boltMesh, glm::mat4(1.0f), Material{.vertexColor = true, .unlit = true, .fog = false});
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
        if (activeDrops > 0 && rainLines) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            lit.Draw(*rainLines, glm::mat4(1.0f), Material{.color = glm::vec4(glm::vec3(0.75f, 0.8f, 0.9f) * (0.35f + Light() + flash), 0.5f), .vertexColor = true, .unlit = true, .fog = false});
            glDepthMask(GL_TRUE);
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 5: panoul de control

    void OnGui() override
    {
        const WeatherParams& w = weather.current;
        char line[220];
        std::snprintf(line, sizeof line, "ziua %d, %02d:%02d   %s -> %s (%.0f%%)   %.1f C   vant %.1f m/s   %s", day + 1, static_cast<int>(hour), static_cast<int>(std::fmod(hour, 1.0f) * 60.0f),
                      kCondNames[WeatherSystem::Closest(weather.start)], kCondNames[weather.target], weather.progress * 100.0f, weather.temperature, weather.gust, paused ? "PAUZA" : "");
        Hud("Proiect 31 - Sistem meteo", {"1-8: conditia   P: pauza   R: reset   H: vederea initiala   WASD + click dreapta: camera", line});

        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 350.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(340.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Vremea");
        audio.Gui();
        if (ImGui::Button(paused ? "Continua" : "Pauza")) paused = !paused;
        ImGui::SameLine();
        if (ImGui::Button("Reset")) ResetSimulation(), audio.Play(sounds.click, 0.5f);
        ImGui::SameLine();
        ImGui::Checkbox("ciclu automat (prognoza)", &autoCycle);
        ImGui::SeparatorText("Conditia");
        for (int c = 0; c < kConds; ++c) {
            if (c % 4) ImGui::SameLine();
            const bool active = weather.target == c;
            if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.8f, 1.0f));
            if (ImGui::Button(kCondNames[c], ImVec2(76.0f, 0.0f))) Choose(static_cast<Cond>(c)), audio.Play(sounds.click, 0.4f);
            if (active) ImGui::PopStyleColor();
        }
        ImGui::SliderFloat("intensitatea", &weather.intensity, 0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat("durata tranzitiei", &weather.duration, 1.0f, 60.0f, "%.0f s");
        if (ImGui::SliderFloat("tranzitia", &weather.progress, 0.0f, 1.0f, "%.2f")) paused = true; // derulare manuala
        ImGui::SeparatorText("Ziua");
        ImGui::SliderFloat("ora", &hour, 0.0f, 23.99f, "%.1f");
        ImGui::SliderFloat("viteza timpului", &timeSpeed, 0.0f, 60.0f, "%.0f min/s");
        static const char* kSeasons[] = {"vara", "toamna", "iarna", "primavara"};
        if (ImGui::Combo("anotimpul", &season, kSeasons, 4)) forecast = MakeForecast(31u + static_cast<std::uint32_t>(day) * 7u, season, weather.target);
        // TODO (cerinta 5): ciclul automat urmeaza prognoza (vedeti UpdateSimulation si MakeForecast).
        if (ImGui::BeginTable("prognoza", 8, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchSame)) {
            const int slot = static_cast<int>(hour / 3.0f) % 8;
            for (int k = 0; k < 8; ++k) {
                ImGui::TableNextColumn();
                ImGui::TextColored(k == slot ? ImVec4(1.0f, 0.85f, 0.3f, 1.0f) : ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%02d", k * 3);
                ImGui::TextWrapped("%s", kCondNames[forecast.slots[static_cast<std::size_t>(k)]]);
                ImGui::Text("%.0f C", forecast.temps[static_cast<std::size_t>(k)]);
            }
            ImGui::EndTable();
        }
        ImGui::SeparatorText("Parametrii curenti");
        ImGui::Text("nori %.2f  intunecare %.2f  ploaie %.2f", w.clouds, w.darkness, w.rain);
        ImGui::Text("zapada %.2f  ceata %.2f  fulgere %.1f/min", w.snow, w.fog, w.lightning);
        ImGui::Text("ud %.2f  balti %.2f  strat de zapada %.2f", weather.wetness, weather.puddles, weather.snowCover);
        ImGui::Text("fulgere: %d   curcubeu %.2f", strikes, rainbowStrength);
        ImGui::Text("%.0f FPS   stropi: %d", ImGui::GetIO().Framerate, activeDrops);
        if (ImGui::Button("Fulger acum")) Strike();
        ImGui::End();
    }

    struct Tree {
        glm::vec3 pos{0.0f};
        float yaw = 0.0f, scale = 1.0f, phase = 0.0f;
        bool pine = false;
        glm::vec4 color{1.0f};
    };
    struct Thunder {
        float delay;
        glm::vec3 pos;
        float distance;
    };

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    struct { int rain = -1, heavy = -1, wind = -1, thunder = -1, crack = -1, snow = -1, birds = -1, crickets = -1, mill = -1, click = -1; } sounds;
    struct { int rain = -1, heavy = -1, wind = -1, snow = -1, birds = -1, crickets = -1, mill = -1; } voices;

    gl::Texture2D atlas, grass, puddleTexture;
    std::unique_ptr<Mesh> houseMesh, roofMesh, millMesh, bladesMesh, treeMesh, pineMesh, tuftMesh, fenceMesh, lampMesh, benchMesh, rockMesh;
    std::optional<Mesh> terrainMesh, puddleMesh, rainbowMesh, boltMesh;
    InstanceBuffer treeInstances, pineInstances, tuftInstances, fenceInstances, houseInstances, roofInstances;

    Heightfield terrain;
    MeshData terrainData;
    std::vector<glm::vec4> baseColors;
    std::vector<float> snowNoise;
    std::vector<glm::mat4> houseModels;
    std::vector<Tree> trees, tufts;
    std::vector<glm::vec3> lamps;
    std::vector<glm::vec4> puddles; // x, y, z, raza maxima
    glm::vec3 millPos{0.0f};
    float millAngle = 0.0f, appliedSnow = -1.0f;

    static constexpr int kMaxDrops = 9000;
    std::vector<glm::vec3> drops; // pozitii relative la camera (cutia se muta odata cu ea)
    std::optional<Mesh> rainLines;
    int activeDrops = 0;
    glm::vec3 lastCam{0.0f};
    WeatherSystem weather;
    Forecast forecast;
    std::vector<Bolt> bolts;
    std::vector<Thunder> thunders;
    int strikes = 0, lastSlot = -1, day = 0, season = 0;
    float nextStrike = 5.0f, flash = 0.0f, hour = 9.0f, timeSpeed = 4.0f, simTime = 0.0f, cloudTime = 0.0f, rainbowStrength = 0.0f;
    bool paused = false, autoCycle = true;
    std::uint32_t rng = 3131;

    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static WeatherApp app;
    return app.Run();
}
