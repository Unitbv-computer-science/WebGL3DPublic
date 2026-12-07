// Proiect 29 - Recrearea luptelor istorice (cod de baza)
//
// Trei scenarii (Hastings 1066, Rovine 1395, Waterloo 1815) cu terenul lor (dealul Senlac, padurea si
// mlastina de la Rovine, crestele de la Waterloo) si cu armatele lor, desfasurate pe campul de lupta:
// regimente de infanterie, cavalerie si arcasi (la Waterloo puscasi), fiecare cu zeci de soldati in
// formatie (linie, coloana, pana). Soldatii sunt desenati instantiat (culoarea armatei pe instanta), au
// animatia mersului si a caderii, iar regimentele au stindarde. La Enter regimentele pornesc unele spre
// altele, dar nu se lupta inca. Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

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
constexpr int kGrid = 241;           // terenul: 600 x 600 m
constexpr float kCell = 2.5f;
constexpr float kHalf = 300.0f;
constexpr float kStep = 0.05f;
constexpr int kHash = 150;           // grila spatiala: celule de 4 m
constexpr float kHashCell = 4.0f;
constexpr int kTerritory = 60;       // harta teritoriului: celule de 10 m

enum Type { Infantry = 0, Cavalry = 1, Ranged = 2 };
enum class Formation { Line, Column, Wedge };
enum class Tactic { Attack, Defend };
enum class RegState { Hold, Advance, Charge, Shoot, Melee, Blocked, Rout, Dead };
const char* kStateNames[] = {"pe pozitie", "inainteaza", "sarja", "trage", "corp la corp", "blocat", "fuge", "distrus"};
const char* kTypeNames[] = {"infanterie", "cavalerie", "arcasi"};
const char* kFormationNames[] = {"linie", "coloana", "pana"};

struct TypeStats {
    float walk, run;      // m/s
    float attack, defense;
    float interval;       // secunde intre doua lovituri corp la corp
    float range, reload, accuracy;
    float spacing;        // distanta in formatie
};
// [era][tip]: 0 = medieval, 1 = napoleonian (arcasii devin puscasi)
const TypeStats kStats[2][3] = {
    {{2.0f, 3.5f, 1.0f, 1.25f, 1.3f, 0.0f, 0.0f, 0.0f, 1.3f}, {3.5f, 8.0f, 1.4f, 1.0f, 1.1f, 0.0f, 0.0f, 0.0f, 2.6f}, {2.0f, 3.5f, 0.55f, 0.6f, 1.5f, 150.0f, 5.5f, 0.55f, 1.6f}},
    {{2.0f, 3.5f, 1.0f, 1.1f, 1.4f, 0.0f, 0.0f, 0.0f, 1.2f}, {3.5f, 8.5f, 1.5f, 0.9f, 1.1f, 0.0f, 0.0f, 0.0f, 2.6f}, {2.0f, 3.5f, 0.8f, 0.8f, 1.5f, 110.0f, 16.0f, 0.3f, 1.3f}},
};

glm::mat4 Basis(const glm::vec3& x, const glm::vec3& y, const glm::vec3& z, const glm::vec3& p)
{
    return glm::mat4(glm::vec4(x, 0.0f), glm::vec4(y, 0.0f), glm::vec4(z, 0.0f), glm::vec4(p, 1.0f));
}
glm::vec2 Perp(glm::vec2 d) { return {-d.y, d.x}; }

struct Soldier {
    glm::vec3 pos{0.0f};
    float yaw = 0.0f;
    int regiment = 0;
    bool alive = true, wounded = false;
    float fall = 0.0f;         // animatia caderii (0..1)
    float cooldown = 0.0f;
    float phase = 0.0f;        // pasul (animatia mersului)
    float swing = 0.0f;        // lovitura
    bool moving = false;
    int slot = 0;
};

struct Regiment {
    int army = 0;
    Type type = Infantry;
    std::vector<int> soldiers;
    glm::vec2 anchor{0.0f};    // centrul formatiei (tinta soldatilor)
    glm::vec2 facing{0.0f, 1.0f};
    glm::vec2 center{0.0f};    // centrul soldatilor in viata
    Formation formation = Formation::Line;
    RegState state = RegState::Hold;
    int target = -1;
    float morale = 1.0f;
    int initial = 0, alive = 0, lastAlive = 0;
    float reload = 0.0f;
    int ammo = 0;              // salve ramase (sagetile se termina)
    float chargeBonus = 1.0f;
};

struct ArmyConfig {
    std::string name, leader;
    glm::vec4 color;
    std::array<int, 3> regiments; // cate regimente din fiecare tip
    int size = 36;                // soldati pe regiment
    Formation formation = Formation::Line;
    Tactic tactic = Tactic::Attack;
    float morale = 0.8f;
    float deployZ = 0.0f;         // linia de desfasurare
};

struct Scenario {
    const char* name;
    const char* description;
    int era;
    std::array<ArmyConfig, 2> armies;
    int weather; // 0 senin, 1 ploaie, 2 ceata
    float hill;  // inaltimea dealului (avantajul de teren)
};

