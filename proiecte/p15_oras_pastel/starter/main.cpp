// Proiect 15 - Orasul de jucarie in stil pastel (cod de pornire)
//
// Scena porneste deja: iarba, strazile (strada.png: o celula de 22 m a grilei), gazonul celor 60 de
// cvartale (8 x 8, fara cele 4 din mijloc, unde e parcul), parcul cu fantana si suportul rotii mari, cerul
// si personajul (deocamdata doar corpul, nemiscat). Toate modelele sunt incarcate. Camera: C schimba modul
// (din spate, din ochii personajului, libera). Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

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

constexpr int kBlocks = 8;          // 8 x 8 cvartale
constexpr float kPitch = 22.0f;     // un cvartal + o strada
constexpr float kLot = 14.0f;       // latura gazonului unui cvartal
constexpr float kTile = 0.25f;      // inaltimea gazonului (bordura)
constexpr float kParkHalf = 29.0f;  // parcul acopera cele 4 cvartale din mijloc (si strazile dintre ele)
const glm::vec3 kUp(0.0f, 1.0f, 0.0f);
const glm::vec2 kWheelPosition{-15.0f, -15.0f};

// Centrul cvartalului (i, j); strazile sunt pe liniile x, z = 22 * k (k = -4..4).
glm::vec2 BlockCenter(int i, int j) { return {(static_cast<float>(i) - 3.5f) * kPitch, (static_cast<float>(j) - 3.5f) * kPitch}; }
bool InPark(int i, int j) { return (i == 3 || i == 4) && (j == 3 || j == 4); }

} // namespace

