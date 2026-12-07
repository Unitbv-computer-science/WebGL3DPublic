// Proiect 13 - Drumul Bran - Fundata: relief SRTM si vreme (cod de pornire)
//
// Scena porneste deja: relieful SRTM al culoarului Rucar - Bran (20 x 17.5 km) cu imaginea satelitara
// Sentinel-2, cerul, traseul DN73 (assets/traseu.txt) aratat deocamdata prin stalpi rosii la 50 m, masina
// asezata la Rucar si castelul Bran (asezat deocamdata langa masina). Camera: C schimba modul (din spate,
// din cabina, libera). Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kCell = 20000.0f / 512.0f; // relief.png: 513 x 449 pixeli pe 20 x 17.5 km
const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

std::vector<std::string> ReadLines(const std::string& path)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Nu pot deschide " + path);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line[0] != '#') lines.push_back(line);
    }
    return lines;
}

} // namespace

class BranApp : public Application {
public:
    BranApp() : Application({.title = "Proiect 13 - Drumul Bran - Fundata"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(13, 256);

        terrain = Heightfield::FromPng16(Asset("relief.png"), kCell);
        terrainMesh.emplace(terrain.BuildMesh(1));
        terrainShader = LoadShader(paths::Lab("shaders/terrain.vert"), paths::Lab("shaders/terrain.frag"));
        BindUniformBlock(terrainShader, "Frame", kFrameBinding);
        ortho = LoadTexture(Asset("ortofoto.jpg"), true);
        ortho.Bind(0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        // Traseul DN73: puncte (x, z) la ~10 m, de la Rucar la Bran.
        for (const auto& line : ReadLines(Asset("traseu.txt"))) {
            std::istringstream ss(line);
            glm::vec3 p(0.0f);
            ss >> p.x >> p.z;
            p.y = terrain.HeightAt(p.x, p.z);
            route.push_back(p);
        }
        // TODO (cerinta 1): soseaua. O Spline prin punctele traseului, cu inaltimea netezita (relieful SRTM
        // are trepte de 39 m), o banda de 7 m extrudata de-a lungul ei (asfalt.png: 7 m latime, 12 m lungime)
        // si terenul "sapat": varfurile din apropiere coboara/urca spre nivelul soselei.
        markerMesh.emplace(geometry::Box(1.0f, 1.0f, 1.0f));
        markers.Attach(*markerMesh);
        std::vector<glm::mat4> poles;
        for (std::size_t i = 0; i < route.size(); i += 5) poles.push_back(glm::scale(glm::translate(glm::mat4(1.0f), route[i] + kUp * 2.0f), {0.4f, 4.0f, 0.4f}));
        markers.Set(poles);

        // Localitatile (nume|x|z, UTF-8) si castelul (linia #castel|x|z).
        std::ifstream file(Asset("localitati.txt"));
        std::string line;
        while (std::getline(file, line)) {
            std::istringstream ss(line.rfind("#castel|", 0) == 0 ? line.substr(1) : line);
            std::string name, xs, zs;
            std::getline(ss, name, '|');
            std::getline(ss, xs, '|');
            std::getline(ss, zs, '|');
            if (name.empty() || name[0] == '#' || zs.empty()) continue;
            if (name == "castel") castlePosition = {std::stof(xs), 0.0f, std::stof(zs)};
            else places.push_back({name, {std::stof(xs), std::stof(zs)}});
        }
        // TODO (cerinta 2): castelul pe stanca lui (castlePosition, pe teren) si panourile localitatilor
        // (panou_<nume fara diacritice, cu _>.png) la intrarea in fiecare localitate, langa sosea.

        castleTexture = LoadTexture(Asset("castel.png"));
        carTexture = LoadTexture(Asset("masina.png"));
        castleMesh.emplace(LoadObj(Asset("castel.obj")));
        carMesh.emplace(LoadObj(Asset("masina.obj")));
        wheelMesh.emplace(LoadObj(Asset("roata.obj")));

        // Masina la Rucar, cu fata spre urmatorul punct al traseului.
        const glm::vec3 a = route[0], b = route[3];
        carPosition = a;
        carYaw = std::atan2(-(b.x - a.x), -(b.z - a.z));

        camera.farPlane = 30000.0f;
        camera.nearPlane = 0.3f;
        rig.mode = CameraRig::Mode::Follow;
        rig.distance = 10.0f;
        rig.height = 3.2f;
        rig.cockpitOffset = {-0.35f, 1.15f, 0.2f};
        rig.controller.moveSpeed = 120.0f;
        rig.ground = [this](float x, float z) { return terrain.HeightAt(x, z); };
        glEnable(GL_DEPTH_TEST);
    }

    glm::mat4 CarMatrix() const
    {
        return glm::rotate(glm::translate(glm::mat4(1.0f), carPosition), carYaw, kUp);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        // TODO (cerinta 3): masina. W/S accelereaza si franeaza (si inapoi), A/D bracheaza rotile din fata;
        // virajul dupa ampatament (2.6 m): yaw += viteza * tan(bracaj) / ampatament * dt. Inaltimea si
        // inclinarea (tangaj, ruliu) dupa punctele de contact ale celor patru roti (soseaua sau terenul);
        // rotile se invart dupa viteza (raza 0.33 m).
        // TODO (cerinta 4): coliziunea cu terenul: in afara soselei masina nu urca pante prea mari si nu
        // iese din harta; camera nu intra in teren (rig.ground).
        rig.Update(in, dt, CarMatrix());
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = DayNight(10.0f, 0.00004f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights({});
        frame->Upload();
        gl::Framebuffer::BindDefault(Width(), Height());
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        terrainShader.Use();
        terrainShader.Set("uOrtho", 0);
        terrainShader.Set("uInverseSize", glm::vec2(1.0f / terrain.SizeX(), 1.0f / terrain.SizeZ()));
        ortho.Bind(0);
        terrainMesh->Draw();
        lit.DrawInstanced(*markerMesh, markers, Material{.color = {0.9f, 0.1f, 0.1f, 1.0f}, .emissive = glm::vec3(0.2f, 0.0f, 0.0f)});

        // Castelul, deocamdata langa masina (cerinta 2: la locul lui).
        lit.Draw(*castleMesh, glm::translate(glm::mat4(1.0f), carPosition + glm::vec3(60.0f, 0.0f, 0.0f)), Material{.texture = &castleTexture, .specular = 0.1f});
        lit.Draw(*carMesh, CarMatrix(), Material{.texture = &carTexture, .shininess = 64.0f, .specular = 0.6f});
        for (int i = 0; i < 4; ++i) {
            const float side = i % 2 ? 1.0f : -1.0f, along = i < 2 ? -1.3f : 1.3f;
            lit.Draw(*wheelMesh, glm::translate(CarMatrix(), {side * 0.79f, 0.33f, along}), Material{.texture = &carTexture, .specular = 0.1f});
        }
        sky.Draw(env, t, 0.4f);
    }

    void OnGui() override
    {
        // TODO (cerinta 5): viteza (km/h), altitudinea, kilometrul pe DN73 si distanta pana la Bran,
        // localitatea; fontul ImGui nu are diacritice.
        Hud("Proiect 13 - Drumul Bran - Fundata",
            {"C: camera (din spate / cabina / libera)", "Date: (c) OpenStreetMap contributors (Overture Maps), SRTM, Copernicus Sentinel 2022"});
    }

    struct Place {
        std::string name;
        glm::vec2 position;
    };

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Heightfield terrain;
    gl::Shader terrainShader;
    gl::Texture2D ortho, castleTexture, carTexture;
    std::optional<Mesh> terrainMesh, markerMesh, castleMesh, carMesh, wheelMesh;
    InstanceBuffer markers;
    std::vector<glm::vec3> route;
    std::vector<Place> places;
    glm::vec3 castlePosition{0.0f};
    glm::vec3 carPosition{0.0f};
    float carYaw = 0.0f;
    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static BranApp app;
    return app.Run();
}