Scenario MakeScenario(int k)
{
    switch (k) {
    case 1:
        return {"Rovine 1395", "Mircea cel Batran asteapta in padure, langa mlastina; cavaleria otomana trece mlastina.", 0,
                {ArmyConfig{"Tara Romaneasca", "Mircea cel Batran", {0.95f, 0.8f, 0.15f, 1.0f}, {3, 2, 3}, 34, Formation::Line, Tactic::Defend, 0.85f, -95.0f},
                 ArmyConfig{"Imperiul Otoman", "Baiazid I", {0.8f, 0.15f, 0.15f, 1.0f}, {3, 5, 2}, 34, Formation::Wedge, Tactic::Attack, 0.75f, 110.0f}},
                0, 10.0f};
    case 2:
        return {"Waterloo 1815", "Wellington tine creasta de la Mont-Saint-Jean; Napoleon ataca in coloane, dupa o noapte ploioasa.", 1,
                {ArmyConfig{"Aliatii", "Wellington", {0.85f, 0.15f, 0.15f, 1.0f}, {4, 2, 3}, 36, Formation::Line, Tactic::Defend, 0.8f, -80.0f},
                 ArmyConfig{"Franta", "Napoleon", {0.15f, 0.3f, 0.85f, 1.0f}, {4, 3, 3}, 36, Formation::Column, Tactic::Attack, 0.85f, 110.0f}},
                1, 18.0f};
    default:
        return {"Hastings 1066", "Harold si zidul de scuturi pe dealul Senlac; William ataca cu arcasi, infanterie si cavalerie.", 0,
                {ArmyConfig{"Anglo-saxonii", "Harold Godwinson", {0.8f, 0.2f, 0.18f, 1.0f}, {6, 0, 1}, 36, Formation::Line, Tactic::Defend, 0.8f, -70.0f},
                 ArmyConfig{"Normanzii", "William Cuceritorul", {0.2f, 0.35f, 0.85f, 1.0f}, {3, 3, 2}, 36, Formation::Line, Tactic::Attack, 0.75f, 110.0f}},
                0, 22.0f};
    }
}

struct Arrow {
    glm::vec3 pos, vel;
    int army;
    float stuck = -1.0f; // >= 0: infipta in pamant (secunde de cand)
};

} // namespace

