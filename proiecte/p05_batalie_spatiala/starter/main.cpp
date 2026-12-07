// Proiect 5 - Batalie spatiala (cod de pornire)
//
// Scena porneste deja: spatiul (cubemap cu stele si nebuloasa), soarele, o planeta (deocamdata
// o sfera albastra), nava jucatorului (W/S = viteza, merge doar drept) si patru nave inamice
// oprite in fata ei, ca tinte. Camera: C (libera, din spate, cabina).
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

constexpr float kPlanetRadius = 2500.0f;

struct Ship {
    glm::vec3 position{0.0f};
    glm::quat orientation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 velocity{0.0f};
    float throttle = 0.4f;

    glm::vec3 Forward() const { return orientation * glm::vec3(0, 0, -1); }
    glm::mat4 Matrix() const { return glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(orientation); }
};

class SpaceApp : public Application {
public:
    SpaceApp() : Application({.title = "Proiect 5 - Batalie spatiala"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(55, 512); // folosim doar cubemap-ul lui (stele in R, nori in G), cu shaderul nostru
        spaceShader = LoadShader(paths::Lab("shaders/space.vert"), paths::Lab("shaders/space.frag"));
        planetShader = LoadShader(paths::Lab("shaders/planet.vert"), paths::Lab("shaders/planet.frag"));
        skyCube.emplace(geometry::Box(2.0f, 2.0f, 2.0f));
        sphere.emplace(geometry::Sphere(1.0f, 96, 48));

        player.emplace(LoadObj(Asset("nava.obj")));
        enemyMesh.emplace(LoadObj(Asset("inamic.obj")));
        playerTexture = LoadTexture(Asset("nava.png"));
        enemyTexture = LoadTexture(Asset("inamic.png"));

        planetPosition = {0.0f, 0.0f, -9000.0f};
        me.position = planetPosition + glm::vec3(0.0f, 300.0f, kPlanetRadius * 1.9f + 2200.0f);
        me.orientation = glm::quatLookAt(glm::normalize(planetPosition - me.position), glm::vec3(0, 1, 0));
        for (int i = 0; i < 4; ++i) {
            Ship e;
            e.position = me.position + me.Forward() * (400.0f + 150.0f * static_cast<float>(i)) +
                         glm::vec3((static_cast<float>(i) - 1.5f) * 60.0f, 20.0f * static_cast<float>(i % 2), 0.0f);
            e.orientation = glm::quatLookAt(glm::normalize(me.position - e.position), glm::vec3(0, 1, 0));
            enemies.push_back(e);
        }
        // TODO (cerinta 2): centura de asteroizi: >= 10 000 de instante ale lui assets/asteroid.obj
        // (InstanceBuffer + lit.DrawInstanced), intr-un inel in jurul planetei, cu marimi si rotatii aleatoare.

        camera.farPlane = 60000.0f;
        camera.nearPlane = 0.5f;
        rig.distance = 30.0f;
        rig.height = 7.0f;
        rig.cockpitOffset = {0.0f, 1.2f, -1.0f};
        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        const bool keys = !in.GuiWantsKeyboard() && rig.mode != CameraRig::Mode::Free;
        if (keys && in.IsKeyDown(GLFW_KEY_W)) me.throttle = std::min(me.throttle + dt * 0.6f, 1.0f);
        if (keys && in.IsKeyDown(GLFW_KEY_S)) me.throttle = std::max(me.throttle - dt * 0.6f, 0.0f);
        // TODO (cerinta 1): sagetile = tangaj si giratie, A/D = ruliu, in jurul axelor PROPRII ale navei
        // (orientation = orientation * angleAxis(...)); viteza se aliniaza treptat cu directia navei.
        me.velocity = me.Forward() * me.throttle * 160.0f;
        me.position += me.velocity * dt;

        // TODO (cerinta 4): Spatiu = lasere (din tunurile de la capetele aripilor, alternativ);
        // proiectilele zboara drept, dispar dupa 2 s; o nava inamica lovita de 3 ori dispare.
        // TODO (cerinta 5): coliziunea navei cu asteroizii si cu planeta.
        rig.Update(in, dt, me.Matrix());
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        Environment env;
        env.sunDirection = glm::normalize(glm::vec3(0.6f, 0.3f, 0.75f));
        env.sunColor = glm::vec3(1.25f, 1.2f, 1.1f);
        env.ambient = glm::vec3(0.035f, 0.035f, 0.05f);
        env.dayFactor = 0.0f;
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights({});
        frame->Upload();

        planetShader.Use();
        planetShader.Set("uModel", glm::scale(glm::translate(glm::mat4(1.0f), planetPosition), glm::vec3(kPlanetRadius)));
        sphere->Draw();
        if (rig.mode != CameraRig::Mode::Cockpit) {
            lit.Draw(*player, me.Matrix(), Material{.texture = &playerTexture, .shininess = 64.0f, .specular = 0.6f});
        }
        for (const auto& e : enemies) {
            lit.Draw(*enemyMesh, e.Matrix(), Material{.texture = &enemyTexture, .shininess = 48.0f, .specular = 0.5f});
        }

        // Spatiul: ultimul dintre obiectele opace, la adancimea 1.0.
        spaceShader.Use();
        spaceShader.Set("uSkyMap", 0);
        spaceShader.Set("uNebulaA", glm::vec3(0.3f, 0.1f, 0.5f));
        spaceShader.Set("uNebulaB", glm::vec3(0.1f, 0.3f, 0.6f));
        spaceShader.Set("uStretch", 0.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, sky.Cubemap());
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        skyCube->Draw();
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
    }

    void OnGui() override
    {
        char info[96];
        std::snprintf(info, sizeof info, "Viteza %.0f m/s", glm::length(me.velocity));
        // TODO (cerinta 5): HUD cu scutul / corpul navei si un marcaj pe ecran pentru fiecare inamic.
        Hud("Proiect 5 - Batalie spatiala", {"W/S: viteza   C: camera", std::string("Camera: ") + rig.ModeName(), info});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    gl::Shader spaceShader, planetShader;
    std::optional<Mesh> skyCube, sphere, player, enemyMesh;
    gl::Texture2D playerTexture, enemyTexture;
    glm::vec3 planetPosition{0.0f};
    Ship me;
    std::vector<Ship> enemies;
    Camera camera;
    CameraRig rig{camera};
};

} // namespace

int main()
{
    static SpaceApp app;
    return app.Run();
}
