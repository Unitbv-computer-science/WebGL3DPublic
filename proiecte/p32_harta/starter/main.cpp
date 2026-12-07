// Proiect 32 - Harta dinamica (cod de baza)
//
// O insula cu un sat, o moara, un port, un turn de veghe, ruine si o padure. Jucatorul (persoana a treia, WASD)
// exploreaza insula, descopera locatiile si rezolva trei sarcini (E langa personaje). Personajele se plimba, iar
// negustorul merge din locatie in locatie. Harta (minihartă in colt) are deocamdata doar cadrul: textura ei nu
// e randata, nu se roteste, iconitele sunt doar locatiile descoperite, fara filtru, navigare sau fog of war.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);
constexpr float kHalf = 300.0f; // insula: [-300, 300] pe X si Z
constexpr int kFog = 128;        // rezolutia fog of war

glm::vec2 Rotate(glm::vec2 v, float a)
{
    const float c = std::cos(a), s = std::sin(a);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}
glm::vec2 XZ(const glm::vec3& v) { return {v.x, v.z}; }
// Conventia: modelul e rotit cu yaw in jurul lui Y; inainte = -Z local => (-sin yaw, -cos yaw) in XZ.
glm::vec2 Forward(float yaw) { return {-std::sin(yaw), -std::cos(yaw)}; }

// ---------------------------------------------------------------------------------------------
// Iconitele

enum IconType { IconPlayer, IconNpc, IconMerchant, IconQuestNew, IconQuestObjective, IconQuestReturn, IconLocation, IconRumor, IconTarget, kIconTypes };
enum Shape { ShapeTriangle, ShapeCircle, ShapeSquare, ShapeDiamond, ShapeStar, ShapeExclamation, ShapeQuestion, ShapeFlag, kShapes };
const char* kShapeNames[kShapes] = {"triunghi", "cerc", "patrat", "romb", "stea", "semnul !", "semnul ?", "steag"};

struct IconStyle {
    const char* name;
    int shape;
    glm::vec4 color;
    float size;
    bool show = true;
    bool label = false; // numele langa iconita
};

std::array<IconStyle, kIconTypes> DefaultStyles()
{
    return {{
        {"jucatorul", ShapeTriangle, {1.0f, 0.95f, 0.3f, 1.0f}, 11.0f},
        {"personaj", ShapeCircle, {0.35f, 0.75f, 1.0f, 1.0f}, 6.0f},
        {"negustor", ShapeSquare, {1.0f, 0.6f, 0.2f, 1.0f}, 6.5f},
        {"sarcina noua", ShapeExclamation, {1.0f, 0.85f, 0.1f, 1.0f}, 9.0f},
        {"obiectiv", ShapeStar, {1.0f, 0.3f, 0.25f, 1.0f}, 9.0f},
        {"sarcina de predat", ShapeQuestion, {0.4f, 1.0f, 0.4f, 1.0f}, 9.0f},
        {"locatie", ShapeFlag, {0.95f, 0.95f, 0.95f, 1.0f}, 8.0f, true, true},
        {"locatie nedescoperita", ShapeQuestion, {0.6f, 0.6f, 0.65f, 1.0f}, 7.0f},
        {"tinta navigarii", ShapeDiamond, {0.2f, 1.0f, 0.9f, 1.0f}, 8.0f},
    }};
}

ImU32 Col(const glm::vec4& c, float alpha) { return ImGui::ColorConvertFloat4ToU32(ImVec4(c.r, c.g, c.b, c.a * alpha)); }
ImVec2 V(glm::vec2 v) { return {v.x, v.y}; }

// Deseneaza o iconita centrata in p; dir = directia (pe ecran) pentru triunghi.
void DrawIcon(ImDrawList* dl, glm::vec2 p, const IconStyle& st, float alpha, glm::vec2 dir = {0.0f, -1.0f})
{
    const float s = st.size;
    const ImU32 fill = Col(st.color, alpha), edge = Col({0.05f, 0.05f, 0.08f, 0.9f}, alpha);
    switch (st.shape) {
    case ShapeTriangle: {
        const glm::vec2 side(-dir.y, dir.x);
        const glm::vec2 a = p + dir * s, b = p - dir * s * 0.7f + side * s * 0.65f, c = p - dir * s * 0.7f - side * s * 0.65f, m = p - dir * s * 0.3f;
        dl->AddTriangleFilled(V(a), V(b), V(m), fill);
        dl->AddTriangleFilled(V(a), V(m), V(c), fill);
        dl->AddQuad(V(a), V(b), V(m), V(c), edge, 1.5f);
        break;
    }
    case ShapeCircle:
        dl->AddCircleFilled(V(p), s, fill, 16);
        dl->AddCircle(V(p), s, edge, 16, 1.5f);
        break;
    // TODO (cerinta 3): celelalte forme (patrat, romb, stea, semnele ! si ?, steag), cu contur inchis.
    default:
        break;
    }
}

const char* KeyName(int key)
{
    static char buf[16];
    if ((key >= GLFW_KEY_A && key <= GLFW_KEY_Z) || (key >= GLFW_KEY_0 && key <= GLFW_KEY_9)) {
        buf[0] = static_cast<char>(key);
        buf[1] = 0;
        return buf;
    }
    if (key >= GLFW_KEY_F1 && key <= GLFW_KEY_F12) {
        std::snprintf(buf, sizeof buf, "F%d", key - GLFW_KEY_F1 + 1);
        return buf;
    }
    switch (key) {
    case GLFW_KEY_MINUS: return "-";
    case GLFW_KEY_EQUAL: return "=";
    case GLFW_KEY_TAB: return "Tab";
    case GLFW_KEY_SPACE: return "Spatiu";
    case GLFW_KEY_COMMA: return ",";
    case GLFW_KEY_PERIOD: return ".";
    case GLFW_KEY_LEFT_BRACKET: return "[";
    case GLFW_KEY_RIGHT_BRACKET: return "]";
    case GLFW_KEY_KP_ADD: return "Num +";
    case GLFW_KEY_KP_SUBTRACT: return "Num -";
    default: std::snprintf(buf, sizeof buf, "tasta %d", key); return buf;
    }
}

// ---------------------------------------------------------------------------------------------
// Lumea: locatii, personaje, sarcini

struct Location {
    const char* name;
    glm::vec3 center{0.0f};
    float radius = 30.0f;
    bool discovered = false;
};

struct Npc {
    const char* name;
    int home = 0;            // locatia
    glm::vec4 color{1.0f};
    bool merchant = false;
    glm::vec3 pos{0.0f};
    float yaw = 0.0f;
    glm::vec3 goal{0.0f};
    float wait = 0.0f, walk = 0.0f;
    int leg = 0;             // negustorul: urmatoarea locatie din traseu
    bool known = false;      // iconita apare pe harta
};

enum class QuestState { Hidden, Available, Active, Return, Done };
struct Quest {
    const char* title;
    const char* text;
    int giver;               // personajul
    int prerequisite = -1;       // sarcina care trebuie terminata inainte
    glm::vec3 objective{0.0f};
    const char* objectiveName;
    QuestState state = QuestState::Hidden;
};

// Un element care poate aparea pe harta (cu estompare proprie).
struct MapIcon {
    int type = 0;
    glm::vec3 pos{0.0f};
    float yaw = 0.0f;
    std::string label;
    bool want = false;       // ar trebui sa fie vizibila (logic)
    float alpha = 0.0f;      // estomparea (0..1), se apropie treptat de want
};