class BattleApp : public Application {
public:
    BattleApp() : Application({.title = "Proiect 29 - Recrearea luptelor istorice "}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(29, 256);

        atlas = LoadTexture(Asset("lupta.png"));
        grass = LoadTexture(Asset("iarba.png"));
        const char* names[] = {"soldat", "calaret", "arcas", "puscas"};
        for (int k = 0; k < 4; ++k) {
            parts[k][0].emplace(LoadObj(Asset(std::string(names[k]) + "_armata.obj")));
            parts[k][1].emplace(LoadObj(Asset(std::string(names[k]) + "_rest.obj")));
            for (int p = 0; p < 2; ++p) partInstances[k][p].Attach(*parts[k][p]);
        }
        flagParts[0].emplace(LoadObj(Asset("steag_armata.obj")));
        flagParts[1].emplace(LoadObj(Asset("steag_rest.obj")));
        for (int p = 0; p < 2; ++p) flagInstances[p].Attach(*flagParts[p]);
        arrowMesh.emplace(LoadObj(Asset("sageata.obj")));
        arrowInstances.Attach(*arrowMesh);
        treeMesh.emplace(LoadObj(Asset("copac.obj")));
        treeInstances.Attach(*treeMesh);
        objectiveMesh.emplace(shapes::Torus(1.0f, 0.06f, 48, 6));

        camera.nearPlane = 0.3f;
        camera.farPlane = 2500.0f;
        rig.mode = CameraRig::Mode::Free;
        rig.distance = 35.0f;
        rig.height = 15.0f;
        rig.smoothing = 3.0f;
        rig.cockpitOffset = {0.0f, 3.0f, 0.0f};
        rig.controller.moveSpeed = 60.0f;
        rig.ground = [this](float x, float z) { return terrain.HeightAt(x, z); };
        rig.clearance = 2.0f;
        glEnable(GL_DEPTH_TEST);

        // Sunetul: zgomotul luptei si sabiile (dupa numarul celor care se lupta), galopul (3D), salvele de
        // sageti si de muschete (3D), cornul la inceput, vantul, ploaia. In assets/sunete mai e click.wav.
        audio.Init();
        sounds.battle = audio.Load(Asset("sunete/lupta.wav"));
        sounds.swords = audio.Load(Asset("sunete/sabii.wav"));
        sounds.arrows = audio.Load(Asset("sunete/sageti.wav"));
        sounds.horn = audio.Load(Asset("sunete/corn.wav"));
        sounds.muskets = audio.Load(Asset("sunete/muschete.wav"));
        sounds.gallop = audio.Load(Asset("sunete/galop.wav"));
        sounds.wind = audio.Load(Asset("sunete/vant.wav"));
        sounds.rain = audio.Load(Asset("sunete/ploaie.wav"));
        battleVoice = audio.Play(sounds.battle, 0.0f, 1.0f, true);
        swordVoice = audio.Play(sounds.swords, 0.0f, 1.0f, true);
        gallopVoice = audio.Play3D(sounds.gallop, glm::vec3(0.0f), 0.0f, 1.0f, true, 30.0f);
        windVoice = audio.Play(sounds.wind, 0.2f, 1.0f, true);
        rainVoice = audio.Play(sounds.rain, 0.0f, 1.0f, true);

        LoadScenario(0);
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 1: campul de lupta (scenariul, terenul, armatele, plasarea)

    float Forest(glm::vec2 p) const // 0..1: cat de deasa e padurea
    {
        if (scenarioIndex != 1) return Hash(std::floor(p.x / 40.0f) * 3.1f + std::floor(p.y / 40.0f) * 7.7f) > 0.93f && std::abs(p.y) > 150.0f ? 1.0f : 0.0f;
        const float band = glm::smoothstep(-55.0f, -75.0f, p.y) * glm::smoothstep(-230.0f, -150.0f, p.y);
        return band * (0.6f + 0.4f * Hash(std::floor(p.x / 20.0f) * 1.7f + std::floor(p.y / 20.0f) * 5.3f));
    }

    float Marsh(glm::vec2 p) const // mlastina de la Rovine
    {
        if (scenarioIndex != 1) return 0.0f;
        return glm::smoothstep(35.0f, 15.0f, std::abs(p.y + 15.0f + 10.0f * std::sin(p.x * 0.02f))) * glm::smoothstep(220.0f, 150.0f, std::abs(p.x));
    }

    void BuildTerrain()
    {
        terrain = Heightfield::FromNoise(kGrid, kGrid, kCell, 4.0f, 0.02f, 4, 29 + static_cast<std::uint32_t>(scenarioIndex));
        for (int z = 0; z < kGrid; ++z) {
            for (int x = 0; x < kGrid; ++x) {
                const glm::vec2 p(static_cast<float>(x) * kCell - kHalf, static_cast<float>(z) * kCell - kHalf);
                float h = 0.0f;
                if (scenarioIndex == 0) { // dealul Senlac: creasta est-vest la nord
                    h = scenario.hill * std::exp(-std::pow((p.y + 75.0f) / 55.0f, 2.0f)) * glm::smoothstep(260.0f, 80.0f, std::abs(p.x));
                } else if (scenarioIndex == 1) { // valea cu mlastina, padurea pe panta de nord
                    h = scenario.hill * glm::smoothstep(-20.0f, -160.0f, p.y) - 3.0f * Marsh(p);
                } else { // Waterloo: doua creste joase (Mont-Saint-Jean si La Belle Alliance)
                    h = scenario.hill * std::exp(-std::pow((p.y + 85.0f) / 45.0f, 2.0f)) + 0.6f * scenario.hill * std::exp(-std::pow((p.y - 150.0f) / 50.0f, 2.0f));
                }
                terrain.At(x, z) += h;
            }
        }
        terrain.UpdateRange();
        MeshData mesh = terrain.BuildMesh(1);
        for (auto& v : mesh.vertices) { // mlastina mai inchisa, padurea mai verde
            const glm::vec2 p(v.position.x, v.position.z);
            const float m = Marsh(p), f = Forest(p);
            v.color = glm::vec4(glm::mix(glm::mix(glm::vec3(1.0f), glm::vec3(0.55f, 0.6f, 0.5f), m), glm::vec3(0.8f, 0.92f, 0.75f), f * 0.4f), 1.0f);
        }
        terrainMesh.emplace(mesh);
        std::vector<glm::mat4> trees;
        std::vector<glm::vec4> colors;
        std::uint32_t r = 2929;
        for (int i = 0; i < 4000 && trees.size() < 700; ++i) {
            const glm::vec2 p((Random01(r) - 0.5f) * 580.0f, (Random01(r) - 0.5f) * 580.0f);
            if (Random01(r) > Forest(p)) continue;
            const float s = 0.8f + 0.5f * Random01(r);
            trees.push_back(glm::scale(glm::translate(glm::mat4(1.0f), {p.x, terrain.HeightAt(p.x, p.y) - 0.2f, p.y}), glm::vec3(s)));
            colors.push_back(glm::vec4(0.3f + 0.15f * Random01(r), 0.5f + 0.15f * Random01(r), 0.2f, 1.0f));
        }
        treeInstances.Set(trees, colors);
    }

    void LoadScenario(int k)
    {
        scenarioIndex = k;
        scenario = MakeScenario(k);
        objective = {0.0f, scenario.armies[0].deployZ + 10.0f};
        BuildTerrain();
        DeployArmies();
        OverView();
    }

    // Regimentele fiecarei armate pe linia de desfasurare: arcasii in fata (la Waterloo in spate),
    // infanteria in centru, cavaleria pe flancuri.
    void DeployArmies()
    {
        soldiers.clear();
        regiments.clear();
        arrows.clear();
        simTime = 0.0f;
        running = false;
        started = false;
        winner = -1;
        objectivePoints = {0.0f, 0.0f};
        for (int a = 0; a < 2; ++a) {
            const ArmyConfig& cfg = scenario.armies[static_cast<std::size_t>(a)];
            const float facing = a == 0 ? 1.0f : -1.0f; // armata 0 la nord, priveste spre sud (+z)
            const float front = cfg.deployZ + facing * 18.0f, back = cfg.deployZ;
            auto place = [&](Type t, int count, float z, float spreadStart, bool flanks) {
                for (int i = 0; i < count; ++i) {
                    float x;
                    if (flanks) x = (i % 2 == 0 ? -1.0f : 1.0f) * (spreadStart + static_cast<float>(i / 2) * 32.0f);
                    else x = (static_cast<float>(i) - 0.5f * static_cast<float>(count - 1)) * 34.0f;
                    AddRegiment(a, t, {x, z}, {0.0f, facing}, cfg);
                }
            };
            const bool archersFront = scenario.era == 0;
            place(Infantry, cfg.regiments[Infantry], back, 0.0f, false);
            place(Ranged, cfg.regiments[Ranged], archersFront ? front : back - facing * 22.0f, 0.0f, false);
            const float infWidth = static_cast<float>(cfg.regiments[Infantry]) * 34.0f * 0.5f;
            place(Cavalry, cfg.regiments[Cavalry], back - facing * 6.0f, infWidth + 30.0f, true);
        }
        for (auto& r : regiments) {
            r.initial = r.alive = r.lastAlive = static_cast<int>(r.soldiers.size());
            r.ammo = scenario.era == 0 ? 18 : 1000;
        }
        UpdateCenters();
    }

    void AddRegiment(int army, Type type, glm::vec2 pos, glm::vec2 facing, const ArmyConfig& cfg)
    {
        Regiment r;
        r.army = army;
        r.type = type;
        r.anchor = pos;
        r.facing = facing;
        r.formation = type == Cavalry && cfg.formation == Formation::Column ? Formation::Line : cfg.formation;
        r.morale = cfg.morale;
        const int n = type == Cavalry ? std::max(8, cfg.size * 2 / 3) : cfg.size;
        const int id = static_cast<int>(regiments.size());
        std::uint32_t rng = 77u + static_cast<std::uint32_t>(id) * 13u;
        for (int i = 0; i < n; ++i) {
            Soldier s;
            s.regiment = id;
            s.slot = i;
            s.phase = Random01(rng) * 6.28f;
            s.cooldown = Random01(rng) * 2.0f;
            r.soldiers.push_back(static_cast<int>(soldiers.size()));
            soldiers.push_back(s);
        }
        regiments.push_back(r);
        for (int k = 0; k < n; ++k) {
            Soldier& s = soldiers[static_cast<std::size_t>(regiments.back().soldiers[static_cast<std::size_t>(k)])];
            const glm::vec2 p = SlotPosition(regiments.back(), k);
            s.pos = {p.x, terrain.HeightAt(p.x, p.y), p.y};
            s.yaw = std::atan2(-facing.x, -facing.y);
        }
    }

    // Locul soldatului k in formatia regimentului (in jurul ancorei, cu fata spre 'facing').
    glm::vec2 SlotPosition(const Regiment& r, int k) const
    {
        const TypeStats& st = kStats[scenario.era][r.type];
        const int n = static_cast<int>(r.soldiers.size());
        int col = 0, row = 0, width = 1;
        switch (r.formation) {
        case Formation::Line:
            width = std::max(1, (n + 2) / 3);
            col = k % width, row = k / width;
            break;
        case Formation::Column:
            width = 6;
            col = k % width, row = k / width;
            break;
        case Formation::Wedge: { // randul j are 2j + 1 soldati
            int j = 0, start = 0;
            while (start + 2 * j + 1 <= k) start += 2 * j + 1, ++j;
            width = 2 * j + 1;
            col = k - start;
            row = j;
            const glm::vec2 right = Perp(r.facing) * -1.0f;
            return r.anchor + right * ((static_cast<float>(col) - 0.5f * static_cast<float>(width - 1)) * st.spacing) - r.facing * (static_cast<float>(row) * st.spacing - 4.0f);
        }
        }
        const int rows = (n + width - 1) / width;
        const glm::vec2 right = Perp(r.facing) * -1.0f;
        return r.anchor + right * ((static_cast<float>(col) - 0.5f * static_cast<float>(width - 1)) * st.spacing) - r.facing * ((static_cast<float>(row) - 0.5f * static_cast<float>(rows - 1)) * st.spacing);
    }

    void UpdateCenters()
    {
        for (auto& r : regiments) {
            glm::vec2 c(0.0f);
            int n = 0;
            for (int i : r.soldiers) {
                const Soldier& s = soldiers[static_cast<std::size_t>(i)];
                if (!s.alive) continue;
                c += glm::vec2(s.pos.x, s.pos.z);
                ++n;
            }
            r.alive = n;
            if (n > 0) r.center = c / static_cast<float>(n);
            if (n == 0) r.state = RegState::Dead;
        }
    }

    void OverView()
    {
        rig.mode = CameraRig::Mode::Free;
        camera.SetPosition({-150.0f, 95.0f, 230.0f});
        camera.LookAt({10.0f, 0.0f, 10.0f});
    }

    // Cerinta 1: plasarea regimentelor inainte de lupta.
    void UpdatePlacement(const Input& in, float dt)
    {
        (void)in;
        (void)dt;
        // TODO (cerinta 1): in pregatire (!started), click + tragere pe teren muta regimentul de sub mouse
        // (ScreenRay + terrain.Raycast, cel mai apropiat r.center; mutati r.anchor si apelati SnapToFormation),
        // Q / E roteste regimentul selectat (r.facing), Shift + click muta obiectivul ('objective').
    }

    void SnapToFormation(Regiment& r)
    {
        for (std::size_t k = 0; k < r.soldiers.size(); ++k) {
            Soldier& s = soldiers[static_cast<std::size_t>(r.soldiers[k])];
            const glm::vec2 p = SlotPosition(r, static_cast<int>(k));
            s.pos = {p.x, terrain.HeightAt(p.x, p.y), p.y};
            s.yaw = std::atan2(-r.facing.x, -r.facing.y);
        }
        UpdateCenters();
    }

    // ---------------------------------------------------------------------------------------------
    // Grila spatiala (vecinii unui soldat in O(1))

    void BuildHash()
    {
        hashHead.assign(kHash * kHash, -1);
        hashNext.assign(soldiers.size(), -1);
        for (std::size_t i = 0; i < soldiers.size(); ++i) {
            const Soldier& s = soldiers[i];
            if (!s.alive) continue;
            const int c = HashCell(s.pos.x, s.pos.z);
            hashNext[i] = hashHead[static_cast<std::size_t>(c)];
            hashHead[static_cast<std::size_t>(c)] = static_cast<int>(i);
        }
    }
    static int HashCell(float x, float z)
    {
        const int cx = glm::clamp(static_cast<int>((x + kHalf) / kHashCell), 0, kHash - 1);
        const int cz = glm::clamp(static_cast<int>((z + kHalf) / kHashCell), 0, kHash - 1);
        return cz * kHash + cx;
    }
    template <typename F> void ForNear(glm::vec2 p, float radius, F&& f) const
    {
        const int r = static_cast<int>(std::ceil(radius / kHashCell));
        const int cx = glm::clamp(static_cast<int>((p.x + kHalf) / kHashCell), 0, kHash - 1);
        const int cz = glm::clamp(static_cast<int>((p.y + kHalf) / kHashCell), 0, kHash - 1);
        for (int z = std::max(0, cz - r); z <= std::min(kHash - 1, cz + r); ++z) {
            for (int x = std::max(0, cx - r); x <= std::min(kHash - 1, cx + r); ++x) {
                for (int i = hashHead[static_cast<std::size_t>(z * kHash + x)]; i >= 0; i = hashNext[static_cast<std::size_t>(i)]) f(i);
            }
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 2: AI-ul regimentelor (de doua ori pe secunda)

    const TypeStats& Stats(const Regiment& r) const { return kStats[scenario.era][r.type]; }
    const ArmyConfig& Config(int army) const { return scenario.armies[static_cast<std::size_t>(army)]; }

    // Cerinta 2: AI-ul regimentelor (de doua ori pe secunda).
    void ThinkRegiments()
    {
        // TODO (cerinta 2): starile regimentului (RegState): pe pozitie, inainteaza, sarja (cavaleria, cu
        // chargeBonus la prima ciocnire), trage (arcasii / puscasii in bataia armei, care se retrag cand vine
        // infanteria), corp la corp, blocat (un regiment prieten chiar in fata, care nu inainteaza), fuge.
        // Tactica armatei: la "aparare" regimentul asteapta pana vine inamicul aproape.
        // TODO (cerinta 2): morala: scade cu pierderile (r.lastAlive - r.alive), cu vecinii care fug, pe ploaie;
        // creste incet in repaus; sub 0.2 regimentul fuge, iar peste 0.45, departe de inamic, se regrupeaza.
        // Deocamdata fiecare regiment merge spre cel mai apropiat regiment inamic.
        for (auto& r : regiments) {
            if (r.state == RegState::Dead) continue;
            r.lastAlive = r.alive;
            int target = -1;
            float best = 1e9f;
            for (std::size_t j = 0; j < regiments.size(); ++j) {
                const Regiment& o = regiments[j];
                if (o.army == r.army || o.state == RegState::Dead) continue;
                const float d = glm::distance(o.center, r.center);
                if (d < best) best = d, target = static_cast<int>(j);
            }
            r.target = target;
            if (target < 0) {
                r.state = RegState::Hold;
                continue;
            }
            r.facing = glm::normalize(regiments[static_cast<std::size_t>(target)].center - r.center);
            r.state = best < 12.0f ? RegState::Melee : RegState::Advance;
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 3: lupta (miscarea soldatilor, corp la corp, tragerea)

    // Cerinta 4: viteza pe teren (factor 0..1.15).
    float TerrainSpeed(glm::vec2 p, glm::vec2 dir, Type type) const
    {
        (void)p;
        (void)dir;
        (void)type;
        // TODO (cerinta 4): mlastina (Marsh) si padurea (Forest) incetinesc, cavaleria mai mult; panta: la
        // urcare mai incet, la coborare putin mai repede; ploaia face noroi.
        return 1.0f;
    }

    // Cerinta 4: probabilitatea unei lovituri corp la corp a lui a asupra lui b.
    float HitChance(const Soldier& a, const Soldier& b) const
    {
        (void)a;
        (void)b;
        // TODO (cerinta 4): factorii de lupta: atacul lui a / apararea lui b (Stats), morala, sarja
        // (chargeBonus), panta (de sus se loveste mai usor), padurea (apara), zidul de scuturi (infanterie in
        // linie, la aparare), cei care fug sunt loviti din spate.
        return 0.3f;
    }

    void Hit(Soldier& s, std::uint32_t& rng)
    {
        s.alive = false;
        s.wounded = Random01(rng) < 0.45f;
        s.fall = 0.0f;
    }

    // Cerinta 3: soldatii (miscarea in formatie si lupta corp la corp).
    void UpdateSoldiers(float dt)
    {
        BuildHash();
        meleeCount = 0;
        for (std::size_t i = 0; i < soldiers.size(); ++i) {
            Soldier& s = soldiers[i];
            if (!s.alive) {
                s.fall = std::min(1.0f, s.fall + dt * 2.0f);
                continue;
            }
            Regiment& r = regiments[static_cast<std::size_t>(s.regiment)];
            const TypeStats& st = Stats(r);
            const glm::vec2 p(s.pos.x, s.pos.z);
            s.cooldown -= dt;
            s.swing = std::max(0.0f, s.swing - dt * 3.0f);
            const glm::vec2 goal = SlotPosition(r, s.slot);
            const float speed = r.state == RegState::Charge ? st.run : st.walk;
            // TODO (cerinta 3): lupta corp la corp. Fiecare soldat isi cauta cel mai apropiat adversar (ForNear
            // pe grila spatiala; mai departe cand regimentul e "corp la corp"), merge spre el, iar cand e la
            // distanta de lovire (calaretii ajung mai departe) se intoarce spre el si loveste o data la
            // st.interval secunde (s.cooldown, s.swing pentru animatie): cu probabilitatea HitChance, Hit(o).
            // Numarati in meleeCount cei care se lupta (pentru sunet). Cei din regimentele care fug pleaca spre
            // marginea lor de camp, alergand.
            glm::vec2 d = goal - p;
            const float len = glm::length(d);
            glm::vec2 move(0.0f);
            if (len > 0.15f) {
                const glm::vec2 dir = d / len;
                move = dir * std::min(len, speed * (len > 3.0f ? 1.15f : 1.0f) * TerrainSpeed(p, dir, r.type) * dt);
                s.yaw = std::atan2(-dir.x, -dir.y);
            } else {
                s.yaw = std::atan2(-r.facing.x, -r.facing.y);
            }
            // separarea de vecini (nu intra unii in altii)
            const float personal = r.type == Cavalry ? 1.6f : 0.75f;
            ForNear(p, 2.0f, [&](int j) {
                if (j == static_cast<int>(i)) return;
                const Soldier& o = soldiers[static_cast<std::size_t>(j)];
                const glm::vec2 q = p - glm::vec2(o.pos.x, o.pos.z);
                const float l = glm::length(q);
                const float minD = std::max(personal, regiments[static_cast<std::size_t>(o.regiment)].type == Cavalry ? 1.6f : 0.75f);
                if (l < minD && l > 1e-4f) move += q / l * (minD - l) * 0.5f;
            });
            s.moving = glm::length(move) > 0.2f * dt;
            if (s.moving) s.phase += glm::length(move) * (r.type == Cavalry ? 2.5f : 5.0f);
            glm::vec2 np = glm::clamp(p + move, glm::vec2(-kHalf + 5.0f), glm::vec2(kHalf - 5.0f));
            s.pos = {np.x, terrain.HeightAt(np.x, np.y), np.y};
        }
        for (auto& r : regiments) r.chargeBonus = std::max(1.0f, r.chargeBonus - dt * 0.5f);
    }

    // Ancora regimentului merge spre tinta cu viteza unitatii, ca formatia sa inainteze unita.
    void MoveAnchors(float dt)
    {
        for (auto& r : regiments) {
            if (r.state == RegState::Dead) continue;
            const TypeStats& st = Stats(r);
            if (r.state == RegState::Rout || r.state == RegState::Melee) {
                r.anchor = r.center;
                continue;
            }
            if ((r.state == RegState::Advance || r.state == RegState::Charge) && r.target >= 0) {
                const Regiment& t = regiments[static_cast<std::size_t>(r.target)];
                glm::vec2 dest = t.center;
                if (r.type == Ranged && r.ammo > 0 && t.type == Ranged) dest = t.center - glm::normalize(t.center - r.center) * st.range * 0.8f;
                if (r.type == Ranged && r.ammo > 0 && glm::distance(r.anchor, r.center) > 20.0f) dest = r.anchor; // retragerea in curs
                const glm::vec2 d = dest - r.anchor;
                const float len = glm::length(d);
                const float v = (r.state == RegState::Charge ? st.run : st.walk) * TerrainSpeed(r.anchor, len > 0.0f ? d / len : r.facing, r.type);
                if (len > 0.5f) r.anchor += d / len * std::min(len, v * dt);
                // ancora nu se departeaza de soldati (asteapta formatia)
                if (glm::distance(r.anchor, r.center) > 12.0f) r.anchor = r.center + glm::normalize(r.anchor - r.center) * 12.0f;
            }
        }
    }

    // Cerinta 3: tragerea (arcasii si puscasii).
    void UpdateRanged(float dt)
    {
        (void)dt;
        // TODO (cerinta 3): regimentele in starea "trage" trag o salva la st.reload secunde (r.reload; sagetile
        // se termina: r.ammo), fiecare soldat spre un soldat al regimentului tinta, cu o eroare care scade cu
        // precizia (st.accuracy, vremea, morala). Medieval: sageti balistice (Arrow, vector 'arrows', desenate
        // deja): unghiul de lansare pentru distanta d si diferenta de inaltime y, cu v = 45 m/s:
        // tan(a) = (v^2 - sqrt(v^4 - g(g d^2 + 2 y v^2))) / (g d); la impact lovesc soldatul de langa (scuturile
        // infanteriei si padurea opresc o parte). Waterloo: muschetele lovesc imediat, cu precizia scazand cu
        // distanta; pe ploaie praful de pusca ud rateaza. Sunetul salvei (sounds.arrows / sounds.muskets, 3D).
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 5: teritoriul controlat (harta in textura), obiectivul, sfarsitul luptei

    // Cerinta 5: teritoriul controlat (pentru statistici).
    void UpdateTerritory()
    {
        // TODO (cerinta 5): impartiti campul in kTerritory x kTerritory celule; o celula e a armatei a carei
        // influenta (suma soldatilor regimentelor care nu fug, impartita la 1 + (distanta / 30 m)^2) e clar mai
        // mare. territory[a] = numarul de celule ale armatei a (suprafata in hectare in statistici).
        territory = {0, 0};
    }

    // Cerinta 5: obiectivul si sfarsitul luptei.
    void CheckEnd(float dt)
    {
        (void)dt;
        // TODO (cerinta 5): obiectivul e tinut de armata care are singura soldati in raza de 30 m (timpul in
        // objectivePoints); armata cu sub 20% din soldati in lupta (vii si care nu fug) pierde: winner, banner,
        // sunetul cornului.
    }

    // ---------------------------------------------------------------------------------------------

    void Start()
    {
        if (!started) audio.Play(sounds.horn, 0.8f);
        started = true;
        running = true;
    }

    void Reset()
    {
        DeployArmies();
    }

    void Simulate(float dt)
    {
        simTime += dt;
        thinkTimer += dt;
        if (thinkTimer > 0.5f) {
            thinkTimer = 0.0f;
            UpdateCenters();
            ThinkRegiments();
        }
        MoveAnchors(dt);
        UpdateSoldiers(dt);
        UpdateRanged(dt);
        CheckEnd(dt);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        const float t = static_cast<float>(Time());
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_ENTER)) Start();
            if (in.WasKeyPressed(GLFW_KEY_SPACE) && started) running = !running;
            if (in.WasKeyPressed(GLFW_KEY_R)) Reset();
            if (in.WasKeyPressed(GLFW_KEY_O)) OverView();
            if (in.WasKeyPressed(GLFW_KEY_TAB) && !regiments.empty()) selected = (selected + 1) % static_cast<int>(regiments.size());
        }
        UpdatePlacement(in, dt);
        if (running) {
            const float total = dt * simSpeed;
            const int steps = static_cast<int>(std::ceil(total / kStep));
            for (int k = 0; k < steps; ++k) Simulate(total / static_cast<float>(steps));
        }
        territoryTimer += dt;
        if (territoryTimer > 0.5f) {
            territoryTimer = 0.0f;
            UpdateCenters();
            UpdateTerritory();
        }
        bannerTime = std::max(0.0f, bannerTime - dt);

        // camera: libera, sau dupa regimentul selectat (C)
        const Regiment& sel = regiments[static_cast<std::size_t>(glm::clamp(selected, 0, static_cast<int>(regiments.size()) - 1))];
        const glm::vec3 sc(sel.center.x, terrain.HeightAt(sel.center.x, sel.center.y), sel.center.y);
        const glm::vec3 z(-sel.facing.x, 0.0f, -sel.facing.y);
        rig.Update(in, dt, Basis(glm::cross(kUp, z), kUp, z, sc));
        audio.SetListener(camera);

        int charging = 0;
        for (const auto& r : regiments) charging += r.type == Cavalry && r.state == RegState::Charge ? 1 : 0;
        const float intensity = std::min(1.0f, static_cast<float>(meleeCount) / 120.0f);
        audio.SetVolume(battleVoice, running ? 0.15f + 0.5f * intensity : 0.05f);
        audio.SetVolume(swordVoice, running ? 0.6f * intensity : 0.0f);
        audio.SetVolume(gallopVoice, running && charging > 0 ? 0.8f : 0.0f);
        for (const auto& r : regiments) {
            if (r.type == Cavalry && r.state == RegState::Charge) audio.SetPosition(gallopVoice, {r.center.x, terrain.HeightAt(r.center.x, r.center.y), r.center.y});
        }
        audio.SetVolume(rainVoice, scenario.weather == 1 ? 0.4f : 0.0f);
        audio.SetVolume(windVoice, scenario.weather == 2 ? 0.1f : 0.2f);
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea

    int ModelIndex(Type t) const { return t == Ranged && scenario.era == 1 ? 3 : static_cast<int>(t); }

    void UpdateInstances(float t)
    {
        std::array<std::vector<glm::mat4>, 4> models;
        std::array<std::vector<glm::vec4>, 4> armyColors, restColors;
        for (const auto& s : soldiers) {
            const Regiment& r = regiments[static_cast<std::size_t>(s.regiment)];
            const int k = ModelIndex(r.type);
            glm::mat4 m = glm::rotate(glm::translate(glm::mat4(1.0f), s.pos), s.yaw, kUp);
            if (!s.alive) { // cazut: intins pe spate; ranitul pe jumatate ridicat
                const float a = (s.wounded ? 1.2f : 1.57f) * s.fall;
                if (r.type == Cavalry) m = glm::rotate(m, a, glm::vec3(0, 0, 1)); // calul cade pe o parte
                else m = glm::rotate(glm::translate(m, {0.0f, 0.15f * s.fall, 0.0f}), a, glm::vec3(1, 0, 0));
            } else {
                if (s.moving) m = glm::translate(m, {0.0f, std::abs(std::sin(s.phase)) * (r.type == Cavalry ? 0.12f : 0.05f), 0.0f});
                if (s.swing > 0.0f) m = glm::rotate(m, -0.35f * std::sin(s.swing * 3.14f), glm::vec3(1, 0, 0));
            }
            models[static_cast<std::size_t>(k)].push_back(m);
            glm::vec4 c = Config(r.army).color;
            if (!s.alive) c *= glm::vec4(0.55f, 0.55f, 0.55f, 1.0f);
            armyColors[static_cast<std::size_t>(k)].push_back(c);
            restColors[static_cast<std::size_t>(k)].push_back(s.alive ? glm::vec4(1.0f) : glm::vec4(0.6f, 0.6f, 0.6f, 1.0f));
        }
        for (int k = 0; k < 4; ++k) {
            partInstances[k][0].Set(models[static_cast<std::size_t>(k)], armyColors[static_cast<std::size_t>(k)]);
            partInstances[k][1].Set(models[static_cast<std::size_t>(k)], restColors[static_cast<std::size_t>(k)]);
        }
        std::vector<glm::mat4> flags;
        std::vector<glm::vec4> flagColors, white;
        for (std::size_t i = 0; i < regiments.size(); ++i) {
            const Regiment& r = regiments[i];
            if (r.state == RegState::Dead) continue;
            const glm::vec3 p(r.center.x, terrain.HeightAt(r.center.x, r.center.y), r.center.y);
            glm::mat4 m = glm::translate(glm::mat4(1.0f), p + glm::vec3(0.0f, 1.5f, 0.0f));
            m = glm::rotate(m, std::atan2(-r.facing.x, -r.facing.y) + 0.2f * std::sin(t * 1.7f + static_cast<float>(i)), kUp);
            if (r.state == RegState::Rout) m = glm::rotate(m, 0.6f, glm::vec3(0, 0, 1)); // stindardul aplecat
            flags.push_back(m);
            flagColors.push_back(static_cast<int>(i) == selected ? glm::vec4(1.0f, 0.95f, 0.4f, 1.0f) : Config(r.army).color);
            white.push_back(glm::vec4(1.0f));
        }
        flagInstances[0].Set(flags, flagColors);
        flagInstances[1].Set(flags, white);
        std::vector<glm::mat4> am;
        for (const auto& a : arrows) {
            const glm::vec3 v = a.stuck >= 0.0f ? glm::vec3(0.3f, -1.0f, 0.2f) : a.vel;
            const glm::vec3 z = -glm::normalize(v);
            const glm::vec3 x = glm::normalize(glm::cross(std::abs(z.y) > 0.95f ? glm::vec3(1, 0, 0) : kUp, z));
            am.push_back(Basis(x, glm::cross(z, x), z, a.pos));
        }
        arrowInstances.Set(am);
    }

    void DrawScene()
    {
        lit.Draw(*terrainMesh, glm::mat4(1.0f), Material{.texture = &grass, .uvScale = glm::vec2(75.0f), .specular = 0.05f, .vertexColor = true});
        auto inst = [&](const Mesh& mesh, const InstanceBuffer& ib, const Material& m) {
            if (ib.Count() > 0) lit.DrawInstanced(mesh, ib, m);
        };
        for (int k = 0; k < 4; ++k) {
            for (int p = 0; p < 2; ++p) inst(*parts[k][p], partInstances[k][p], Material{.texture = &atlas, .specular = p == 1 ? 0.3f : 0.1f, .vertexColor = true});
        }
        for (int p = 0; p < 2; ++p) inst(*flagParts[p], flagInstances[p], Material{.texture = &atlas, .specular = 0.1f, .vertexColor = true});
        inst(*treeMesh, treeInstances, Material{.texture = &atlas, .specular = 0.05f, .vertexColor = true});
        inst(*arrowMesh, arrowInstances, Material{.texture = &atlas, .specular = 0.2f});
        const glm::vec4 oc = objectiveOwner >= 0 ? Config(objectiveOwner).color : glm::vec4(1.0f);
        lit.Draw(*objectiveMesh, glm::scale(glm::translate(glm::mat4(1.0f), {objective.x, terrain.HeightAt(objective.x, objective.y) + 0.5f, objective.y}), glm::vec3(30.0f, 1.0f, 30.0f)),
                 Material{.color = oc, .emissive = glm::vec3(oc) * 0.6f, .unlit = true});
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        UpdateInstances(t);
        Environment env = DayNight(scenarioIndex == 2 ? 15.0f : 11.0f, scenario.weather == 2 ? 0.006f : scenario.weather == 1 ? 0.002f : 0.0f);
        if (scenario.weather == 1) env.sunColor *= 0.6f, env.ambient *= 0.9f;
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights(LightSet{});
        // TODO (cerintele comune): umbrele (shadow mapping) soldatilor, cailor, stindardelor si copacilor,
        // de la soare, intr-o zona din jurul locului privit de camera.
        frame->Upload();
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawScene();
        sky.Draw(env, t, scenario.weather == 0 ? 0.4f : 0.9f);
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 1 si 5: editorul (inainte de lupta), controlul simularii, statisticile

    void OnGui() override
    {
        char line[200];
        std::snprintf(line, sizeof line, "%s   %s   timp %02d:%02d   camera: %s", scenario.name, !started ? "PREGATIRE" : running ? "lupta" : "PAUZA", static_cast<int>(simTime) / 60,
                      static_cast<int>(simTime) % 60, rig.ModeName());
        Hud("Proiect 29 - Recrearea luptelor istorice",
            {"Enter: incepe lupta   Spatiu: pauza   R: reset   Tab: regimentul urmator   C: camera dupa regiment   O: vedere de ansamblu", line});
        if (bannerTime > 0.0f) HudBanner(banner, {1.0f, 0.9f, 0.4f, std::min(1.0f, bannerTime)});

        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 410.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(400.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Batalia");
        audio.Gui();
        int sc = scenarioIndex;
        static const char* kScenarios[] = {"Hastings 1066", "Rovine 1395", "Waterloo 1815"};
        if (ImGui::Combo("scenariul", &sc, kScenarios, 3)) LoadScenario(sc);
        ImGui::TextWrapped("%s", scenario.description);
        // TODO (cerinta 5): butoanele Start, Pauza, Reset si slider-ul vitezei simularii (simSpeed: mai multi
        // pasi de kStep pe cadru).
        // TODO (cerinta 1): parametrii luptei, doar inainte de start: vremea, inaltimea dealului (BuildTerrain),
        // pentru fiecare armata numarul de regimente din fiecare tip, soldatii pe regiment, formatia, tactica,
        // morala (dupa schimbare: DeployArmies).
        // TODO (cerinta 5): statisticile in timp real: soldatii ramasi din fiecare tip (pe armate), ranitii,
        // mortii, timpul scurs, suprafata controlata (territory, in hectare), timpul pe obiectiv; tabelul
        // regimentelor cu starea, soldatii si morala.
        ImGui::Text("regimente: %d   soldati: %d", static_cast<int>(regiments.size()), static_cast<int>(soldiers.size()));
        ImGui::End();
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    struct { int battle = -1, swords = -1, arrows = -1, horn = -1, muskets = -1, gallop = -1, wind = -1, rain = -1; } sounds;
    int battleVoice = -1, swordVoice = -1, gallopVoice = -1, windVoice = -1, rainVoice = -1;

    gl::Texture2D atlas, grass;
    std::array<std::array<std::optional<Mesh>, 2>, 4> parts;
    std::array<std::array<InstanceBuffer, 2>, 4> partInstances;
    std::array<std::optional<Mesh>, 2> flagParts;
    std::array<InstanceBuffer, 2> flagInstances;
    std::optional<Mesh> arrowMesh, treeMesh, terrainMesh, objectiveMesh;
    InstanceBuffer arrowInstances, treeInstances;

    Heightfield terrain;
    Scenario scenario = MakeScenario(0);
    int scenarioIndex = 0;
    std::vector<Soldier> soldiers;
    std::vector<Regiment> regiments;
    std::vector<Arrow> arrows;
    std::vector<int> hashHead, hashNext;
    std::uint32_t rng = 1395;
    glm::vec2 objective{0.0f};
    int objectiveOwner = -1;
    std::array<float, 2> objectivePoints{0.0f, 0.0f};
    std::array<int, 2> territory{0, 0};
    int meleeCount = 0;
    float simTime = 0.0f, thinkTimer = 0.0f, territoryTimer = 0.0f;
    bool running = false, started = false;
    float simSpeed = 1.0f;
    int winner = -1;
    int selected = 0, dragging = -1;
    glm::vec2 dragOffset{0.0f};
    std::string banner;
    float bannerTime = 0.0f;

    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static BattleApp app;
    return app.Run();
}
