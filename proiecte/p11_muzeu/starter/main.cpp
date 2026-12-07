// Proiect 11 - Muzeu virtual de istorie naturala (cod de pornire)
//
// Scena porneste deja: cele trei sali (dinozaurii, pasarile, diorama), cu podea, pereti si usi, si
// exponatele (modelele din assets/) asezate deocamdata direct pe podea, luminate doar de plafoniere.
// Lista exponatelor (titlu, subtitlu, descriere) e in assets/exponate.txt; placutele sunt deja
// desenate in assets/placuta_<cheie>.png. Camera: WASD + click dreapta (zboara, trece prin pereti).
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kHalfWidth = 14.0f;
constexpr float kEye = 1.65f;
const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

struct Hall {
    const char* name;
    float z0, z1, height;
    float chime;
};
const Hall kHalls[] = {
    {"Sala dinozaurilor", -42.0f, -12.0f, 9.0f, 523.0f},
    {"Sala pasarilor", -12.0f, 12.0f, 6.0f, 659.0f},
    {"Sala dioramelor", 12.0f, 36.0f, 6.0f, 784.0f},
};
constexpr float kDoorHalf = 2.5f, kDoorHeight = 4.2f;
// Diorama: nisa din peretele de sud al salii 3, in spatele unui geam la z = 28.
constexpr float kDioramaFront = 28.0f, kDioramaBack = 35.8f, kDioramaHalf = 8.0f, kDioramaFloor = 0.8f;

struct Exhibit {
    std::string key, title, subtitle, text;
    glm::vec3 position{0.0f}; // baza exponatului
    float yaw = 0.0f;
    float scale = 1.0f;
    std::optional<Mesh> mesh;
    std::optional<gl::Texture2D> texture, plaque;
};

