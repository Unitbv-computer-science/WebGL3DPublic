// Proiect 7 - Drumul spre Mordor (cod de pornire)
//
// Scena porneste deja: o lume plata de 2.8 x 2 km (grila desenata cu shaders/terrain.*), drumul de la
// satul cu case ingropate in deal (vest) pana in Mordor (est), turnul intunecat cu ochiul si personajul
// (un hobbit din forme simple), urmarit de camera (C schimba camera; 1/2/3 = satul / trecatoarea / Mordor).
// Inaltimea terenului vine din Relief() (C++) si Height() (shaders/relief.glsl): deocamdata 0.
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

// -------------------------------------------------------------------------------------------------
// Aceleasi functii ca in shaders/relief.glsl (zgomotul; Relief = Height din shader).

std::uint32_t HashU(std::uint32_t x)
{
    x ^= x >> 16u;
    x *= 0x7feb352du;
    x ^= x >> 15u;
    x *= 0x846ca68bu;
    x ^= x >> 16u;
    return x;
}

float Lattice(int cx, int cz)
{
    const auto ux = static_cast<std::uint32_t>(cx + 4096), uz = static_cast<std::uint32_t>(cz + 4096);
    return static_cast<float>(HashU(ux * 1597334677u ^ HashU(uz + 0x9e3779b9u)) & 0xffffffu) / 16777215.0f;
}

float Noise(glm::vec2 p)
{
    const glm::vec2 i = glm::floor(p);
    const glm::vec2 f = p - i;
    const glm::vec2 w = f * f * (3.0f - 2.0f * f);
    const int cx = static_cast<int>(i.x), cz = static_cast<int>(i.y);
    const float a = Lattice(cx, cz), b = Lattice(cx + 1, cz), d = Lattice(cx, cz + 1), e = Lattice(cx + 1, cz + 1);
    return glm::mix(glm::mix(a, b, w.x), glm::mix(d, e, w.x), w.y);
}

float Fbm(glm::vec2 p, int octaves)
{
    float sum = 0.0f, amplitude = 0.5f, norm = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += amplitude * Noise(p);
        norm += amplitude;
        amplitude *= 0.5f;
        p = p * 2.03f + glm::vec2(17.1f, 9.3f);
    }
    return sum / norm;
}

const glm::vec2 kMordor(850.0f, 0.0f);
constexpr float kMordorRadius = 480.0f;
const glm::vec2 kVolcano(1000.0f, -180.0f);
const glm::vec2 kVillage(-980.0f, 40.0f);
const glm::vec2 kTower(1160.0f, 230.0f);

float MordorFactor(glm::vec2 p)
{
    return 1.0f - glm::smoothstep(kMordorRadius - 60.0f, kMordorRadius + 20.0f, glm::length(p - kMordor));
}

float Relief(glm::vec2 p)
{
    // TODO (cerinta 1): aceeasi functie ca Height() din shaders/relief.glsl (personajul, casele si
    // copacii stau pe teren doar daca CPU si GPU calculeaza aceeasi inaltime).
    (void)p;
    return 0.0f;
}

float HeightAt(float x, float z) { return Relief({x, z}); }

// Personajul: un hobbit facut din forme simple; membrele sunt mesh-uri separate, ca sa poata fi animate.
struct Walker {
    glm::vec3 position{0.0f};
    float yaw = 0.0f; // 0 = spre -Z
    float speed = 0.0f;
    float phase = 0.0f;

    glm::vec3 Forward() const { return {-std::sin(yaw), 0.0f, -std::cos(yaw)}; }
    glm::mat4 Matrix() const { return glm::rotate(glm::translate(glm::mat4(1.0f), position), yaw, glm::vec3(0, 1, 0)); }
};

