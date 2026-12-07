// Proiect 14 - Poligonul de tancuri (cod de pornire)
//
// Scena porneste deja: terenul poligonului (zgomot, 512 m, cu dealuri pe margini), cerul, tintele si
// obstacolele (blocuri de beton, arici antitanc, ziduri, butoaie; instantiate), sasiul tancului la baza si
// elicopterul oprit deasupra ei. Camera: C schimba modul (din spate, din cabina, libera).
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kCell = 2.0f;           // terenul: 257 x 257 varfuri, 512 m
constexpr int kGrid = 257;
const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

// Unghiul (yaw) unei directii orizontale; 0 = spre -Z, pozitiv = spre stanga.
float YawOf(const glm::vec3& d) { return std::atan2(-d.x, -d.z); }

struct Target {
    glm::vec3 position;
    float yaw = 0.0f;
    glm::mat4 Matrix() const { return glm::rotate(glm::translate(glm::mat4(1.0f), position), yaw, kUp); }
};

struct Obstacle {
    glm::vec2 position;
    float radius;
    float height;
    int kind;                 // 0 bloc, 1 arici, 2 zid, 3 butoi
    float yaw;
};

} // namespace

class TankApp : public Application {
public:
    TankApp() : Application({.title = "Proiect 14 - Poligonul de tancuri"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(14, 256);

        terrain = Heightfield::FromNoise(kGrid, kGrid, kCell, 7.0f, 0.012f, 5, 14);
        for (int z = 0; z < kGrid; ++z) {
            for (int x = 0; x < kGrid; ++x) {
                const glm::vec2 p(static_cast<float>(x) * kCell - terrain.SizeX() * 0.5f, static_cast<float>(z) * kCell - terrain.SizeZ() * 0.5f);
                terrain.At(x, z) += glm::smoothstep(190.0f, 256.0f, std::max(std::abs(p.x), std::abs(p.y))) * 28.0f;
            }
        }
        terrain.Flatten({0.0f, 50.0f}, {22.0f, 22.0f}, terrain.HeightAt(0.0f, 50.0f), 12.0f); // baza
        terrain.UpdateRange();
        terrainMesh.emplace(terrain.BuildMesh(1));
        terrainShader = LoadShader(paths::Lab("shaders/terrain.vert"), paths::Lab("shaders/terrain.frag"));
        trackShader = LoadShader(paths::Lab("shaders/track.vert"), CommonShader("lit.frag"));
        for (const auto* s : {&terrainShader, &trackShader}) BindUniformBlock(*s, "Frame", kFrameBinding);

        grass = LoadTexture(Asset("iarba.png"));
        tankTexture = LoadTexture(Asset("tanc.png"));
        trackTexture = LoadTexture(Asset("senila.png"));
        heliTexture = LoadTexture(Asset("elicopter.png"));
        propTexture = LoadTexture(Asset("obstacole.png"));
        targetTexture = LoadTexture(Asset("tinta.png"));

        // Piesele tancului au originea in articulatia lor (vezi make_assets.py):
        //   tanc_corp: pe sol, in centru, fata spre -Z; tanc_turela: la (0, 2.05, 0.3) pe corp;
        //   tanc_teava: la (0, 0.45, -1.6) pe turela, spre -Z; senila: bucla in jurul axei X, la x = +-1.45,
        //   y 0..0.9, z +-3.35; roata_rulare: raza 0.42, axa X, centrul la y = 0.45, z intre -2.9 si 2.9.
        // Elicopterul: elicopter.obj (fata spre -Z), rotor.obj la (0, 2.9, 0.2), rotor_coada.obj (axa X) la
        // (0.35, 2.3, 8.6).
        hullMesh.emplace(LoadObj(Asset("tanc_corp.obj")));
        turretMesh.emplace(LoadObj(Asset("tanc_turela.obj")));
        barrelMesh.emplace(LoadObj(Asset("tanc_teava.obj")));
        trackMesh.emplace(LoadObj(Asset("senila.obj")));
        wheelMesh.emplace(LoadObj(Asset("roata_rulare.obj")));
        heliMesh.emplace(LoadObj(Asset("elicopter.obj")));
        rotorMesh.emplace(LoadObj(Asset("rotor.obj")));
        tailRotorMesh.emplace(LoadObj(Asset("rotor_coada.obj")));
        targetMesh.emplace(LoadObj(Asset("tinta.obj")));
        propMeshes[0].emplace(LoadObj(Asset("bloc.obj")));
        propMeshes[1].emplace(LoadObj(Asset("arici.obj")));
        propMeshes[2].emplace(LoadObj(Asset("zid.obj")));
        propMeshes[3].emplace(LoadObj(Asset("butoi.obj")));
        for (int k = 0; k < 4; ++k) propInstances[k].Attach(*propMeshes[k]);
        BuildRange();

        tankPosition = {0.0f, 40.0f};
        heliMatrix = glm::translate(glm::mat4(1.0f), {12.0f, terrain.HeightAt(12.0f, 60.0f) + 30.0f, 60.0f});

        camera.farPlane = 2500.0f;
        camera.nearPlane = 0.2f;
        rig.mode = CameraRig::Mode::Follow;
        rig.distance = 16.0f;
        rig.height = 6.0f;
        rig.cockpitOffset = {0.55f, 2.9f, -0.5f};
        rig.controller.moveSpeed = 40.0f;
        rig.ground = [this](float x, float z) { return terrain.HeightAt(x, z); };
        glEnable(GL_DEPTH_TEST);
    }

    // Tintele (10, pe un arc in fata bazei, cu fata spre ea) si obstacolele, asezate la intamplare.
    void BuildRange()
    {
        std::uint32_t rng = 1414;
        auto free = [&](glm::vec2 p, float r) {
            if (glm::length(p - glm::vec2(0.0f, 50.0f)) < 30.0f + r) return false;
            for (const auto& o : obstacles) {
                if (glm::distance(o.position, p) < o.radius + r + 3.0f) return false;
            }
            for (const auto& t : targets) {
                if (glm::distance(glm::vec2(t.position.x, t.position.z), p) < r + 6.0f) return false;
            }
            return std::abs(p.x) < 180.0f && std::abs(p.y) < 180.0f;
        };
        for (int i = 0; i < 10; ++i) {
            for (int tries = 0; tries < 50; ++tries) {
                const float a = glm::radians(-70.0f + 140.0f * (static_cast<float>(i) + Random01(rng)) / 10.0f);
                const float d = 70.0f + 120.0f * Random01(rng);
                const glm::vec2 p = glm::vec2(0.0f, 50.0f) + glm::vec2(-std::sin(a), -std::cos(a)) * d;
                if (!free(p, 3.0f)) continue;
                targets.push_back({{p.x, terrain.HeightAt(p.x, p.y) - 0.1f, p.y}, YawOf(glm::vec3(p.x, 0.0f, p.y - 50.0f)) + glm::pi<float>()});
                break;
            }
        }
        auto place = [&](int kind, float radius, float height, int count) {
            for (int i = 0, tries = 0; i < count && tries < count * 40; ++tries) {
                const glm::vec2 p((Random01(rng) - 0.5f) * 340.0f, (Random01(rng) - 0.5f) * 340.0f);
                if (!free(p, radius)) continue;
                obstacles.push_back({p, radius, height, kind, Random01(rng) * 6.2832f});
                ++i;
            }
        };
        place(2, 4.2f, 3.6f, 7);
        for (int line = 0; line < 4; ++line) {
            const glm::vec2 start((Random01(rng) - 0.5f) * 260.0f, (Random01(rng) - 0.5f) * 260.0f);
            const float a = Random01(rng) * 3.1416f;
            for (int k = 0; k < 6; ++k) {
                const glm::vec2 p = start + glm::vec2(std::cos(a), std::sin(a)) * (static_cast<float>(k) * 5.0f);
                if (free(p, 1.3f)) obstacles.push_back({p, 1.3f, 1.6f, 1, Random01(rng) * 6.2832f});
            }
        }
        place(0, 1.6f, 1.2f, 24);
        for (int group = 0; group < 6; ++group) {
            const glm::vec2 c((Random01(rng) - 0.5f) * 300.0f, (Random01(rng) - 0.5f) * 300.0f);
            for (int k = 0; k < 5; ++k) {
                const glm::vec2 p = c + glm::vec2(Random01(rng) - 0.5f, Random01(rng) - 0.5f) * 4.0f;
                obstacles.push_back({p, 0.4f, 0.9f, 3, Random01(rng) * 6.2832f});
            }
        }
        std::array<std::vector<glm::mat4>, 4> lists;
        for (const auto& o : obstacles) {
            const float y = terrain.HeightAt(o.position.x, o.position.y) - (o.kind == 3 ? 0.0f : 0.15f);
            lists[static_cast<std::size_t>(o.kind)].push_back(glm::rotate(glm::translate(glm::mat4(1.0f), {o.position.x, y, o.position.y}), o.yaw, kUp));
        }
        for (int k = 0; k < 4; ++k) propInstances[k].Set(lists[static_cast<std::size_t>(k)]);
    }

    glm::mat4 HullMatrix() const
    {
        // TODO (cerinta 2): inaltimea si inclinarea dupa teren: punctele de contact ale senilelor
        // (x = +-1.45, z = +-3.0) dau pozitia (media) si axele (fata - spate, dreapta - stanga).
        const glm::vec3 p(tankPosition.x, terrain.HeightAt(tankPosition.x, tankPosition.y), tankPosition.y);
        return glm::rotate(glm::translate(glm::mat4(1.0f), p), tankYaw, kUp);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard() && in.WasKeyPressed(GLFW_KEY_N)) hours = hours > 7.0f && hours < 19.0f ? 22.0f : 11.0f;

        // TODO (cerinta 2): conducerea. W/S inainte / inapoi (cu acceleratie), A/D rotesc tancul (directie
        // diferentiala: senila din exterior merge mai repede; poate vira si pe loc). Fiecare senila are
        // distanta ei parcursa (pentru textura derulata si rotile de rulare). Tancul nu trece prin
        // obstacole si tinte (cercuri) si nu iese din poligon (+-235 m).

        // TODO (cerinta 1): turela (Q/E, in jurul axei Y a sasiului) si teava (R/F, intre -6 si +20 de grade).

        // TODO (cerinta 3): elicopterul patruleaza pe o spline inchisa (Spline(puncte, true)) la ~45 m
        // deasupra terenului, cu fata pe directia de mers si inclinat in viraje.

        // TODO (cerinta 4): tragerea (Spatiu, reincarcare 2.5 s): proiectilul pleaca din gura tevii
        // (z = -4.9 pe teava) cu ~250 m/s si cade sub gravitatie (pasi mici: la 250 m/s un cadru = ~4 m).
        // La impact cu terenul, un obstacol sau o tinta: o explozie; tinta lovita se rastoarna (si se ridica
        // dupa cateva secunde).

        rig.Update(in, dt, HullMatrix());
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = DayNight(hours, 0.0f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        LightSet lights;
        // TODO (cerinta 5): noaptea, farurile tancului (doua spoturi, la (+-0.7, 1.75, -3.7) pe sasiu).
        frame->SetLights(lights);
        frame->Upload();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        terrainShader.Use();
        terrainShader.Set("uGrass", 0);
        grass.Bind(0);
        terrainMesh->Draw();

        // TODO (cerinta 1): tancul ca ierarhie: sasiul -> turela -> teava; senilele si rotile de rulare
        // (6 pe fiecare parte) pe sasiu. Senilele se deseneaza cu trackShader (uScroll = distanta / 1.36).
        lit.Draw(*hullMesh, HullMatrix(), Material{.texture = &tankTexture, .specular = 0.2f});

        // TODO (cerinta 3): rotorul principal (in jurul axei Y) si rotorul de coada (axa X) se invart.
        lit.Draw(*heliMesh, heliMatrix, Material{.texture = &heliTexture, .shininess = 48.0f, .specular = 0.5f});

        for (int k = 0; k < 4; ++k) lit.DrawInstanced(*propMeshes[k], propInstances[k], Material{.texture = &propTexture, .specular = k == 3 ? 0.5f : 0.1f});
        for (const auto& tg : targets) lit.Draw(*targetMesh, tg.Matrix(), Material{.texture = &targetTexture, .specular = 0.1f});
        sky.Draw(env, t, 0.45f);
    }

    void OnGui() override
    {
        // TODO (cerinta 5): viteza, unghiurile turelei si tevii, starea reincarcarii si loviturile.
        char line[120];
        std::snprintf(line, sizeof line, "camera: %s   ora %02d:%02d", rig.ModeName(), static_cast<int>(hours), static_cast<int>(std::fmod(hours, 1.0f) * 60.0f));
        Hud("Proiect 14 - Poligonul de tancuri", {"C: camera   N: zi/noapte", line});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Heightfield terrain;
    gl::Shader terrainShader, trackShader;
    gl::Texture2D grass, tankTexture, trackTexture, heliTexture, propTexture, targetTexture;
    std::optional<Mesh> terrainMesh, hullMesh, turretMesh, barrelMesh, trackMesh, wheelMesh, heliMesh, rotorMesh, tailRotorMesh, targetMesh;
    std::array<std::optional<Mesh>, 4> propMeshes;
    std::array<InstanceBuffer, 4> propInstances;
    std::vector<Target> targets;
    std::vector<Obstacle> obstacles;

    glm::vec2 tankPosition{0.0f};
    float tankYaw = 0.0f;
    glm::mat4 heliMatrix{1.0f};
    float hours = 15.0f;
    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static TankApp app;
    return app.Run();
}
