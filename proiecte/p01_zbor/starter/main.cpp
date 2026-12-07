// Proiect 1 - Zbor peste Carpati: decolare, survol si aterizare (cod de pornire)
//
// Scena porneste deja: relieful real al zonei Brasov (SRTM), pista aeroportului Brasov-Ghimbav,
// turnul de control, hangarele, avionul (OBJ texturat), cerul cu ciclu zi-noapte si camerele.
// Avionul doar ruleaza pe pista. Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kCell = 46.875f; // metri intre doua puncte ale reliefului (vezi make_assets.py)
constexpr double kCenterLat = 45.63, kCenterLon = 25.55;

// Coordonate geografice -> metri in scena (x spre est, z spre sud).
glm::vec2 GeoToLocal(double lat, double lon)
{
    const double mLat = 111320.0, mLon = 111320.0 * std::cos(glm::radians(kCenterLat));
    return {static_cast<float>((lon - kCenterLon) * mLon), static_cast<float>(-(lat - kCenterLat) * mLat)};
}

struct Runway {
    glm::vec2 center;
    glm::vec3 dir;   // spre capatul 21 (nord-est)
    glm::vec3 side;  // spre dreapta pistei
    float length = 2800.0f, width = 45.0f, height = 0.0f;
    glm::vec3 Point(float along, float across) const
    {
        return glm::vec3(center.x, height, center.y) + dir * along + side * across;
    }
};

struct Controls {
    float pitch = 0.0f, roll = 0.0f, yaw = 0.0f; // -1..1
    float throttle = 0.0f;                       // 0..1
    bool brake = false;
};

struct Aircraft {
    float mass = 1100.0f;        // kg
    float wingArea = 16.0f;      // m^2
    float maxThrust = 3800.0f;   // N
    float wheelHeight = 1.25f;   // de la centrul de greutate la baza rotilor

    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    glm::quat orientation{1.0f, 0.0f, 0.0f, 0.0f};
    bool onGround = true;

    glm::vec3 Forward() const { return orientation * glm::vec3(0.0f, 0.0f, -1.0f); }
    glm::vec3 Up() const { return orientation * glm::vec3(0.0f, 1.0f, 0.0f); }
    glm::mat4 Matrix() const { return glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(orientation); }
    float Speed() const { return glm::length(velocity); }

    void Step(float dt, const Controls& c, float groundHeight)
    {
        // TODO (cerinta 1): modelul de zbor. Acum avionul doar accelereaza inainte, pe sol.
        //  - fortele: tractiunea (c.throttle * maxThrust, pe Forward()), greutatea (m * g),
        //    portanta 0.5 * rho * v^2 * S * CL(unghi de atac), perpendiculara pe viteza,
        //    si rezistenta la inaintare 0.5 * rho * v^2 * S * CD, opusa vitezei
        //  - comenzile (c.pitch, c.roll, c.yaw) rotesc orientarea in jurul axelor proprii
        //  - velocity += F / m * dt;  position += velocity * dt
        const glm::vec3 f = Forward();
        float speed = glm::dot(velocity, f) + (c.throttle * maxThrust / mass - (c.brake ? 4.0f : 0.2f)) * dt;
        speed = std::max(speed, 0.0f);
        velocity = f * speed;
        position += velocity * dt;

        // TODO (cerinta 3): contactul cu solul si cu relieful (decolarea, aterizarea, prabusirea).
        position.y = groundHeight + wheelHeight;
        onGround = true;
    }
};