class MordorApp : public Application {
public:
    MordorApp() : Application({.title = "Proiect 7 - Drumul spre Mordor"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(3019, 512);
        terrainShader = LoadShader(paths::Lab("shaders/terrain.vert"), paths::Lab("shaders/terrain.frag"));
        BindUniformBlock(terrainShader, "Frame", kFrameBinding);
        // O grila plata; inaltimile le pune vertex shaderul (Height din relief.glsl).
        terrainMesh.emplace(geometry::Grid(2800.0f, 2000.0f, 240, 170));

        treeTexture = LoadTexture(Asset("copaci.png"));
        houseTexture = LoadTexture(Asset("casa_hobbit.png"));
        towerTexture = LoadTexture(Asset("turn.png"));
        treeMesh.emplace(LoadObj(Asset("copac.obj")));
        houseMesh.emplace(LoadObj(Asset("casa_hobbit.obj")));
        towerMesh.emplace(LoadObj(Asset("turn.obj")));
        eyeMesh.emplace(geometry::Sphere(1.0f, 24, 16));
        BuildHobbit();
        BuildRoad();
        BuildVillage();
        // TODO (cerinta 3): padurea: mii de copaci (assets/copac.obj, brad.obj, copac_uscat.obj,
        // textura copaci.png) cu InstanceBuffer + lit.DrawInstanced, in palcuri (Fbm), nu pe drum si
        // nu in sat, cu marimi si rotatii aleatoare; tipul copacului dupa zona.

        Teleport(0);
        camera.farPlane = 6000.0f;
        camera.nearPlane = 0.2f;
        rig.distance = 9.0f;
        rig.height = 3.6f;
        rig.smoothing = 5.0f;
        rig.cockpitOffset = {0.0f, 1.15f, -0.3f};
        rig.ground = [](float x, float z) { return HeightAt(x, z); };
        rig.clearance = 0.6f;
        glEnable(GL_DEPTH_TEST);
    }

    void BuildHobbit()
    {
        using shapes::Add;
        using shapes::Colored;
        const glm::vec4 coat(0.2f, 0.36f, 0.18f, 1), vest(0.75f, 0.6f, 0.25f, 1), skin(0.92f, 0.72f, 0.58f, 1);
        const glm::vec4 hair(0.38f, 0.22f, 0.1f, 1), trousers(0.45f, 0.35f, 0.22f, 1), pack(0.35f, 0.25f, 0.15f, 1);
        MeshData torso = Colored(shapes::Cylinder(0.2f, 0.5f, 12), coat);
        Add(torso, shapes::Cylinder(0.205f, 0.25f, 12), glm::translate(glm::mat4(1.0f), {0, 0.12f, 0}), vest);
        Add(torso, geometry::Box(0.32f, 0.38f, 0.16f), glm::translate(glm::mat4(1.0f), {0, 0.28f, 0.22f}), pack);
        Add(torso, geometry::Sphere(0.15f, 16, 8), glm::translate(glm::mat4(1.0f), {0, 0.68f, 0}), skin);
        Add(torso, geometry::Sphere(0.16f, 16, 8), glm::scale(glm::translate(glm::mat4(1.0f), {0, 0.73f, 0.03f}), glm::vec3(1, 0.8f, 1)), hair);
        hobbitTorso.emplace(torso);
        MeshData leg = Colored(geometry::Box(0.13f, 0.45f, 0.13f), trousers);
        leg = shapes::Transformed(leg, glm::translate(glm::mat4(1.0f), {0, -0.225f, 0}));
        Add(leg, geometry::Box(0.15f, 0.08f, 0.28f), glm::translate(glm::mat4(1.0f), {0, -0.46f, -0.06f}), skin * glm::vec4(0.8f, 0.7f, 0.6f, 1));
        hobbitLeg.emplace(leg);
        MeshData arm = shapes::Transformed(Colored(geometry::Box(0.09f, 0.4f, 0.09f), coat), glm::translate(glm::mat4(1.0f), {0, -0.2f, 0}));
        Add(arm, geometry::Sphere(0.06f, 8, 6), glm::translate(glm::mat4(1.0f), {0, -0.42f, 0}), skin);
        hobbitArm.emplace(arm);
    }

    // Drumul: o curba Catmull-Rom de la sat, prin trecatoare, pana la poalele vulcanului.
    void BuildRoad()
    {
        const glm::vec2 pts[] = {{-1060, 30},  {-960, 70},  {-820, 50}, {-640, -20}, {-460, 10}, {-260, 60}, {-60, 20},
                                 {120, -30},   {260, 0},    {360, 4},   {470, -10},  {560, -40}, {640, -80}};
        std::vector<glm::vec3> control;
        for (const auto& p : pts) control.push_back({p.x, HeightAt(p.x, p.y), p.y});
        road = Spline(control, false);
        MeshData md;
        for (float s = 0.0f; s <= road.Length(); s += 2.0f) {
            const glm::vec3 c = road.PositionAt(s);
            glm::vec3 t = road.TangentAt(s);
            const glm::vec3 side = glm::normalize(glm::vec3(-t.z, 0.0f, t.x));
            const float m = MordorFactor({c.x, c.z});
            const glm::vec4 color(glm::mix(glm::vec3(0.5f, 0.4f, 0.27f), glm::vec3(0.2f, 0.17f, 0.15f), m), 1.0f);
            for (float k : {-1.0f, 1.0f}) {
                const glm::vec3 p = c + side * 1.8f * k;
                Vertex v;
                v.position = {p.x, HeightAt(p.x, p.z) + 0.12f, p.z};
                v.color = color;
                md.vertices.push_back(v);
            }
            roadSamples.push_back({c.x, c.z});
        }
        for (std::uint32_t i = 0; i + 3 < md.vertices.size(); i += 2) md.indices.insert(md.indices.end(), {i, i + 1, i + 3, i, i + 3, i + 2});
        md.ComputeNormals();
        for (auto& v : md.vertices) {
            if (v.normal.y < 0.0f) v.normal = -v.normal;
        }
        roadMesh.emplace(md);
    }

    float DistanceToRoad(glm::vec2 p) const
    {
        float best = 1e9f;
        for (const auto& q : roadSamples) {
            const glm::vec2 d = q - p;
            if (std::abs(d.x) < best && std::abs(d.y) < best) best = std::min(best, glm::length(d));
        }
        return best;
    }

    // Cerinta 3: padurea in palcuri (zgomot), departe de drum si de sat; tipul copacului dupa zona.
        // Satul: case ingropate in deal, cu usa spre drum, plus copacul cel mare din mijloc.
    void BuildVillage()
    {
        std::vector<glm::mat4> houses;
        std::uint32_t rng = 5;
        for (int i = 0; i < 16 && houses.size() < 11; ++i) {
            const float a = static_cast<float>(i) * 2.4f;
            const float r = 45.0f + Random01(rng) * 85.0f;
            const glm::vec2 p = kVillage + glm::vec2(std::cos(a), std::sin(a)) * r;
            if (DistanceToRoad(p) < 16.0f) continue;
            bool close = false;
            for (const auto& m : houses) close = close || glm::distance(glm::vec2(m[3].x, m[3].z), p) < 22.0f;
            if (close) continue;
            // Usa (+Z local) spre cel mai apropiat punct al drumului.
            glm::vec2 target = roadSamples.front();
            for (const auto& q : roadSamples) {
                if (glm::distance(q, p) < glm::distance(target, p)) target = q;
            }
            const glm::vec2 dir = glm::normalize(target - p);
            houses.push_back(glm::rotate(glm::translate(glm::mat4(1.0f), {p.x, Relief(p) - 0.6f, p.y}), std::atan2(dir.x, dir.y), {0, 1, 0}));
        }
        houseInstances.Attach(*houseMesh);
        houseInstances.Set(houses);
        bigTree = glm::scale(glm::translate(glm::mat4(1.0f), {kVillage.x, Relief(kVillage) - 0.3f, kVillage.y}), glm::vec3(2.6f));
    }

    void Teleport(int where)
    {
        const float s[] = {0.02f, 0.62f, 0.97f};
        const float d = road.Length() * s[std::clamp(where, 0, 2)];
        const glm::vec3 p = road.PositionAt(d);
        const glm::vec3 t = road.TangentAt(d);
        hobbit.position = {p.x, HeightAt(p.x, p.z), p.z};
        hobbit.yaw = std::atan2(-t.x, -t.z);
        if (where == 2) hobbit.yaw = std::atan2(-(kVolcano.x - p.x), -(kVolcano.y - p.z)); // privim spre vulcan
        roadDistance = d;
        rig.Snap();
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            for (int i = 0; i < 3; ++i) {
                if (in.WasKeyPressed(GLFW_KEY_1 + i)) Teleport(i);
            }
        }
        // TODO (cerinta 4): personajul third-person: W/S = mers inainte / inapoi, A/D = intoarcere,
        // Shift = alergare, cu accelerare lina (hobbit.speed); pozitia y = inaltimea terenului;
        // hobbit.phase avanseaza cu viteza (pentru animatia picioarelor si a bratelor din DrawHobbit).
        hobbit.position.y = HeightAt(hobbit.position.x, hobbit.position.z);
        rig.Update(in, dt, hobbit.Matrix());
    }

