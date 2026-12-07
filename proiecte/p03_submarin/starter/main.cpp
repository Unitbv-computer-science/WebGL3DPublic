// Proiect 3 - Submarin: suprafata, adanc si sonar (cod de pornire)
//
// Scena porneste deja: golful (fundul marii din zgomot Perlin si o insula), suprafata apei,
// submarinul, epava, stancile, cerul cu ciclu zi-noapte si camerele (C).
// Submarinul doar inainteaza la suprafata. Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kWorld = 3000.0f; // latura golfului (m)
constexpr float kWaterLevel = 0.0f;

struct Submarine {
    glm::vec3 position{0.0f, -1.5f, 600.0f};
    float heading = 0.0f; // radiani, 0 = spre -Z
    float speed = 0.0f;   // m/s inainte
    float throttle = 0.0f;
    float draft = 1.6f;   // la suprafata, centrul submarinului e cu 'draft' metri sub apa

    glm::vec3 Forward() const { return {-std::sin(heading), 0.0f, -std::cos(heading)}; }
    float Depth() const { return std::max(0.0f, kWaterLevel - position.y - draft); }
    glm::mat4 Matrix() const
    {
        return glm::rotate(glm::translate(glm::mat4(1.0f), position), heading, glm::vec3(0, 1, 0));
    }
};