class FlightApp : public Application {
public:
    FlightApp() : Application({.title = "Proiect 1 - Zbor peste Carpati"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(11);

        terrain = Heightfield::FromPng16(Asset("relief_brasov.png"), kCell);
        // Aeroportul Brasov-Ghimbav (LRBV): 45.70 N, 25.517 E, pista 03/21 (30 de grade fata de nord).
        runway.center = GeoToLocal(45.700, 25.5167);
        const float heading = glm::radians(30.0f);
        runway.dir = glm::vec3(std::sin(heading), 0.0f, -std::cos(heading));
        runway.side = glm::vec3(std::cos(heading), 0.0f, std::sin(heading));
        runway.height = terrain.HeightAt(runway.center.x, runway.center.y);
        // Zona aeroportului e aproape plata; o aplatizam (dreptunghi aliniat cu axele, mai simplu).
        terrain.Flatten(runway.center, glm::vec2(1300.0f, 1500.0f), runway.height, 300.0f);
        terrainMesh.emplace(terrain.BuildMesh(1));
        grass = MakeTexture(256, 256, [](float u, float v) {
            const float n = 0.85f + 0.3f * Hash(std::floor(u * 64.0f) * 13.0f + std::floor(v * 64.0f));
            return glm::vec4(glm::vec3(0.35f, 0.48f, 0.22f) * n, 1.0f);
        });

        airplane.emplace(LoadObj(Asset("avion.obj")));
        tower.emplace(LoadObj(Asset("turn.obj")));
        hangar.emplace(LoadObj(Asset("hangar.obj")));
        airplaneTexture = LoadTexture(Asset("avion.png"));
        buildingTexture = LoadTexture(Asset("cladiri.png"));
        runwayMesh.emplace(geometry::Box(runway.width, 0.3f, runway.length));

        aircraft.orientation = glm::angleAxis(std::atan2(-runway.dir.x, -runway.dir.z), glm::vec3(0, 1, 0));
        aircraft.position = runway.Point(-runway.length * 0.5f + 60.0f, 0.0f);

        camera.farPlane = 30000.0f;
        camera.nearPlane = 0.5f;
        rig.distance = 22.0f;
        rig.height = 5.0f;
        rig.cockpitOffset = {0.0f, 0.75f, -1.0f};
        rig.controller.moveSpeed = 80.0f;
        // TODO (cerinta 3): camera nu trebuie sa intre in relief: rig.ground = [this](float x, float z) { ... };
        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        const bool keys = !in.GuiWantsKeyboard() && rig.mode != CameraRig::Mode::Free;
        controls.pitch = (keys && in.IsKeyDown(GLFW_KEY_S) ? 1.0f : 0.0f) - (keys && in.IsKeyDown(GLFW_KEY_W) ? 1.0f : 0.0f);
        controls.roll = (keys && in.IsKeyDown(GLFW_KEY_D) ? 1.0f : 0.0f) - (keys && in.IsKeyDown(GLFW_KEY_A) ? 1.0f : 0.0f);
        controls.yaw = (keys && in.IsKeyDown(GLFW_KEY_Q) ? 1.0f : 0.0f) - (keys && in.IsKeyDown(GLFW_KEY_E) ? 1.0f : 0.0f);
        if (in.IsKeyDown(GLFW_KEY_LEFT_SHIFT)) controls.throttle = std::min(controls.throttle + dt * 0.5f, 1.0f);
        if (in.IsKeyDown(GLFW_KEY_LEFT_CONTROL)) controls.throttle = std::max(controls.throttle - dt * 0.5f, 0.0f);
        controls.brake = in.IsKeyDown(GLFW_KEY_B);

        aircraft.Step(dt, controls, terrain.HeightAt(aircraft.position.x, aircraft.position.z));
        // TODO (cerinta 2): detectati decolarea si aterizarea (viteza verticala la contact, pe pista
        // sau in afara ei) si afisati mesajul cu HudBanner().

        hours = std::fmod(hours + dt * timeSpeed / 3600.0f, 24.0f);
        rig.Update(in, dt, aircraft.Matrix());
    }

    void OnRender() override
    {
        const Environment env = DayNight(hours, 0.00004f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(static_cast<float>(Time()));
        LightSet lights;
        // TODO (cerinta 4): noaptea, luminile pistei si farul avionului (lights.points, lights.spots).
        frame->SetLights(lights);
        frame->Upload();

        lit.Draw(*terrainMesh, glm::mat4(1.0f), Material{.texture = &grass, .uvScale = glm::vec2(200.0f), .specular = 0.02f});
        const glm::mat4 rot = glm::rotate(glm::mat4(1.0f), std::atan2(-runway.dir.x, -runway.dir.z), glm::vec3(0, 1, 0));
        lit.Draw(*runwayMesh, glm::translate(glm::mat4(1.0f), runway.Point(0, 0)) * rot,
                 Material{.color = {0.25f, 0.25f, 0.27f, 1.0f}, .specular = 0.1f});
        const Material building{.texture = &buildingTexture};
        lit.Draw(*tower, glm::translate(glm::mat4(1.0f), runway.Point(200.0f, 260.0f)) * rot, building);
        for (int i = 0; i < 3; ++i) {
            lit.Draw(*hangar, glm::translate(glm::mat4(1.0f), runway.Point(-450.0f + 70.0f * static_cast<float>(i), -230.0f)) * rot *
                                  glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0, 1, 0)),
                     building);
        }
        lit.Draw(*airplane, aircraft.Matrix(), Material{.texture = &airplaneTexture, .shininess = 64.0f, .specular = 0.6f});
        // TODO (cerinta 5): nori (de exemplu billboard-uri instantiate, vezi lab07).
        sky.Draw(env, static_cast<float>(Time()), cloudCover);
    }

    void OnGui() override
    {
        char info[96];
        std::snprintf(info, sizeof info, "Viteza %.0f km/h   Altitudine %.0f m   Gaz %.0f%%", aircraft.Speed() * 3.6f,
                      aircraft.position.y - aircraft.wheelHeight, controls.throttle * 100.0f);
        Hud("Proiect 1 - Zbor peste Carpati",
            {"S/W: tangaj   A/D: ruliu   Q/E: palonier", "Shift/Ctrl: gaz   B: frane   C: camera",
             std::string("Camera: ") + rig.ModeName(), info});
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
    Heightfield terrain;
    Runway runway;
    std::optional<Mesh> terrainMesh, runwayMesh, airplane, tower, hangar;
    gl::Texture2D grass, airplaneTexture, buildingTexture;
    Camera camera;
    CameraRig rig{camera};
    Aircraft aircraft;
    Controls controls;
    float hours = 10.5f, timeSpeed = 60.0f, cloudCover = 0.45f;
};

} // namespace

int main()
{
    static FlightApp app;
    return app.Run();
}