class MuseumApp : public Application {
public:
    MuseumApp() : Application({.title = "Proiect 11 - Muzeu virtual"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        floorTexture = LoadTexture(Asset("parchet.png"));
        wallTexture = LoadTexture(Asset("perete.png"));
        boneTexture = LoadTexture(Asset("os.png"));
        skyLayer = LoadTexture(Asset("diorama_cer.png"));
        cube.emplace(geometry::Box(1.0f, 1.0f, 1.0f));
        quad.emplace(geometry::Quad());
        BuildRooms();
        LoadExhibits();

        camera.nearPlane = 0.05f;
        camera.farPlane = 200.0f;
        camera.fovDegrees = 65.0f;
        camera.SetPosition({1.0f, kEye, -13.5f});
        camera.LookAt({-3.0f, 2.0f, -30.0f});
        controller.moveSpeed = 4.0f;
        glEnable(GL_DEPTH_TEST);
    }

    // ---------------------------------------------------------------------------------------------
    // Cladirea (gata): podea, tavan, pereti cu usi intre sali, nisa dioramei

    void Box(MeshData& md, glm::vec3 c, glm::vec3 size, float uvMeters = 4.0f)
    {
        MeshData b = geometry::Box(size.x, size.y, size.z);
        for (auto& v : b.vertices) {
            // coordonate de textura in metri: peretii au textura repetata la 'uvMeters' pe verticala
            const glm::vec3 p = v.position + c;
            const glm::vec3 n = glm::abs(v.normal);
            const float u = n.x > 0.5f ? p.z : p.x;
            v.texCoords = n.y > 0.5f ? glm::vec2(p.x, p.z) / uvMeters : glm::vec2(u, p.y) / uvMeters;
            v.position = p;
        }
        shapes::Append(md, b);
    }

    void BuildRooms()
    {
        MeshData floor, walls, ceiling;
        const float zMin = kHalls[0].z0, zMax = kHalls[2].z1;
        Box(floor, {0.0f, -0.05f, 0.5f * (zMin + zMax)}, {2.0f * kHalfWidth, 0.1f, zMax - zMin});
        for (const auto& h : kHalls) {
            const float zc = 0.5f * (h.z0 + h.z1), len = h.z1 - h.z0;
            Box(ceiling, {0.0f, h.height + 0.1f, zc}, {2.0f * kHalfWidth, 0.2f, len});
            for (float s : {-1.0f, 1.0f}) Box(walls, {s * (kHalfWidth + 0.15f), h.height * 0.5f, zc}, {0.3f, h.height, len});
        }
        // Peretii de capat si cei dintre sali (cu usa la mijloc si buiandrug deasupra).
        for (int i = 0; i <= 3; ++i) {
            const float z = i == 0 ? kHalls[0].z0 : (i == 3 ? kHalls[2].z1 : kHalls[i].z0);
            const float h = i == 0 ? kHalls[0].height : (i == 3 ? kHalls[2].height : std::max(kHalls[i - 1].height, kHalls[i].height));
            const bool door = i == 1 || i == 2;
            if (!door) {
                Box(walls, {0.0f, h * 0.5f, z + (i == 0 ? -0.15f : 0.15f)}, {2.0f * kHalfWidth + 0.6f, h, 0.3f});
                continue;
            }
            const float side = kHalfWidth - kDoorHalf;
            for (float s : {-1.0f, 1.0f}) Box(walls, {s * (kDoorHalf + side * 0.5f), h * 0.5f, z}, {side, h, 0.3f});
            Box(walls, {0.0f, kDoorHeight + (h - kDoorHeight) * 0.5f, z}, {2.0f * kDoorHalf, h - kDoorHeight, 0.3f});
        }
        // Nisa dioramei: peretii laterali, podeaua inaltata, tavanul nisei si parapetul sub geam.
        for (float s : {-1.0f, 1.0f}) Box(walls, {s * (kDioramaHalf + 0.15f), 3.0f, 0.5f * (kDioramaFront + kDioramaBack)}, {0.3f, 6.0f, kDioramaBack - kDioramaFront});
        Box(walls, {0.0f, kDioramaFloor * 0.5f, kDioramaFront + 0.1f}, {2.0f * kDioramaHalf, kDioramaFloor, 0.2f});
        Box(walls, {0.0f, 5.6f, kDioramaFront + 0.1f}, {2.0f * kDioramaHalf + 0.6f, 0.8f, 0.2f});
        Box(walls, {-(kDioramaHalf + kHalfWidth) * 0.5f - 0.15f, 3.0f, kDioramaFront}, {kHalfWidth - kDioramaHalf, 6.0f, 0.3f});
        Box(walls, {(kDioramaHalf + kHalfWidth) * 0.5f + 0.15f, 3.0f, kDioramaFront}, {kHalfWidth - kDioramaHalf, 6.0f, 0.3f});
        floorMesh.emplace(floor);
        wallMesh.emplace(walls);
        ceilingMesh.emplace(ceiling);
        MeshData sand;
        Box(sand, {0.0f, kDioramaFloor * 0.5f, 0.5f * (kDioramaFront + kDioramaBack)}, {2.0f * kDioramaHalf, kDioramaFloor, kDioramaBack - kDioramaFront});
        sandMesh.emplace(sand);
    }

    // ---------------------------------------------------------------------------------------------

    void LoadExhibits()
    {
        std::ifstream file(Asset("exponate.txt"));
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            std::stringstream ss(line);
            Exhibit e;
            std::getline(ss, e.key, '|');
            std::getline(ss, e.title, '|');
            std::getline(ss, e.subtitle, '|');
            std::getline(ss, e.text, '|');
            exhibits.push_back(std::move(e));
        }
        // TODO (cerinta 1): asezarea exponatelor. Scheletele pe podiumuri joase in sala dinozaurilor,
        // pterozaurul atarnat de tavan, amonitul pe un soclu; pasarile pe socluri, in vitrine de sticla
        // (transparenta: desenate ultimele, cu blending si fara scriere in adancime); in diorama, pe
        // podeaua inaltata, animalele in fata fundalului pictat. Deocamdata stau toate pe podea, in sir.
        float z = -38.0f;
        for (auto& e : exhibits) {
            e.position = {e.key == "crocodil" ? 0.0f : -4.0f, 0.0f, z};
            z += 6.0f;
            if (e.key == "crocodil") continue; // crocodilul se construieste din cod (extinderea cu skinning)
            e.mesh.emplace(LoadObj(Asset(e.key + ".obj")));
            if (std::ifstream(Asset(e.key + ".png"))) e.texture = LoadTexture(Asset(e.key + ".png"));
            e.plaque = LoadTexture(Asset("placuta_" + e.key + ".png"));
        }
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        // TODO (cerinta 4): mersul pe jos la inaltimea ochilor (~1.65 m), cu coliziune: nu prin pereti
        // (intre sali doar prin usi), nu prin podiumuri si vitrine; alunecare de-a lungul peretelui.
        controller.Update(GetInput(), dt);
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        Environment env;
        env.sunDirection = glm::normalize(glm::vec3(0.2f, 1.0f, 0.3f));
        env.sunColor = glm::vec3(0.22f);
        env.ambient = glm::vec3(0.3f, 0.29f, 0.27f);
        env.fogDensity = 0.0f;
        LightSet lights;
        for (const auto& h : kHalls) {
            for (float f : {0.3f, 0.7f}) lights.points.push_back({{0.0f, h.height - 0.4f, glm::mix(h.z0, h.z1, f)}, 14.0f, {1.0f, 0.95f, 0.85f}, 0.8f});
        }
        // TODO (cerinta 2): un spot pentru fiecare exponat (de sus, din fata, cu conul potrivit marimii
        // lui). In UBO incap doar kMaxSpotLights = 8: alegeti in fiecare cadru cele mai apropiate de
        // vizitator (cele din sala lui au prioritate).
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights(lights);
        frame->Upload();
        gl::Framebuffer::BindDefault(Width(), Height());
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        lit.Draw(*floorMesh, glm::mat4(1.0f), Material{.texture = &floorTexture, .uvScale = {2.0f, 2.0f}, .shininess = 40.0f, .specular = 0.3f, .fog = false});
        lit.Draw(*wallMesh, glm::mat4(1.0f), Material{.texture = &wallTexture, .specular = 0.05f, .fog = false});
        lit.Draw(*ceilingMesh, glm::mat4(1.0f), Material{.color = {0.85f, 0.84f, 0.8f, 1.0f}, .specular = 0.0f, .fog = false});
        lit.Draw(*sandMesh, glm::mat4(1.0f), Material{.color = {0.78f, 0.66f, 0.42f, 1.0f}, .specular = 0.02f, .fog = false});
        for (const auto& e : exhibits) {
            if (!e.mesh) continue;
            const glm::mat4 m = glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), e.position), e.yaw, {0, 1, 0}), glm::vec3(e.scale));
            lit.Draw(*e.mesh, m, Material{.texture = e.texture ? &*e.texture : &boneTexture, .shininess = 24.0f, .specular = 0.2f, .fog = false});
            // TODO (cerinta 3): placuta fiecarui exponat (e.plaque), pe un stalp mic, inclinata spre vizitator.
        }
        // Fundalul dioramei, deocamdata doar cerul, plat (extinderea: paralaxa cu trei straturi).
        const glm::mat4 backdrop = glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), {0.0f, kDioramaFloor + 2.5f, kDioramaBack - 0.05f}), glm::pi<float>(), {0, 1, 0}),
                                              {kDioramaHalf, 2.5f, 1.0f});
        lit.Draw(*quad, backdrop, Material{.texture = &skyLayer, .unlit = true, .fog = false});
    }

    void OnGui() override
    {
        // TODO (cerinta 5): HUD-ul: sala in care e vizitatorul si exponatul cel mai apropiat (titlul si
        // subtitlul); fontul ImGui nu are diacritice, deci textul se transcrie fara ele.
        Hud("Proiect 11 - Muzeu virtual", {"WASD/QE + click dreapta: camera (libera, deocamdata)"});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    gl::Texture2D floorTexture, wallTexture, boneTexture, skyLayer;
    std::optional<Mesh> floorMesh, wallMesh, ceilingMesh, sandMesh, cube, quad;
    std::vector<Exhibit> exhibits;
    Camera camera;
    CameraController controller{camera};
};

} // namespace

int main()
{
    static MuseumApp app;
    return app.Run();
}