class SubmarineApp : public Application {
public:
    SubmarineApp() : Application({.title = "Proiect 3 - Submarin"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(21);
        waves = WaveSet::Calm();

        // Fundul marii: zgomot + o insula in nord-est; adancimea creste spre sud.
        floor = Heightfield::FromNoise(257, 257, kWorld / 256.0f, 70.0f, 0.02f, 5, 17);
        for (int z = 0; z < floor.Depth(); ++z) {
            for (int x = 0; x < floor.Width(); ++x) {
                const glm::vec2 p(static_cast<float>(x) * floor.CellSize() - kWorld * 0.5f,
                                  static_cast<float>(z) * floor.CellSize() - kWorld * 0.5f);
                const glm::vec2 d = p - glm::vec2(700.0f, -650.0f);
                const float island = 110.0f * std::exp(-glm::dot(d, d) / (2.0f * 260.0f * 260.0f));
                floor.At(x, z) = floor.At(x, z) - 85.0f - p.y * 0.02f + island;
            }
        }
        floor.UpdateRange();
        floorMesh.emplace(floor.BuildMesh(1));
        const PerlinNoise noise(3);
        sand = MakeTexture(256, 256, [&](float u, float v) {
            const float n = static_cast<float>(noise.Fbm(u * 24.0, v * 24.0, 4, 0.55));
            return glm::vec4(glm::vec3(0.76f, 0.70f, 0.52f) * (0.7f + 0.5f * n), 1.0f);
        });

        waterShader = LoadShader(paths::Lab("shaders/water.vert"), paths::Lab("shaders/water.frag"));
        waterMesh.emplace(geometry::Grid(kWorld, kWorld, 300, 300));

        sub.emplace(LoadObj(Asset("submarin.obj")));
        prop.emplace(LoadObj(Asset("elice.obj")));
        wreck.emplace(LoadObj(Asset("epava.obj")));
        rock.emplace(LoadObj(Asset("stanca.obj")));
        subTexture = LoadTexture(Asset("submarin.png"));
        wreckTexture = LoadTexture(Asset("epava.png"));
        wreckPosition = {-350.0f, 0.0f, 150.0f};
        wreckPosition.y = floor.HeightAt(wreckPosition.x, wreckPosition.z) + 1.0f;

        std::uint32_t rng = 5;
        std::vector<glm::mat4> rocks;
        for (int i = 0; i < 260; ++i) {
            const float x = (Random01(rng) - 0.5f) * kWorld * 0.95f, z = (Random01(rng) - 0.5f) * kWorld * 0.95f;
            const float s = 1.5f + Random01(rng) * 5.0f;
            glm::mat4 m = glm::translate(glm::mat4(1.0f), {x, floor.HeightAt(x, z) - s * 0.3f, z});
            rocks.push_back(glm::scale(glm::rotate(m, Random01(rng) * 6.3f, glm::vec3(0, 1, 0)), glm::vec3(s)));
        }
        rockInstances.Set(rocks);
        rockInstances.Attach(*rock);

        camera.farPlane = 6000.0f;
        camera.nearPlane = 0.3f;
        rig.distance = 60.0f;
        rig.height = 12.0f;
        rig.cockpitOffset = {0.0f, 7.5f, -3.0f}; // periscopul
        rig.controller.moveSpeed = 25.0f;
        // TODO (cerinta 4): camera nu trebuie sa intre in fundul marii: rig.ground = ...
        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        const bool keys = !in.GuiWantsKeyboard() && rig.mode != CameraRig::Mode::Free;
        const float t = static_cast<float>(Time());
        if (keys && in.IsKeyDown(GLFW_KEY_W)) s.throttle = std::min(s.throttle + dt * 0.4f, 1.0f);
        if (keys && in.IsKeyDown(GLFW_KEY_S)) s.throttle = std::max(s.throttle - dt * 0.4f, -0.4f);

        // TODO (cerinta 1): comenzile si miscarea submarinului.
        //  - A/D = carma (heading), cu efect mai mic la viteza mica
        //  - F/R = balastul: scufundare / urcare, cu inertie (viteza verticala care creste treptat)
        //  - viteza tinde spre throttle * viteza maxima (inertie), nu se schimba instantaneu
        s.speed = s.throttle * 9.0f;
        s.position += s.Forward() * s.speed * dt;

        // TODO (cerinta 2): la suprafata, submarinul pluteste pe valuri: inaltimea din
        // waves.Offset(xz, t, &normala) si inclinarea dupa normala valului.
        (void)t;

        // TODO (cerinta 4): coliziunea cu fundul marii si cu insula (floor.HeightAt) si marginile golfului.

        hours = std::fmod(hours + dt * timeSpeed / 3600.0f, 24.0f);
        rig.Update(in, dt, s.Matrix());
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const bool underwater = camera.Position().y < kWaterLevel;
        Environment env = DayNight(hours, 0.0004f);
        // TODO (cerinta 3): sub apa, ceata devine albastru-verzuie si mai deasa, iar lumina soarelui
        // scade cu adancimea camerei (exponential). Cerul nu se mai vede.
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        LightSet lights;
        // TODO (cerinta 5): farul submarinului (lights.spots) si o lumina de pozitie pe turela.
        frame->SetLights(lights);
        frame->Upload();
        glClearColor(env.fogColor.r, env.fogColor.g, env.fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        lit.Draw(*floorMesh, glm::mat4(1.0f), Material{.texture = &sand, .uvScale = glm::vec2(100.0f), .specular = 0.03f});
        lit.Draw(*wreck, glm::rotate(glm::translate(glm::mat4(1.0f), wreckPosition), glm::radians(25.0f), glm::vec3(0.2f, 1, 1)),
                 Material{.texture = &wreckTexture, .specular = 0.05f});
        lit.DrawInstanced(*rock, rockInstances, Material{.color = {0.42f, 0.40f, 0.38f, 1.0f}, .specular = 0.05f});
        const glm::mat4 m = s.Matrix();
        lit.Draw(*sub, m, Material{.texture = &subTexture, .shininess = 48.0f, .specular = 0.35f});
        lit.Draw(*prop, m * glm::translate(glm::mat4(1.0f), {0.0f, 0.0f, 22.3f}), Material{.color = {0.7f, 0.55f, 0.3f, 1.0f}});
        sky.Draw(env, t, cloudCover);

        // Apa ultima, transparenta (dupa obiectele opace).
        waves.Apply(waterShader, t);
        waterShader.Use();
        waterShader.Set("uUnderwater", underwater);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        waterMesh->Draw();
        glDisable(GL_BLEND);
    }

    void OnGui() override
    {
        char info[96];
        std::snprintf(info, sizeof info, "Viteza %.1f noduri   Adancime %.0f m", s.speed * 1.944f, s.Depth());
        // TODO (cerinta 5): adancimetrul si distanta pana la fund (sub chila) in HUD.
        Hud("Proiect 3 - Submarin", {"W/S: elicea   C: camera", std::string("Camera: ") + rig.ModeName(), info});
        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 290.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Setari");
        ImGui::SliderFloat("Ora", &hours, 0.0f, 24.0f);
        ImGui::SliderFloat("Viteza timpului", &timeSpeed, 0.0f, 3600.0f);
        ImGui::SliderFloat("Nori", &cloudCover, 0.0f, 1.0f);
        ImGui::End();
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    WaveSet waves;
    Heightfield floor;
    std::optional<Mesh> floorMesh, waterMesh, sub, prop, wreck, rock;
    gl::Shader waterShader;
    gl::Texture2D sand, subTexture, wreckTexture;
    InstanceBuffer rockInstances;
    glm::vec3 wreckPosition{0.0f};

    Camera camera;
    CameraRig rig{camera};
    Submarine s;
    float hours = 11.0f, timeSpeed = 30.0f, cloudCover = 0.5f;
};

} // namespace

int main()
{
    static SubmarineApp app;
    return app.Run();
}