enum Action { ActMap, ActFull, ActOrient, ActZoomIn, ActZoomOut, ActTarget, ActInteract, ActRelief, kActions };
const char* kActionNames[kActions] = {"afiseaza / ascunde harta", "minihartă / ecran complet", "modul de orientare", "zoom +", "zoom -",
                                      "urmatorul obiectiv", "interactiune", "relief umbrit"};

} // namespace

class MapApp : public Application {
public:
    MapApp() : Application({.title = "Proiect 32 - Harta dinamica "}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(32, 256);
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->AddFontDefault();
        ImFontConfig cfg;
        cfg.SizePixels = 22.0f;
        bigFont = io.Fonts->AddFontDefault(&cfg);

        atlas = LoadTexture(Asset("harta.png"));
        detail = LoadTexture(Asset("teren.png"));
        water = LoadTexture(Asset("apa.png"));
        auto mesh = [&](const char* name) { return std::make_unique<Mesh>(LoadObj(Asset(name))); };
        personMesh = mesh("om.obj");
        houseMesh = mesh("casa.obj");
        towerMesh = mesh("turn.obj");
        millMesh = mesh("moara.obj");
        ruinMesh = mesh("ruina.obj");
        chestMesh = mesh("cufar.obj");
        logsMesh = mesh("lemne.obj");
        flagMesh = mesh("steag.obj");
        wellMesh = mesh("fantana.obj");
        treeMesh = mesh("copac.obj");
        pineMesh = mesh("brad.obj");
        rockMesh = mesh("stanca.obj");
        boatMesh = mesh("barca.obj");
        pierMesh = mesh("debarcader.obj");
        beamMesh.emplace(shapes::Cylinder(0.6f, 60.0f, 16, false));
        arrowMesh.emplace(shapes::Transformed(shapes::Cone(0.35f, 1.1f, 12), glm::rotate(glm::mat4(1.0f), -1.5708f, glm::vec3(1, 0, 0)))); // varful spre -Z
        MeshData quad = shapes::Transformed(geometry::Grid(1600.0f, 1600.0f, 1, 1), glm::mat4(1.0f));
        for (auto& v : quad.vertices) v.texCoords *= 80.0f;
        waterMesh.emplace(quad);
        treeInstances.Attach(*treeMesh);
        pineInstances.Attach(*pineMesh);
        houseInstances.Attach(*houseMesh);
        rockInstances.Attach(*rockMesh);
        BuildWorld();

        // harta: randata de sus in textura; fog of war: RGBA 128 x 128 (alpha = cat e de ascuns)
        mapTarget.emplace(512, 512, gl::Framebuffer::Kind::ColorDepth);
        explored.assign(kFog * kFog, 0.0f);
        fogPixels.assign(kFog * kFog * 4, 0);
        glGenTextures(1, &fogTexture);
        glBindTexture(GL_TEXTURE_2D, fogTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kFog, kFog, 0, GL_RGBA, GL_UNSIGNED_BYTE, fogPixels.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        styles = DefaultStyles();

        camera.nearPlane = 0.3f;
        camera.farPlane = 1600.0f;
        rig.mode = CameraRig::Mode::Follow;
        rig.distance = 7.0f;
        rig.height = 3.0f;
        rig.smoothing = 5.0f;
        rig.cockpitOffset = {0.0f, 1.6f, -0.2f};
        rig.ground = [this](float x, float z) { return terrain.HeightAt(x, z); };
        rig.clearance = 0.6f;
        glEnable(GL_DEPTH_TEST);

        // Sunetul: ambianta (pasari, vant), valurile la port (3D), pasii, sunete pentru sarcini si descoperiri.
        audio.Init();
        sounds.birds = audio.Load(Asset("sunete/pasari.wav"));
        sounds.wind = audio.Load(Asset("sunete/vant.wav"));
        sounds.waves = audio.Load(Asset("sunete/valuri.wav"));
        sounds.step = audio.Load(Asset("sunete/pasi.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        sounds.ping = audio.Load(Asset("sunete/ping.wav"));
        sounds.quest = audio.Load(Asset("sunete/sarcina.wav"));
        sounds.done = audio.Load(Asset("sunete/gata.wav"));
        sounds.place = audio.Load(Asset("sunete/locatie.wav"));
        sounds.chest = audio.Load(Asset("sunete/cufar.wav"));
        audio.Play(sounds.birds, 0.35f, 1.0f, true);
        audio.Play(sounds.wind, 0.15f, 1.0f, true);
        audio.Play3D(sounds.waves, locations[2].center + glm::vec3(0.0f, 0.0f, 0.0f), 0.8f, 1.0f, true, 15.0f);
        Restart();
    }

    // ---------------------------------------------------------------------------------------------
    // Insula: teren procedural + masca radiala; locatiile se aplatizeaza.

    void BuildWorld()
    {
        Heightfield noise = Heightfield::FromNoise(201, 201, 3.0f, 1.0f, 0.007f, 5, 32);
        noise.UpdateRange();
        terrain = Heightfield(201, 201, 3.0f);
        for (int z = 0; z < 201; ++z) {
            for (int x = 0; x < 201; ++x) {
                const glm::vec2 w((x - 100) * 3.0f, (z - 100) * 3.0f);
                const float n = (noise.At(x, z) - noise.MinHeight()) / std::max(0.001f, noise.MaxHeight() - noise.MinHeight());
                const float r = glm::length(w * glm::vec2(1.0f, 1.15f)) / 285.0f;
                const float m = 1.0f - glm::smoothstep(0.55f, 1.0f, r);
                terrain.At(x, z) = (n * 42.0f + 3.0f) * m - 7.0f * (1.0f - m);
            }
        }
        // locatiile (numele apar pe harta dupa ce sunt descoperite)
        locations = {{"Satul Vadu", {-40.0f, 0.0f, 30.0f}, 34.0f},   {"Moara de pe deal", {70.0f, 0.0f, -70.0f}, 22.0f},
                     {"Portul", {0.0f, 0.0f, 0.0f}, 26.0f},          {"Turnul de veghe", {-140.0f, 0.0f, -110.0f}, 20.0f},
                     {"Ruinele", {150.0f, 0.0f, 10.0f}, 24.0f},      {"Padurea Neagra", {-150.0f, 0.0f, 90.0f}, 36.0f}};
        // portul: pe tarm, spre sud-est (primul punct sub apa pe directia data, putin inapoi)
        const glm::vec2 dir = glm::normalize(glm::vec2(0.55f, 1.0f));
        float rr = 40.0f;
        while (rr < 290.0f && terrain.HeightAt(dir.x * rr, dir.y * rr) > 0.4f) rr += 2.0f;
        portDir = dir;
        locations[2].center = glm::vec3(dir.x * (rr - 18.0f), 0.0f, dir.y * (rr - 18.0f));
        for (auto& l : locations) {
            const float h = std::max(2.2f, terrain.HeightAt(l.center.x, l.center.z));
            terrain.Flatten(XZ(l.center), glm::vec2(l.radius * 0.6f), &l == &locations[2] ? 2.0f : h, l.radius * 0.5f);
        }
        terrain.UpdateRange();
        for (auto& l : locations) l.center.y = Ground(l.center.x, l.center.z);

        MeshData td = terrain.BuildMesh(1);
        std::uint32_t r = 3232;
        for (auto& v : td.vertices) {
            const float h = v.position.y, n = 0.92f + 0.16f * Random01(r);
            glm::vec3 c(0.42f, 0.6f, 0.3f);                                          // iarba
            if (h < 2.4f) c = glm::mix(glm::vec3(0.86f, 0.79f, 0.56f), c, glm::smoothstep(1.6f, 2.4f, h)); // nisip
            if (h < 0.0f) c = glm::vec3(0.7f, 0.64f, 0.46f) * (1.0f + h * 0.05f);
            if (v.normal.y < 0.82f || h > 34.0f) c = glm::mix(c, glm::vec3(0.52f, 0.5f, 0.47f), 0.8f); // stanca
            v.color = glm::vec4(c * n, 1.0f);
        }
        terrainMesh.emplace(td);

        // casele satului, fantana, ruinele, turnul, moara, portul
        houses.clear();
        const glm::vec3 village = locations[0].center;
        for (int i = 0; i < 7; ++i) {
            const float a = i / 7.0f * 6.2832f + 0.3f;
            const glm::vec3 p = village + glm::vec3(std::cos(a) * 18.0f, 0.0f, std::sin(a) * 15.0f);
            houses.push_back(glm::rotate(glm::translate(glm::mat4(1.0f), {p.x, Ground(p.x, p.z) - 0.2f, p.z}), -a - 1.5708f, kUp));
            obstacles.push_back(glm::vec3(p.x, p.z, 4.2f));
        }
        chimney = glm::vec3(houses[0] * glm::vec4(1.8f, 4.9f, 1.0f, 1.0f));
        houseInstances.Set(houses);
        wellPos = village;
        obstacles.push_back(glm::vec3(wellPos.x, wellPos.z, 1.3f));
        towerPos = locations[3].center;
        obstacles.push_back(glm::vec3(towerPos.x, towerPos.z, 3.0f));
        millPos = locations[1].center + glm::vec3(4.0f, -0.3f, -3.0f);
        obstacles.push_back(glm::vec3(millPos.x, millPos.z, 2.6f));
        ruinPos = locations[4].center;
        pierModel = glm::translate(glm::mat4(1.0f), locations[2].center + glm::vec3(portDir.x, 0.0f, portDir.y) * 22.0f + glm::vec3(0.0f, 1.2f, 0.0f)) *
                    glm::rotate(glm::mat4(1.0f), std::atan2(-portDir.x, -portDir.y), kUp);
        boatPos = locations[2].center + glm::vec3(portDir.x, 0.0f, portDir.y) * 26.0f + glm::vec3(-portDir.y, 0.0f, portDir.x) * 5.0f;

        // copaci (padurea e deasa), stanci
        std::vector<glm::mat4> treesM, pinesM, rocksM;
        std::vector<glm::vec4> treesC, pinesC;
        for (int i = 0; i < 20000 && treesM.size() + pinesM.size() < 650; ++i) {
            const glm::vec2 p((Random01(r) - 0.5f) * 560.0f, (Random01(r) - 0.5f) * 560.0f);
            const float h = Ground(p.x, p.y);
            if (h < 3.0f || terrain.NormalAt(p.x, p.y).y < 0.8f) continue;
            const bool forest = glm::distance(p, XZ(locations[5].center)) < 60.0f;
            bool skip = !forest && Random01(r) > 0.25f;
            for (std::size_t k = 0; k < locations.size(); ++k) {
                if (k != 5 && glm::distance(p, XZ(locations[k].center)) < locations[k].radius + 4.0f) skip = true;
            }
            if (forest && glm::distance(p, XZ(locations[5].center)) < 9.0f) skip = true; // poiana cu lemnele
            if (skip) continue;
            const glm::mat4 m = glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), {p.x, h - 0.2f, p.y}), Random01(r) * 6.28f, kUp), glm::vec3(0.8f + 0.5f * Random01(r)));
            const glm::vec4 c(0.85f + 0.25f * Random01(r), 0.9f + 0.15f * Random01(r), 0.85f, 1.0f);
            if (forest || h > 20.0f || Random01(r) < 0.3f) pinesM.push_back(m), pinesC.push_back(c);
            else treesM.push_back(m), treesC.push_back(c);
            obstacles.push_back(glm::vec3(p.x, p.y, 0.6f));
        }
        for (int i = 0; i < 60; ++i) {
            const glm::vec2 p((Random01(r) - 0.5f) * 540.0f, (Random01(r) - 0.5f) * 540.0f);
            const float h = Ground(p.x, p.y);
            if (h < 1.0f) continue;
            rocksM.push_back(glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), {p.x, h - 0.4f, p.y}), Random01(r) * 6.28f, kUp), glm::vec3(0.8f + 1.2f * Random01(r))));
        }
        treeInstances.Set(treesM, treesC);
        pineInstances.Set(pinesM, pinesC);
        rockInstances.Set(rocksM);

        // drumurile: sat - moara - ruine, sat - port, sat - turn, sat - padure (spline pe teren)
        roads.clear();
        auto road = [&](glm::vec3 a, glm::vec3 b) {
            std::vector<glm::vec3> pts;
            for (int k = 0; k <= 10; ++k) {
                glm::vec3 p = glm::mix(a, b, k / 10.0f);
                const glm::vec2 side = glm::normalize(glm::vec2(-(b - a).z, (b - a).x));
                p += glm::vec3(side.x, 0.0f, side.y) * std::sin(k * 0.9f) * 6.0f * (k > 0 && k < 10 ? 1.0f : 0.0f);
                p.y = Ground(p.x, p.z);
                pts.push_back(p);
            }
            Spline s(pts, false);
            MeshData d = s.BuildRibbon(3.2f, 1.5f, 6.0f, 0.12f);
            for (auto& v : d.vertices) v.position.y = Ground(v.position.x, v.position.z) + 0.12f; // lipit de teren
            roads.emplace_back(d);
        };
        road(locations[0].center, locations[1].center);
        road(locations[1].center, locations[4].center);
        road(locations[0].center, locations[2].center);
        road(locations[0].center, locations[3].center);
        road(locations[0].center, locations[5].center);

        // personajele
        npcs = {{"Ana", 0, {0.85f, 0.25f, 0.25f, 1.0f}}, {"Ion", 0, {0.3f, 0.4f, 0.85f, 1.0f}},   {"Maria", 0, {0.3f, 0.7f, 0.35f, 1.0f}},
                {"Morarul Vasile", 1, {0.95f, 0.95f, 0.9f, 1.0f}}, {"Paznicul Toma", 2, {0.2f, 0.25f, 0.45f, 1.0f}}, {"Pescarul Gheorghe", 2, {0.2f, 0.6f, 0.65f, 1.0f}},
                {"Strajerul Mihai", 3, {0.45f, 0.3f, 0.2f, 1.0f}}, {"Negustorul Avram", 0, {0.95f, 0.75f, 0.2f, 1.0f}, true}};
        quests = {{"Cufarul pierdut", "Ana si-a pierdut cufarul cu zestrea la ruine. Adu-l inapoi.", 0, -1, ruinPos + glm::vec3(2.0f, 0.0f, 3.0f), "cufarul"},
                  {"Lemne pentru moara", "Morarul are nevoie de lemne din poiana din Padurea Neagra.", 3, -1, locations[5].center, "lemnele"},
                  {"Semnalul din turn", "Paznicul portului vrea sa stie daca strajerul din turn a vazut corabii.", 4, 0, towerPos + glm::vec3(0.0f, 0.0f, -6.0f), "turnul"}};
        for (auto& q : quests) q.objective.y = Ground(q.objective.x, q.objective.z);
    }

    float Ground(float x, float z) const { return terrain.HeightAt(x, z); }

    void Restart()
    {
        player = {};
        player.pos = locations[0].center + glm::vec3(0.0f, 0.0f, 8.0f);
        player.pos.y = Ground(player.pos.x, player.pos.z);
        player.yaw = 0.0f;
        for (auto& l : locations) l.discovered = false;
        std::uint32_t r = 5;
        for (auto& n : npcs) {
            n.pos = locations[static_cast<std::size_t>(n.home)].center + glm::vec3((Random01(r) - 0.5f) * 10.0f, 0.0f, (Random01(r) - 0.5f) * 10.0f);
            n.pos.y = Ground(n.pos.x, n.pos.z);
            n.goal = n.pos;
            n.known = false;
            n.leg = 1;
        }
        for (auto& q : quests) q.state = QuestState::Hidden;
        std::fill(explored.begin(), explored.end(), 0.0f);
        trail.clear();
        icons.clear();
        navKey = -1;
        banner.clear();
        rig.Snap();
    }

    // ---------------------------------------------------------------------------------------------
    // Jocul: jucatorul, personajele, sarcinile

    bool Blocked(glm::vec2 p) const
    {
        if (Ground(p.x, p.y) < 0.6f && !OnPier(p)) return true; // apa
        for (const auto& o : obstacles) {
            if (glm::distance(p, glm::vec2(o.x, o.y)) < o.z) return true;
        }
        return std::abs(p.x) > kHalf - 5.0f || std::abs(p.y) > kHalf - 5.0f;
    }
    bool OnPier(glm::vec2 p) const
    {
        const glm::vec4 local = glm::inverse(pierModel) * glm::vec4(p.x, 1.2f, p.y, 1.0f);
        return std::abs(local.x) < 1.5f && std::abs(local.z) < 9.0f;
    }
    float WalkHeight(glm::vec2 p) const { return OnPier(p) ? std::max(Ground(p.x, p.y), 1.3f) : Ground(p.x, p.y); }

    void UpdatePlayer(const Input& in, float dt)
    {
        float turn = 0.0f, move = 0.0f;
        if (!in.GuiWantsKeyboard()) {
            if (in.IsKeyDown(GLFW_KEY_A)) turn += 1.0f;
            if (in.IsKeyDown(GLFW_KEY_D)) turn -= 1.0f;
            if (in.IsKeyDown(GLFW_KEY_W)) move += 1.0f;
            if (in.IsKeyDown(GLFW_KEY_S)) move -= 0.6f;
        }
        const float speed = (in.IsKeyDown(GLFW_KEY_LEFT_SHIFT) ? 11.0f : 5.0f) * move;
        player.yaw += turn * 2.2f * dt;
        const glm::vec2 f = Forward(player.yaw);
        const glm::vec2 next = XZ(player.pos) + f * speed * dt;
        if (!Blocked(next)) player.pos = glm::vec3(next.x, 0.0f, next.y);
        else if (!Blocked(XZ(player.pos) + glm::vec2(f.x, 0.0f) * speed * dt)) player.pos.x += f.x * speed * dt; // alunecare pe obstacol
        else if (!Blocked(XZ(player.pos) + glm::vec2(0.0f, f.y) * speed * dt)) player.pos.z += f.y * speed * dt;
        player.pos.y = WalkHeight(XZ(player.pos));
        player.moving = std::abs(speed) > 0.1f;
        if (player.moving) {
            player.stepTimer -= dt * std::abs(speed) / 5.0f;
            player.walkPhase += dt * std::abs(speed) * 1.8f;
            if (player.stepTimer <= 0.0f) {
                player.stepTimer = 0.45f;
                audio.Play(sounds.step, 0.25f, 0.9f + 0.2f * Random01(rng));
            }
        }
        // traseul parcurs (pentru harta)
        if (trail.empty() || glm::distance(trail.back(), XZ(player.pos)) > 4.0f) {
            trail.push_back(XZ(player.pos));
            if (trail.size() > 1500) trail.erase(trail.begin());
        }
        // locatiile se descopera la intrare; personajele lor apar pe harta
        for (std::size_t i = 0; i < locations.size(); ++i) {
            Location& l = locations[i];
            if (!l.discovered && glm::distance(XZ(player.pos), XZ(l.center)) < l.radius) {
                l.discovered = true;
                audio.Play(sounds.place, 0.6f);
                Banner(std::string("Locatie noua: ") + l.name);
                for (auto& n : npcs) {
                    if (n.home == static_cast<int>(i) && !n.merchant) n.known = true;
                }
            }
        }
        for (auto& n : npcs) {
            if (n.merchant && !n.known && glm::distance(n.pos, player.pos) < 18.0f) n.known = true, Banner("Negustorul Avram apare pe harta");
        }
        // sarcinile devin disponibile cand personajul lor e cunoscut (si sarcina ceruta e gata)
        for (auto& q : quests) {
            if (q.state == QuestState::Hidden && npcs[static_cast<std::size_t>(q.giver)].known &&
                (q.prerequisite < 0 || quests[static_cast<std::size_t>(q.prerequisite)].state == QuestState::Done))
                q.state = QuestState::Available;
        }
        // ajuns la obiectivul activ
        for (std::size_t i = 0; i < quests.size(); ++i) {
            Quest& q = quests[i];
            if (q.state == QuestState::Active && glm::distance(XZ(player.pos), XZ(q.objective)) < 5.0f) {
                q.state = QuestState::Return;
                audio.Play(sounds.chest, 0.8f);
                Burst(q.objective + glm::vec3(0.0f, 1.0f, 0.0f));
                Banner(std::string("Ai gasit ") + q.objectiveName + ". Intoarce-te la " + npcs[static_cast<std::size_t>(q.giver)].name);
                if (autoNavigate) navKey = 300 + static_cast<int>(i);
            }
        }
        // ajuns la tinta navigarii (locatie sau personaj)
        if (navKey >= 0) {
            auto it = icons.find(navKey);
            if (it != icons.end() && glm::distance(XZ(it->second.pos), XZ(player.pos)) < 4.0f && navKey >= 400) {
                audio.Play(sounds.ping, 0.6f);
                navKey = -1;
            }
        }
    }

    void Interact()
    {
        int best = -1;
        float bd = 3.5f;
        for (std::size_t i = 0; i < npcs.size(); ++i) {
            const float d = glm::distance(XZ(npcs[i].pos), XZ(player.pos));
            if (d < bd) bd = d, best = static_cast<int>(i);
        }
        if (best < 0) return;
        Npc& n = npcs[static_cast<std::size_t>(best)];
        n.wait = 4.0f; // se opreste sa vorbeasca
        n.yaw = std::atan2(-(player.pos.x - n.pos.x), -(player.pos.z - n.pos.z));
        for (std::size_t i = 0; i < quests.size(); ++i) {
            Quest& q = quests[i];
            if (q.giver != best) continue;
            if (q.state == QuestState::Available) {
                q.state = QuestState::Active;
                audio.Play(sounds.quest, 0.7f);
                Banner(std::string("Sarcina noua: ") + q.title + " - " + q.text);
                if (autoNavigate) navKey = 200 + static_cast<int>(i);
                return;
            }
            if (q.state == QuestState::Return) {
                q.state = QuestState::Done;
                audio.Play(sounds.done, 0.8f);
                Burst(n.pos + glm::vec3(0.0f, 1.8f, 0.0f));
                Banner(std::string("Sarcina terminata: ") + q.title);
                if (navKey == 300 + static_cast<int>(i)) navKey = -1;
                return;
            }
        }
        Banner(std::string(n.name) + ": Buna ziua, drumetule!");
    }

    void UpdateNpcs(float dt)
    {
        for (auto& n : npcs) {
            if (n.wait > 0.0f) {
                n.wait -= dt;
                n.walk = 0.0f;
                continue;
            }
            glm::vec2 d = XZ(n.goal) - XZ(n.pos);
            if (glm::length(d) < 0.5f) {
                // un nou punct: in jurul casei (localnicii) sau urmatoarea locatie din traseu (negustorul)
                if (n.merchant) {
                    static const int route[] = {0, 1, 4, 2};
                    n.leg = (n.leg + 1) % 4;
                    const Location& l = locations[static_cast<std::size_t>(route[n.leg])];
                    n.goal = l.center + glm::vec3(4.0f, 0.0f, 3.0f);
                    n.wait = 6.0f;
                } else {
                    const Location& l = locations[static_cast<std::size_t>(n.home)];
                    for (int tries = 0; tries < 10; ++tries) {
                        const glm::vec3 g = l.center + glm::vec3((Random01(rng) - 0.5f), 0.0f, (Random01(rng) - 0.5f)) * l.radius * 1.1f;
                        if (!Blocked(XZ(g))) {
                            n.goal = g;
                            break;
                        }
                    }
                    n.wait = 1.0f + Random01(rng) * 4.0f;
                }
                continue;
            }
            const float speed = n.merchant ? 2.6f : 1.4f;
            const glm::vec2 step = glm::normalize(d) * std::min(speed * dt, glm::length(d));
            glm::vec2 next = XZ(n.pos) + step;
            if (Blocked(next)) { // ocoleste obstacolul pe o parte
                const glm::vec2 side = glm::vec2(-step.y, step.x);
                next = XZ(n.pos) + side;
                if (Blocked(next)) next = XZ(n.pos) - side;
                if (Blocked(next)) {
                    n.goal = n.pos;
                    continue;
                }
            }
            n.yaw = std::atan2(-(next.x - n.pos.x), -(next.y - n.pos.z));
            n.pos = glm::vec3(next.x, WalkHeight(next), next.y);
            n.walk += dt * speed * 1.8f;
        }
    }

    void Banner(const std::string& text)
    {
        banner = text;
        bannerTime = 5.0f;
    }
    void Burst(const glm::vec3& p)
    {
        (void)p; // extindere: particule (scantei) la gasirea obiectivului si la predarea sarcinii
    }

    // ---------------------------------------------------------------------------------------------
    // Harta: iconitele dinamice (cheie stabila => estomparea continua de la un cadru la altul)

    glm::vec3 FollowPos() const { return followIndex == 0 ? player.pos : npcs[static_cast<std::size_t>(followIndex - 1)].pos; }
    float FollowYaw() const { return followIndex == 0 ? player.yaw : npcs[static_cast<std::size_t>(followIndex - 1)].yaw; }

    // Cerinta 3: iconitele dinamice (cheie stabila => estomparea continua de la un cadru la altul).
    void UpdateIcons(float dt)
    {
        (void)dt;
        for (auto& [k, ic] : icons) ic.want = false;
        auto set = [&](int key, int type, const glm::vec3& pos, float yaw, const std::string& label) {
            MapIcon& ic = icons[key];
            ic.type = type;
            ic.pos = pos;
            ic.yaw = yaw;
            ic.label = label;
            ic.want = styles[static_cast<std::size_t>(type)].show;
        };
        for (std::size_t i = 0; i < locations.size(); ++i) {
            if (locations[i].discovered) set(400 + static_cast<int>(i), IconLocation, locations[i].center, 0.0f, locations[i].name);
        }
        // TODO (cerinta 3): personajele cunoscute (npcs[i].known; cheia 100 + i; negustorul are IconMerchant),
        // sarcinile: disponibila => IconQuestNew la personaj (300 + i), activa => IconQuestObjective la obiectiv
        // (200 + i), de predat => IconQuestReturn la personaj (300 + i); locatiile nedescoperite, cand jucatorul
        // e la mai putin de 140 m: IconRumor.
        // TODO (cerinta 3): filtrul dupa distanta: iconitele mai departe de iconRadius fata de tinta urmarita nu
        // se vad; alpha se apropie treptat (fadeSpeed pe secunda) de 1 (vizibila) sau 0 (ascunsa).
        for (auto& [k, ic] : icons) ic.alpha = ic.want ? 1.0f : 0.0f;
        if (navKey >= 0 && !icons.count(navKey)) navKey = -1;
    }

    // Cerinta 5: fog of war.
    void UpdateFog(float dt)
    {
        (void)dt;
        // TODO (cerinta 5): celulele grilei explored (kFog x kFog peste insula) aflate la mai putin de
        // revealRadius de jucator cresc treptat spre 1. Copiati in fogPixels (RGBA: o culoare inchisa, alpha =
        // 1 - explored) si urcati textura fogTexture cu glTexSubImage2D.
    }
    float ExploredAt(glm::vec2 p) const
    {
        const float cell = 2.0f * kHalf / kFog;
        const int x = glm::clamp(static_cast<int>((p.x + kHalf) / cell), 0, kFog - 1), z = glm::clamp(static_cast<int>((p.y + kHalf) / cell), 0, kFog - 1);
        return explored[static_cast<std::size_t>(z * kFog + x)];
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        const float t = static_cast<float>(Time());
        const Input& in = GetInput();
        // scurtaturile (configurabile)
        // TODO (cerinta 6): cand rebinding >= 0 (butonul din panou), prima tasta apasata devine scurtatura
        // actiunii rebinding (Escape anuleaza).
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(keys[ActMap])) showMap = !showMap, audio.Play(sounds.click, 0.4f);
            // TODO (cerinta 6): ecran complet (ActFull), modul de orientare (ActOrient), relieful (ActRelief).
            // TODO (cerinta 2): zoom din taste (ActZoomIn / ActZoomOut), intre kMinZoom si kMaxZoom.
            if (in.WasKeyPressed(keys[ActTarget])) NextTarget();
            if (in.WasKeyPressed(keys[ActInteract])) Interact();
            if (in.WasKeyPressed(GLFW_KEY_R) && in.IsKeyDown(GLFW_KEY_LEFT_CONTROL)) Restart();
            if (in.WasKeyPressed(GLFW_KEY_F8)) Teleport(); // pentru testare
        }
        UpdatePlayer(in, dt);
        UpdateNpcs(dt);
        UpdateIcons(dt);
        UpdateFog(dt);
        bannerTime = std::max(0.0f, bannerTime - dt);

        rig.Update(in, dt, glm::rotate(glm::translate(glm::mat4(1.0f), player.pos), player.yaw, kUp));
        audio.SetListener(camera);
        (void)t;
    }

    // Teleportare langa tinta navigarii (pentru testare): pe un loc liber, la 3 m de ea.
    void Teleport()
    {
        if (navKey < 0 || !icons.count(navKey)) return;
        const glm::vec2 t = XZ(icons[navKey].pos);
        for (int k = 0; k < 16; ++k) {
            const glm::vec2 p = t + glm::vec2(std::cos(k * 0.4f), std::sin(k * 0.4f)) * (3.0f + k * 0.3f);
            if (Blocked(p)) continue;
            player.pos = glm::vec3(p.x, WalkHeight(p), p.y);
            player.yaw = std::atan2(-(t.x - p.x), -(t.y - p.y));
            rig.Snap();
            return;
        }
    }

    float& Zoom() { return fullScreen ? zoomFull : zoomMini; }

    // Obiectivele navigabile: sarcinile active, sarcinile de predat, locatiile, personajele cunoscute.
    std::vector<int> NavTargets() const
    {
        std::vector<int> out;
        for (const auto& [k, ic] : icons) {
            if (ic.want && k >= 100) out.push_back(k);
        }
        std::sort(out.begin(), out.end(), [&](int a, int b) { return (a / 100 == 2 || a / 100 == 3) > (b / 100 == 2 || b / 100 == 3) || ((a / 100 == 2 || a / 100 == 3) == (b / 100 == 2 || b / 100 == 3) && a < b); });
        return out;
    }
    void NextTarget()
    {
        const auto list = NavTargets();
        if (list.empty()) return;
        auto it = std::find(list.begin(), list.end(), navKey);
        navKey = (it == list.end() || it + 1 == list.end()) ? list.front() : *(it + 1);
        audio.Play(sounds.ping, 0.4f);
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea scenei (aceeasi pentru imaginea 3D, umbre si harta)

    void DrawWorld(int pass) // 0 = scena, 1 = umbre, 2 = harta
    {
        const bool shadowPass = pass == 1, mapPass = pass == 2;
        auto draw = [&](const Mesh& m, const glm::mat4& model, const Material& mat) {
            if (!shadowPass) lit.Draw(m, model, mat);
        };
        auto drawI = [&](const Mesh& m, const InstanceBuffer& ib, const Material& mat) {
            if (ib.Count() == 0) return;
            if (!shadowPass) lit.DrawInstanced(m, ib, mat);
        };
        const Material tex{.texture = &atlas, .fog = !mapPass};
        Material ground{.texture = &detail, .uvScale = glm::vec2(90.0f), .shininess = 8.0f, .specular = 0.03f, .vertexColor = true, .fog = !mapPass};
        draw(*terrainMesh, glm::mat4(1.0f), ground);
        if (!shadowPass) {
            for (const auto& r : roads) lit.Draw(r, glm::mat4(1.0f), Material{.color = glm::vec4(0.62f, 0.52f, 0.38f, 1.0f), .texture = &detail, .uvScale = glm::vec2(1.0f), .fog = !mapPass});
        }
        drawI(*houseMesh, houseInstances, tex);
        Material vtex = tex;
        vtex.vertexColor = true;
        drawI(*treeMesh, treeInstances, vtex);
        drawI(*pineMesh, pineInstances, vtex);
        drawI(*rockMesh, rockInstances, tex);
        draw(*wellMesh, glm::translate(glm::mat4(1.0f), wellPos), tex);
        draw(*towerMesh, glm::translate(glm::mat4(1.0f), towerPos), tex);
        draw(*millMesh, glm::rotate(glm::translate(glm::mat4(1.0f), millPos), 0.5f, kUp), tex);
        draw(*ruinMesh, glm::rotate(glm::translate(glm::mat4(1.0f), ruinPos + glm::vec3(0.0f, -0.2f, 0.0f)), 0.3f, kUp), tex);
        draw(*pierMesh, pierModel, tex);
        const float bob = std::sin(static_cast<float>(Time()) * 1.3f) * 0.12f;
        draw(*boatMesh, glm::rotate(glm::translate(glm::mat4(1.0f), boatPos + glm::vec3(0.0f, bob, 0.0f)), std::atan2(-portDir.x, -portDir.y) + 0.4f, kUp), tex);
        for (std::size_t i = 0; i < locations.size(); ++i) { // steagurile locatiilor
            if (i == 3) continue;
            const glm::vec3 p = locations[i].center + glm::vec3(locations[i].radius * 0.5f, 0.0f, -locations[i].radius * 0.4f);
            draw(*flagMesh, glm::translate(glm::mat4(1.0f), {p.x, Ground(p.x, p.z), p.z}), tex);
        }
        // obiectivele sarcinilor (cufarul dispare dupa ce e luat; lemnele raman)
        if (quests[0].state == QuestState::Hidden || quests[0].state == QuestState::Available || quests[0].state == QuestState::Active)
            draw(*chestMesh, glm::rotate(glm::translate(glm::mat4(1.0f), quests[0].objective), 0.6f, kUp), tex);
        draw(*logsMesh, glm::translate(glm::mat4(1.0f), quests[1].objective), tex);
        if (mapPass) return; // pe harta: personajele sunt iconite
        for (const auto& n : npcs) DrawPerson(n.pos, n.yaw, n.walk, n.color, shadowPass);
        if (rig.mode != CameraRig::Mode::Cockpit) DrawPerson(player.pos, player.yaw, player.walkPhase, {0.85f, 0.7f, 0.3f, 1.0f}, shadowPass);
    }

    void DrawPerson(const glm::vec3& p, float yaw, float phase, const glm::vec4& color, bool shadowPass)
    {
        const float bob = std::abs(std::sin(phase)) * 0.06f;
        const glm::mat4 m = glm::rotate(glm::translate(glm::mat4(1.0f), p + glm::vec3(0.0f, bob, 0.0f)), yaw + std::sin(phase) * 0.06f, kUp);
        if (!shadowPass) lit.Draw(*personMesh, m, Material{.color = color, .texture = &atlas});
    }

    // Cerinta 1: harta = scena vazuta de sus, randata in textura (mapTarget).
    void RenderMap()
    {
        mapFocus = XZ(FollowPos());
        mapCoverage = Zoom() * 1.4143f;
        // TODO (cerinta 1): o camera ortografica deasupra tintei urmarite (FollowPos), cu privirea in jos si
        // nordul (-Z) in sus (glm::lookAt cu up = (0, 0, -1)), care acopera un patrat de latura 2 * mapCoverage
        // (glm::ortho); frame->SetCamera(view, proj, eye), un mediu fara ceata si fara umbre, apoi Upload.
        // In mapTarget: DrawWorld(2) si apa. Relieful umbrit: soarele oblic, din nord-vest (variabila relief).
        mapTarget->Bind();
        glClearColor(0.16f, 0.32f, 0.45f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        gl::Framebuffer::BindDefault(Width(), Height());
    }

    void OnRender() override
    {
        if (showMap) RenderMap();
        const float t = static_cast<float>(Time());
        Environment env = DayNight(15.5f);
        env.fogDensity = 0.0018f;
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetLights({});
        frame->SetTime(t);
        // TODO (cerintele comune): umbrele (shadow mapping din soare): DrawWorld(1) deseneaza in harta de adancime;
        // apoi frame->SetShadow(true, lightMatrix).
        frame->SetShadow(false);
        frame->Upload();
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawWorld(0);
        sky.Draw(env, t, 0.45f);
        lit.Draw(*waterMesh, glm::mat4(1.0f), Material{.color = glm::vec4(0.35f, 0.55f, 0.7f, 0.8f), .texture = &water, .shininess = 120.0f, .specular = 0.8f});
        // Extindere: marcaje in scena (un stalp de lumina la tinta navigarii, o sageata 3D deasupra jucatorului).
    }

    // ---------------------------------------------------------------------------------------------
    // Interfata: harta (minihartă sau ecran complet), busola, panoul de configurare

    // Lume -> ecran pe harta (centrul c, scara s pixeli/metru, rotatia hartii rot).
    glm::vec2 ToMap(glm::vec2 world, glm::vec2 c, float s, float rot) const { return c + Rotate(world - mapFocus, rot) * s; }

    void DrawMapWidget()
    {
        const float W = static_cast<float>(Width()), H = static_cast<float>(Height());
        const float size = fullScreen ? std::min(W, H) * 0.88f : std::clamp(std::min(W, H) * 0.36f, 180.0f, 340.0f);
        const glm::vec2 origin = fullScreen ? glm::vec2((W - size) * 0.5f, (H - size) * 0.5f) : glm::vec2(W - size - 16.0f, H - size - 16.0f);
        const glm::vec2 c = origin + glm::vec2(size * 0.5f);
        const float half = size * 0.5f, s = half / Zoom();
        // TODO (cerinta 2): in modul "dupa jucator" (headingUp) harta se roteste cu FollowYaw(), ca directia
        // inainte sa fie in sus; in modul "spre nord", rot = 0.
        const float rot = 0.0f;

        ImGui::SetNextWindowPos(V(origin));
        ImGui::SetNextWindowSize(ImVec2(size, size));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("##harta", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::InvisibleButton("map", ImVec2(size, size));
        const bool hovered = ImGui::IsItemHovered(), clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->PushClipRect(V(origin), V(origin + glm::vec2(size)), true);

        // textura hartii si fog of war: colturile ferestrei => coordonate in lume => uv
        const glm::vec2 corners[4] = {{-half, -half}, {half, -half}, {half, half}, {-half, half}};
        ImVec2 p[4], uvMap[4], uvFog[4];
        for (int i = 0; i < 4; ++i) {
            const glm::vec2 rel = Rotate(corners[i] / s, -rot);
            const glm::vec2 w = mapFocus + rel;
            p[i] = V(c + corners[i]);
            uvMap[i] = ImVec2(0.5f + rel.x / (2.0f * mapCoverage), 0.5f - rel.y / (2.0f * mapCoverage));
            uvFog[i] = ImVec2((w.x + kHalf) / (2.0f * kHalf), (w.y + kHalf) / (2.0f * kHalf));
        }
        dl->AddRectFilled(p[0], p[2], IM_COL32(20, 22, 30, 255));
        dl->AddImageQuad((ImTextureID)(intptr_t)mapTarget->Color()->Id(), p[0], p[1], p[2], p[3], uvMap[0], uvMap[1], uvMap[2], uvMap[3]);
        // fog of war (textura ramane transparenta pana la cerinta 5)
        if (fogOfWar) dl->AddImageQuad((ImTextureID)(intptr_t)fogTexture, p[0], p[1], p[2], p[3], uvFog[0], uvFog[1], uvFog[2], uvFog[3]);

        // iconitele: estompate dupa starea lor si dupa apropierea de marginea hartii
        const float margin = 6.0f;
        int hoverKey = -1;
        float hoverDist = 14.0f;
        const glm::vec2 mouse(ImGui::GetIO().MousePos.x, ImGui::GetIO().MousePos.y);
        for (auto& [key, ic] : icons) {
            if (ic.alpha <= 0.01f) continue;
            const glm::vec2 q = ToMap(XZ(ic.pos), c, s, rot);
            const glm::vec2 local = q - origin;
            const float edge = std::min({local.x, local.y, size - local.x, size - local.y});
            // TODO (cerinta 3): estomparea langa marginea hartii (pe ultimii edgeFade pixeli), nu disparitie brusca.
            const float a = edge > margin ? ic.alpha : 0.0f;
            if (a <= 0.01f) continue;
            const IconStyle& st = styles[static_cast<std::size_t>(ic.type)];
            const glm::vec2 dir = Rotate(Forward(ic.yaw), rot);
            DrawIcon(dl, q, st, a, (ic.type == IconNpc || ic.type == IconMerchant) && st.shape == ShapeTriangle ? glm::normalize(dir) : glm::vec2(0, -1));
            if (key == navKey) dl->AddCircle(V(q), st.size + 5.0f, Col(styles[IconTarget].color, a), 20, 2.0f);
            if (st.label || (fullScreen && ic.type != IconNpc)) dl->AddText(V(q + glm::vec2(st.size + 3.0f, -7.0f)), Col({1, 1, 1, 0.9f}, a), ic.label.c_str());
            const float md = glm::distance(mouse, q);
            if (hovered && md < hoverDist && key >= 100) hoverDist = md, hoverKey = key;
        }
        if (hoverKey >= 0) {
            ImGui::SetTooltip("%s\n%.0f m  (clic: navigheaza aici)", icons[hoverKey].label.c_str(), glm::distance(XZ(icons[hoverKey].pos), XZ(player.pos)));
            if (clicked) navKey = (navKey == hoverKey) ? -1 : hoverKey, audio.Play(sounds.ping, 0.4f);
        }

        // TODO (cerinta 4): navigarea: daca tinta (icons[navKey]) e pe harta, o linie punctata de la jucator la ea;
        // altfel o sageata pe marginea hartii, pe directia ei, cu distanta in metri.

        // jucatorul (deasupra tuturor); in modul "dupa jucator" triunghiul e mereu in sus
        {
            const glm::vec2 q = ToMap(XZ(player.pos), c, s, rot);
            // TODO (cerinta 2): triunghiul arata orientarea jucatorului (Forward(player.yaw), rotit ca harta).
            const glm::vec2 dir(0.0f, -1.0f);
            if (styles[IconPlayer].show) DrawIcon(dl, q, styles[IconPlayer], 1.0f, dir);
        }
        // nordul (rozeta) si scara
        const glm::vec2 north = c + Rotate(glm::vec2(0.0f, -1.0f), rot) * (half - 14.0f);
        dl->AddCircleFilled(V(north), 9.0f, IM_COL32(20, 20, 30, 200));
        dl->AddText(V(north - glm::vec2(4.0f, 7.0f)), IM_COL32(255, 80, 80, 255), "N");
        const float bar = 50.0f; // metri
        dl->AddLine(V(origin + glm::vec2(10.0f, size - 12.0f)), V(origin + glm::vec2(10.0f + bar * s, size - 12.0f)), IM_COL32(255, 255, 255, 220), 3.0f);
        char scale[48];
        std::snprintf(scale, sizeof scale, "%.0f m   zoom %.0f m", bar, Zoom());
        dl->AddText(V(origin + glm::vec2(10.0f, size - 30.0f)), IM_COL32(255, 255, 255, 220), scale);
        dl->PopClipRect();
        dl->AddRect(V(origin), V(origin + glm::vec2(size)), IM_COL32(230, 220, 190, 255), 4.0f, 0, 3.0f);

        // zoom cu rotita (cand mouse-ul e pe harta)
        // TODO (cerinta 2): zoom cu rotita mouse-ului cand e deasupra hartii (hovered, io.MouseWheel), intre limite.
        ImGui::End();
        ImGui::PopStyleVar();
    }

    // Busola (jos): directiile cardinale fata de privirea camerei si tinta navigarii.
    void DrawCompass()
    {
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        const float W = static_cast<float>(Width());
        const float H = static_cast<float>(Height());
        const float cx = W * 0.4f, y = H - 50.0f, w = std::min(440.0f, W * 0.45f); // jos, intre HUD si minihartă
        dl->AddRectFilled(ImVec2(cx - w * 0.5f, y), ImVec2(cx + w * 0.5f, y + 30.0f), IM_COL32(15, 15, 22, 170), 6.0f);
        const glm::vec3 fwd = camera.Forward();
        const float heading = std::atan2(fwd.x, -fwd.z); // 0 = nord, pozitiv spre est
        auto mark = [&](float angle, const char* label, ImU32 col) {
            float d = angle - heading;
            while (d > 3.14159f) d -= 6.28318f;
            while (d < -3.14159f) d += 6.28318f;
            if (std::abs(d) > 1.4f) return;
            const float x = cx + d / 1.4f * w * 0.5f;
            const ImVec2 ts = ImGui::CalcTextSize(label);
            dl->AddText(ImVec2(x - ts.x * 0.5f, y + 7.0f), col, label);
        };
        const char* names[8] = {"N", "NE", "E", "SE", "S", "SV", "V", "NV"};
        for (int i = 0; i < 8; ++i) mark(i * 0.7854f, names[i], i == 0 ? IM_COL32(255, 90, 90, 255) : IM_COL32(230, 230, 230, 220));
        // TODO (cerinta 4): pe busola, un marcaj in directia tintei navigarii si, deasupra, numele si distanta.
    }

    void OnGui() override
    {
        char line[200];
        const char* near = "";
        for (const auto& n : npcs) {
            if (glm::distance(XZ(n.pos), XZ(player.pos)) < 3.5f) near = n.name;
        }
        int done = 0;
        for (const auto& q : quests) done += q.state == QuestState::Done;
        std::snprintf(line, sizeof line, "sarcini terminate: %d / %d   explorat: %.0f%%   %s%s", done, static_cast<int>(quests.size()), ExploredPercent(), *near ? "E: vorbeste cu " : "", near);
        Hud("Proiect 32 - Harta dinamica",
            {"WASD: mers (Shift: alearga)   E: interactiune   click dreapta: camera   C: modul camerei   F8: teleportare la obiectiv", std::string(KeyName(keys[ActMap])) + ": harta   " + KeyName(keys[ActFull]) +
                                                                                                         ": ecran complet   " + KeyName(keys[ActOrient]) + ": orientarea   " + KeyName(keys[ActTarget]) + ": urmatorul obiectiv",
             line});
        DrawCompass();
        if (bannerTime > 0.0f) {
            ImGui::PushFont(bigFont);
            HudBanner(banner, {1.0f, 0.95f, 0.75f, std::min(1.0f, bannerTime)});
            ImGui::PopFont();
        }
        if (showMap) DrawMapWidget();
        if (fullScreen && showMap) return; // pe ecran complet: doar harta

        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 330.0f, 60.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);
        ImGui::Begin("Harta - configurare");
        audio.Gui();
        ImGui::Checkbox("afiseaza harta", &showMap);
        // TODO (cerinta 6): comutatoare pentru ecran complet (fullScreen) si modul de orientare (headingUp).
        ImGui::SliderFloat("zoom", &Zoom(), kMinZoom, kMaxZoom, "%.0f m");
        ImGui::SliderFloat("raza iconitelor", &iconRadius, 20.0f, 600.0f, "%.0f m");
        ImGui::Checkbox("fog of war", &fogOfWar);
        ImGui::SameLine();
        if (ImGui::SmallButton("dezvaluie tot")) std::fill(explored.begin(), explored.end(), 1.0f);
        ImGui::SliderFloat("raza vizibilitatii", &revealRadius, 10.0f, 80.0f, "%.0f m");
        ImGui::Checkbox("relief umbrit", &relief);
        ImGui::SameLine();
        ImGui::Checkbox("navigare automata", &autoNavigate);
        // tinta urmarita: jucatorul sau un personaj cunoscut
        std::string current = followIndex == 0 ? "jucatorul" : npcs[static_cast<std::size_t>(followIndex - 1)].name;
        if (ImGui::BeginCombo("harta urmareste", current.c_str())) {
            if (ImGui::Selectable("jucatorul", followIndex == 0)) followIndex = 0;
            for (std::size_t i = 0; i < npcs.size(); ++i) {
                if (npcs[i].known && ImGui::Selectable(npcs[i].name, followIndex == static_cast<int>(i) + 1)) followIndex = static_cast<int>(i) + 1;
            }
            ImGui::EndCombo();
        }
        if (ImGui::CollapsingHeader("Obiective (navigare)", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::Selectable("(niciunul)", navKey < 0)) navKey = -1;
            for (int k : NavTargets()) {
                char item[128];
                std::snprintf(item, sizeof item, "%s  (%.0f m)##%d", icons[k].label.c_str(), glm::distance(XZ(icons[k].pos), XZ(player.pos)), k);
                if (ImGui::Selectable(item, navKey == k)) navKey = k, audio.Play(sounds.ping, 0.4f);
            }
        }
        if (ImGui::CollapsingHeader("Sarcini")) {
            static const char* kStates[] = {"ascunsa", "disponibila", "in lucru", "de predat", "terminata"};
            for (const auto& q : quests) ImGui::BulletText("%s - %s", q.title, kStates[static_cast<int>(q.state)]);
        }
        // TODO (cerinta 3): configurarea iconitelor (styles): vizibila, culoarea, forma, marimea, eticheta.
        if (ImGui::CollapsingHeader("Scurtaturi")) {
            for (int a = 0; a < kActions; ++a) ImGui::Text("%-6s %s", KeyName(keys[a]), kActionNames[a]);
            // TODO (cerinta 6): butoane pentru schimbarea tastelor (rebinding = actiunea; tasta se citeste in OnUpdate).
        }
        if (ImGui::Button("Joc nou (Ctrl+R)")) Restart();
        ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);
        ImGui::End();
    }

    float ExploredPercent() const
    {
        float sum = 0.0f;
        int land = 0;
        const float cell = 2.0f * kHalf / kFog;
        for (int z = 0; z < kFog; ++z) {
            for (int x = 0; x < kFog; ++x) {
                if (Ground((x + 0.5f) * cell - kHalf, (z + 0.5f) * cell - kHalf) < 0.0f) continue;
                sum += explored[static_cast<std::size_t>(z * kFog + x)];
                ++land;
            }
        }
        return land ? 100.0f * sum / land : 0.0f;
    }

    struct Player {
        glm::vec3 pos{0.0f};
        float yaw = 0.0f, walkPhase = 0.0f, stepTimer = 0.0f;
        bool moving = false;
    };

    static constexpr float kMinZoom = 25.0f, kMaxZoom = 320.0f;

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    ImFont* bigFont = nullptr;
    struct { int birds = -1, wind = -1, waves = -1, step = -1, click = -1, ping = -1, quest = -1, done = -1, place = -1, chest = -1; } sounds;

    gl::Texture2D atlas, detail, water;
    std::unique_ptr<Mesh> personMesh, houseMesh, towerMesh, millMesh, ruinMesh, chestMesh, logsMesh, flagMesh, wellMesh, treeMesh, pineMesh, rockMesh, boatMesh, pierMesh;
    std::optional<Mesh> terrainMesh, waterMesh, beamMesh, arrowMesh;
    std::vector<Mesh> roads;
    InstanceBuffer treeInstances, pineInstances, houseInstances, rockInstances;

    Heightfield terrain;
    std::vector<Location> locations;
    std::vector<Npc> npcs;
    std::vector<Quest> quests;
    std::vector<glm::mat4> houses;
    std::vector<glm::vec3> obstacles; // x, z, raza
    glm::vec3 wellPos{0.0f}, towerPos{0.0f}, millPos{0.0f}, ruinPos{0.0f}, boatPos{0.0f}, chimney{0.0f};
    glm::vec2 portDir{0.0f, 1.0f};
    glm::mat4 pierModel{1.0f};
    Player player;
    std::uint32_t rng = 3232;
    std::string banner;
    float bannerTime = 0.0f;

    // harta
    std::optional<gl::Framebuffer> mapTarget;
    unsigned int fogTexture = 0;
    std::vector<float> explored;
    std::vector<std::uint8_t> fogPixels;
    std::array<IconStyle, kIconTypes> styles{};
    std::map<int, MapIcon> icons;   // 100+: personaje, 200+: obiective, 300+: sarcini la personaje, 400+: locatii
    std::vector<glm::vec2> trail;
    glm::vec2 mapFocus{0.0f};
    float mapCoverage = 100.0f;
    bool showMap = true, fullScreen = false, headingUp = true, fogOfWar = true, relief = true, showTrail = true, autoNavigate = true;
    float zoomMini = 70.0f, zoomFull = 220.0f, iconRadius = 250.0f, edgeFade = 18.0f, fadeSpeed = 2.0f, revealRadius = 40.0f;
    int followIndex = 0, navKey = -1, rebinding = -1;
    std::array<int, kActions> keys{GLFW_KEY_M, GLFW_KEY_N, GLFW_KEY_O, GLFW_KEY_EQUAL, GLFW_KEY_MINUS, GLFW_KEY_T, GLFW_KEY_E, GLFW_KEY_L};

    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static MapApp app;
    return app.Run();
}
