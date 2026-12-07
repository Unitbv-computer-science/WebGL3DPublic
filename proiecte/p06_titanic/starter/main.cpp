// Proiect 6 - Oceanul Titanicului: valuri si aisberg (cod de pornire)
//
// Scena porneste deja: noaptea de 14 aprilie 1912 (cer cu stele), oceanul (o grila care urmareste
// camera, deocamdata plata), pachebotul care inainteaza drept si aisbergul din calea lui.
// Camera: C (libera, din spate, puntea de comanda). Cerintele sunt marcate cu TODO (cerinta N);
// vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kGridSize = 2400.0f;
constexpr int kGridCells = 400;
constexpr float kIcebergRadius = 34.0f;

struct Liner {
    glm::vec3 position{0.0f};
    float heading = 0.0f; // radiani, 0 = spre -Z (nord)
    float speed = 10.5f;  // m/s
    float pitch = 0.0f, roll = 0.0f;

    glm::vec3 Forward() const { return {-std::sin(heading), 0.0f, -std::cos(heading)}; }
    glm::mat4 Matrix() const
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        m = glm::rotate(m, heading, glm::vec3(0, 1, 0));
        m = glm::rotate(m, pitch, glm::vec3(1, 0, 0));
        return glm::rotate(m, roll, glm::vec3(0, 0, 1));
    }
};

class TitanicApp : public Application {
public:
    TitanicApp() : Application({.title = "Proiect 6 - Oceanul Titanicului"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(1912, 512);
        waves = WaveSet::Ocean();
        waves.waves[3].wavelength = 14.0f; // cea mai scurta unda: cel putin 2 celule ale grilei (6 m)
        waves.waves[3].amplitude = 0.25f;
        oceanShader = LoadShader(paths::Lab("shaders/ocean.vert"), paths::Lab("shaders/ocean.frag"));
        ocean.emplace(geometry::Grid(kGridSize, kGridSize, kGridCells, kGridCells));

        liner.emplace(LoadObj(Asset("pachebot.obj")));
        linerTexture = LoadTexture(Asset("pachebot.png"));
        iceberg.emplace(LoadObj(Asset("aisberg.obj")));
        icebergPosition = {55.0f, -6.0f, -2300.0f};

        camera.farPlane = 20000.0f;
        camera.nearPlane = 0.5f;
        rig.distance = 330.0f;
        rig.height = 70.0f;
        rig.smoothing = 3.0f;
        rig.cockpitOffset = {0.0f, 33.5f, -60.0f};
        rig.controller.moveSpeed = 40.0f;
        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        // TODO (cerinta 3): telegraful (W/S) si carma (A/D), cu inertie mare; coliziunea cu aisbergul
        // (centrul lui in sistemul navei, comparat cu dreptunghiul corpului) si mesajul cu HudBanner.
        ship.position += ship.Forward() * ship.speed * dt;
        // TODO (cerinta 2): plutirea. Inaltimea apei (waves.HeightAt, aceeasi formula ca in shader) la
        // prova, pupa si in cele doua borduri -> inaltimea, tangajul si ruliul navei. Si aisbergul pluteste.
        rig.Update(in, dt, glm::rotate(glm::translate(glm::mat4(1.0f), ship.position), ship.heading, glm::vec3(0, 1, 0)));
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        Environment env = DayNight(23.67f, 0.0f);
        env.sunColor = glm::vec3(0.22f, 0.26f, 0.38f) * 2.6f; // noapte fara luna: lumina stelelor, exagerata
        env.ambient = glm::vec3(0.03f, 0.035f, 0.055f) * 2.6f;
        // TODO (cerinta 5): ceata joasa peste ocean (env.fogDensity, env.fogColor), reglabila din ImGui.
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        LightSet lights;
        // TODO (cerinta 4): luminile puntii (lumini punctuale) si hublourile luminate (instancing,
        // cateva sute de dreptunghiuri emisive pe corpul navei, cu matricea navei * pozitia locala).
        frame->SetLights(lights);
        frame->Upload();
        glClearColor(env.fogColor.r, env.fogColor.g, env.fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        lit.Draw(*liner, ship.Matrix(), Material{.texture = &linerTexture, .shininess = 24.0f, .specular = 0.2f});
        lit.Draw(*iceberg, glm::scale(glm::translate(glm::mat4(1.0f), icebergPosition), glm::vec3(kIcebergRadius, 32.0f, kIcebergRadius * 0.9f)),
                 Material{.color = {0.82f, 0.9f, 0.98f, 1.0f}, .shininess = 64.0f, .specular = 0.5f});

        const float cell = kGridSize / kGridCells;
        const glm::vec2 offset = glm::floor(glm::vec2(camera.Position().x, camera.Position().z) / cell) * cell;
        waves.Apply(oceanShader, t);
        oceanShader.Use();
        oceanShader.Set("uGridOffset", offset);
        ocean->Draw();
        sky.Draw(env, t, 0.0f);
    }

    void OnGui() override
    {
        char info[96];
        std::snprintf(info, sizeof info, "Viteza %.1f noduri", ship.speed * 1.944f);
        // TODO (cerinta 5): HUD cu ora, viteza in noduri, capul (busola), telegraful si carma.
        Hud("Proiect 6 - Oceanul Titanicului", {"C: camera", std::string("Camera: ") + rig.ModeName(), info});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    WaveSet waves;
    gl::Shader oceanShader;
    std::optional<Mesh> ocean, liner, iceberg;
    gl::Texture2D linerTexture;
    Liner ship;
    glm::vec3 icebergPosition{0.0f};
    Camera camera;
    CameraRig rig{camera};
};

} // namespace

int main()
{
    static TitanicApp app;
    return app.Run();
}