    void DrawHobbit() const
    {
        const glm::mat4 base = glm::translate(hobbit.Matrix(), {0.0f, 0.5f + std::abs(std::sin(hobbit.phase)) * 0.04f * std::min(1.0f, std::abs(hobbit.speed)), 0.0f});
        const float amount = std::min(1.0f, std::abs(hobbit.speed) / 2.0f) * (std::abs(hobbit.speed) > 4.0f ? 0.9f : 0.55f);
        const float swing = std::sin(hobbit.phase) * amount;
        const Material m{.shininess = 8.0f, .specular = 0.05f, .vertexColor = true};
        lit.Draw(*hobbitTorso, base, m);
        for (int s : {-1, 1}) {
            lit.Draw(*hobbitLeg, glm::rotate(glm::translate(base, {0.1f * static_cast<float>(s), 0.0f, 0.0f}), swing * static_cast<float>(s), {1, 0, 0}), m);
            lit.Draw(*hobbitArm, glm::rotate(glm::translate(base, {0.27f * static_cast<float>(s), 0.46f, 0.0f}), -swing * static_cast<float>(s) * 0.8f, {1, 0, 0}), m);
        }
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        Environment env = DayNight(15.5f, 0.0f);
        env.fogColor = {0.68f, 0.76f, 0.86f};
        env.fogDensity = 0.0006f;
        // TODO (cerinta 5): mediul dupa zona in care e personajul: in Mordor soare rosu si slab, cer
        // rosu-cenusiu, ceata deasa (amestec intre doua Environment dupa MordorFactor si x).
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights({});
        frame->Upload();
        glClearColor(env.fogColor.r, env.fogColor.g, env.fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        terrainShader.Use();
        terrainMesh->Draw();
        lit.Draw(*roadMesh, glm::mat4(1.0f), Material{.shininess = 4.0f, .specular = 0.02f, .vertexColor = true});
        lit.DrawInstanced(*houseMesh, houseInstances, Material{.texture = &houseTexture, .shininess = 10.0f, .specular = 0.05f});
        lit.Draw(*treeMesh, bigTree, Material{.texture = &treeTexture, .shininess = 6.0f, .specular = 0.03f});
        if (rig.mode != CameraRig::Mode::Cockpit) DrawHobbit();
        const glm::vec3 tp(kTower.x, HeightAt(kTower.x, kTower.y) - 2.0f, kTower.y);
        lit.Draw(*towerMesh, glm::translate(glm::mat4(1.0f), tp), Material{.texture = &towerTexture, .shininess = 20.0f, .specular = 0.2f});
        lit.Draw(*eyeMesh, glm::scale(glm::translate(glm::mat4(1.0f), tp + glm::vec3(0, 178, 0)), {5.0f, 9.0f, 3.0f}),
                 Material{.color = {1.0f, 0.5f, 0.1f, 1.0f}, .emissive = glm::vec3(2.0f, 0.6f, 0.1f), .unlit = true});
        sky.Draw(env, t, 0.35f);
    }

    void OnGui() override
    {
        const glm::vec2 hp(hobbit.position.x, hobbit.position.z);
        char info[128];
        std::snprintf(info, sizeof info, "Pana la vulcan: %.0f m", glm::distance(hp, kVolcano));
        // TODO (cerinta 5): HUD cu zona curenta (Comitatul, tinuturile salbatice, trecatoarea, Mordor).
        Hud("Proiect 7 - Drumul spre Mordor", {"1/2/3: satul / trecatoarea / Mordor   C: camera", std::string("Camera: ") + rig.ModeName(), info});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    gl::Shader terrainShader;
    gl::Texture2D treeTexture, houseTexture, towerTexture;
    std::optional<Mesh> terrainMesh, roadMesh, treeMesh, houseMesh, towerMesh, eyeMesh;
    std::optional<Mesh> hobbitTorso, hobbitLeg, hobbitArm;
    InstanceBuffer houseInstances;
    glm::mat4 bigTree{1.0f};
    Spline road;
    std::vector<glm::vec2> roadSamples;
    float roadDistance = 0.0f;
    Walker hobbit;
    Camera camera;
    CameraRig rig{camera};
};

} // namespace

int main()
{
    static MordorApp app;
    return app.Run();
}