class PastelApp : public Application {
public:
    PastelApp() : Application({.title = "Proiect 15 - Orasul pastel"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(15, 256);

        atlas = LoadTexture(Asset("oras.png"));
        grass = LoadTexture(Asset("iarba.png"));
        street = LoadTexture(Asset("strada.png"));

        // Modelele (vezi make_assets.py): casele au peretii si acoperisul separat (culori diferite, prin
        // culoarea instantei), fata spre +Z; masina are fata spre -Z; roata mare se aseaza cu axul la
        // y = 13 pe suport; cabinele se agata de capetele spitelor (raza 10); bratele personajului se
        // prind la (+-0.25, 1.33, 0), picioarele la (+-0.1, 0.86, 0).
        const char* houseFiles[] = {"casa1", "casa2", "casa3"};
        for (int t = 0; t < 3; ++t) {
            houseWalls[t].emplace(LoadObj(Asset(std::string(houseFiles[t]) + ".obj")));
            houseRoofs[t].emplace(LoadObj(Asset(std::string(houseFiles[t]) + "_acoperis.obj")));
        }
        treeMesh.emplace(LoadObj(Asset("copac.obj")));
        benchMesh.emplace(LoadObj(Asset("banca.obj")));
        lampMesh.emplace(LoadObj(Asset("felinar.obj")));
        fountainMesh.emplace(LoadObj(Asset("fantana.obj")));
        carMesh.emplace(LoadObj(Asset("masina.obj")));
        wheelStand.emplace(LoadObj(Asset("roata_suport.obj")));
        wheelMesh.emplace(LoadObj(Asset("roata.obj")));
        cabinMesh.emplace(LoadObj(Asset("cabina.obj")));
        dollBody.emplace(LoadObj(Asset("papusa_corp.obj")));
        dollArm.emplace(LoadObj(Asset("papusa_brat.obj")));
        dollLeg.emplace(LoadObj(Asset("papusa_picior.obj")));
        lotTile.emplace(geometry::Box(kLot, kTile, kLot));
        parkTile.emplace(geometry::Box(kParkHalf * 2.0f, kTile, kParkHalf * 2.0f));
        streetPlane.emplace(geometry::Grid(kPitch * 9.0f, kPitch * 9.0f, 1, 1));
        lawnPlane.emplace(geometry::Grid(600.0f, 600.0f, 8, 8));

        std::vector<glm::mat4> tiles;
        for (int j = 0; j < kBlocks; ++j) {
            for (int i = 0; i < kBlocks; ++i) {
                if (InPark(i, j)) continue;
                const glm::vec2 c = BlockCenter(i, j);
                tiles.push_back(glm::translate(glm::mat4(1.0f), {c.x, kTile * 0.5f, c.y}));
            }
        }
        lotInstances.Attach(*lotTile);
        lotInstances.Set(tiles);
        // TODO (cerinta 1): pe fiecare cvartal o casa (unul din cele trei tipuri, rotita cu fata spre strada)
        // sau o gradina (copaci, o banca); peretii si acoperisurile instantiate, cu culori pastel pe
        // instanta (InstanceBuffer::Set(matrici, culori) si Material::vertexColor). Felinare la colturile
        // cvartalelor.

        camera.farPlane = 900.0f;
        camera.nearPlane = 0.1f;
        rig.mode = CameraRig::Mode::Follow;
        rig.distance = 7.5f;
        rig.height = 3.0f;
        rig.cockpitOffset = {0.0f, 1.55f, -0.2f};
        rig.controller.moveSpeed = 25.0f;
        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard() && in.WasKeyPressed(GLFW_KEY_N)) hours = hours > 7.0f && hours < 19.0f ? 21.0f : 11.0f;

        // TODO (cerinta 2): personajul. W/S merge inainte / inapoi, A/D se intoarce, Shift alearga, Spatiu
        // sare (gravitatie); urca pe gazonul cvartalelor (0.25 m) si nu trece prin case, fantana si copaci.

        // TODO (cerinta 3): masinutele circula pe inelele de strazi (de exemplu cele la 44, 66 si 88 m de
        // centru; Spline inchisa, cu colturile rotunjite), pe banda din dreapta, si opresc in fata personajului.

        // TODO (cerinta 4): roata mare se invarte incet.

        rig.Update(in, dt, glm::rotate(glm::translate(glm::mat4(1.0f), dollPosition), dollYaw, kUp));
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = DayNight(hours, 0.0015f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        LightSet lights;
        // TODO (cerinta 5): noaptea, felinarele (lumini punctuale; cel mult kMaxPointLights, cele mai
        // apropiate de personaj) si globurile lor aprinse.
        frame->SetLights(lights);
        frame->Upload();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        lit.Draw(*lawnPlane, glm::translate(glm::mat4(1.0f), {0.0f, -0.02f, 0.0f}), Material{.texture = &grass, .uvScale = glm::vec2(75.0f), .specular = 0.0f});
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-1.0f, -2.0f);
        lit.Draw(*streetPlane, glm::mat4(1.0f), Material{.texture = &street, .uvScale = glm::vec2(9.0f), .specular = 0.1f});
        glDisable(GL_POLYGON_OFFSET_FILL);
        lit.DrawInstanced(*lotTile, lotInstances, Material{.texture = &grass, .uvScale = glm::vec2(kLot / 8.0f), .specular = 0.0f});
        lit.Draw(*parkTile, glm::translate(glm::mat4(1.0f), {0.0f, kTile * 0.5f, 0.0f}), Material{.texture = &grass, .uvScale = glm::vec2(kParkHalf / 4.0f), .specular = 0.0f});
        lit.Draw(*fountainMesh, glm::translate(glm::mat4(1.0f), {0.0f, kTile, 0.0f}), Material{.texture = &atlas});
        const glm::mat4 stand = glm::translate(glm::mat4(1.0f), {kWheelPosition.x, kTile, kWheelPosition.y});
        lit.Draw(*wheelStand, stand, Material{.texture = &atlas});
        // TODO (cerinta 4): roata (rotita in jurul axei Z, pe ax) si cele 8 cabine, agatate la capetele
        // spitelor si mereu verticale.

        // TODO (cerinta 2): bratele si picioarele, balansate in opozitie la mers (ierarhie: corp -> umar/sold).
        lit.Draw(*dollBody, glm::rotate(glm::translate(glm::mat4(1.0f), dollPosition), dollYaw, kUp), Material{.texture = &atlas, .specular = 0.2f});

        sky.Draw(env, t, 0.35f);
    }

    void OnGui() override
    {
        char line[120];
        std::snprintf(line, sizeof line, "camera: %s   ora %02d:%02d", rig.ModeName(), static_cast<int>(hours), static_cast<int>(std::fmod(hours, 1.0f) * 60.0f));
        Hud("Proiect 15 - Orasul pastel", {"C: camera   N: zi/noapte", line});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    gl::Texture2D atlas, grass, street;
    std::array<std::optional<Mesh>, 3> houseWalls, houseRoofs;
    std::optional<Mesh> treeMesh, benchMesh, lampMesh, fountainMesh, carMesh, wheelStand, wheelMesh, cabinMesh, dollBody, dollArm, dollLeg;
    std::optional<Mesh> lotTile, parkTile, streetPlane, lawnPlane;
    InstanceBuffer lotInstances;
    glm::vec3 dollPosition{0.0f, kTile, 18.0f};
    float dollYaw = 0.0f;
    float hours = 11.0f;
    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static PastelApp app;
    return app.Run();
}
