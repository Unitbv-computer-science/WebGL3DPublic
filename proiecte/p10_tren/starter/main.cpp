// Proiect 10 - Trenul pe Valea Prahovei, cu pupitrul mecanicului (cod de pornire)
//
// Scena porneste deja: relieful SRTM al Vaii Prahovei (14 x 22.5 km) cu imaginea Sentinel-2, traseul
// liniei CF 300 intre Sinaia si Predeal (puncte din OpenStreetMap, marcate cu cutii rosii), garile
// (panourile cu numele) si trenul (locomotiva + 4 vagoane), deocamdata in linie dreapta, la Sinaia.
// Camera: C schimba intre libera (WASD/QE, click dreapta + mouse), din spatele trenului si din cabina.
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

constexpr float kCell = 14062.5f / 360.0f; // relief.png: 361 x 577 pixeli pe 14 x 22.5 km
constexpr float kLocoLength = 19.8f, kCarLength = 26.4f, kGap = 0.6f;
constexpr float kLocoBogie = 6.2f, kCarBogie = 9.5f; // distanta de la centru la fiecare boghiu
constexpr int kCars = 4;
const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

// Liniile unui fisier text, fara comentariile care incep cu '#'.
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

struct Station {
    std::string name;
    glm::vec2 position{0.0f}; // pozitia aproximativa a garii (x, z); se lipeste de linie
    float s = 0.0f;           // pozitia pe linie, in metri de la capatul de sud
    std::optional<gl::Texture2D> board;
};

class TrainApp : public Application {
public:
    TrainApp() : Application({.title = "Proiect 10 - Trenul pe Valea Prahovei"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(300, 256);

        terrain = Heightfield::FromPng16(Asset("relief.png"), kCell);
        terrainShader = LoadShader(paths::Lab("shaders/terrain.vert"), paths::Lab("shaders/terrain.frag"));
        BindUniformBlock(terrainShader, "Frame", kFrameBinding);
        terrainShader.Use();
        terrainShader.Set("uOrtho", 0);
        terrainShader.Set("uDetail", 1);
        ortho = LoadTexture(Asset("ortofoto.jpg"), true);
        ortho.Bind(0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        const PerlinNoise noise(10);
        detail = MakeTexture(256, 256, [&](float u, float v) {
            const float n = static_cast<float>(noise.Fbm(u * 16.0, v * 16.0, 4, 0.5)) * 0.5f + 0.5f;
            return glm::vec4(glm::vec3(n), 1.0f);
        });
        locoTexture = LoadTexture(Asset("locomotiva.png"));
        carTexture = LoadTexture(Asset("vagon.png"));
        decorTexture = LoadTexture(Asset("decor.png"));
        locoMesh.emplace(LoadObj(Asset("locomotiva.obj")));
        carMesh.emplace(LoadObj(Asset("vagon.obj")));
        stationMesh.emplace(LoadObj(Asset("gara.obj")));
        quad.emplace(geometry::Quad());
        marker.emplace(geometry::Box(2.0f, 2.0f, 2.0f));

        // Traseul: puncte (x, z) la ~40 m, de la Sinaia (sud) spre Predeal (nord).
        for (const auto& line : ReadLines(Asset("traseu.txt"))) {
            std::istringstream ss(line);
            glm::vec2 p;
            ss >> p.x >> p.y;
            plan.push_back(p);
        }
        for (const auto& line : ReadLines(Asset("gari.txt"))) {
            std::istringstream ss(line);
            Station st;
            ss >> st.name >> st.position.x >> st.position.y;
            std::string file = st.name;
            for (auto& c : file) c = static_cast<char>(std::tolower(c));
            st.board = LoadTexture(Asset("panou_" + file + ".png"));
            stations.push_back(std::move(st));
        }
        BuildTrack();
        terrainMesh.emplace(terrain.BuildMesh(1));

        std::vector<glm::mat4> markers;
        for (const auto& p : plan) markers.push_back(glm::translate(glm::mat4(1.0f), {p.x, terrain.HeightAt(p.x, p.y) + 1.5f, p.y}));
        markerInstances.Attach(*marker);
        markerInstances.Set(markers);

        PlaceTrain();
        camera.farPlane = 30000.0f;
        camera.nearPlane = 0.3f;
        rig.mode = CameraRig::Mode::Follow;
        rig.distance = 60.0f;
        rig.height = 14.0f;
        rig.controller.moveSpeed = 150.0f;
        rig.cockpitOffset = {-0.65f, 3.4f, -8.0f};
        rig.ground = [this](float x, float z) { return terrain.HeightAt(x, z); };
        glEnable(GL_DEPTH_TEST);
    }

    // TODO (cerinta 1): linia ferata.
    //  - o curba Spline prin punctele din 'plan', cu y = inaltimea sinei; inaltimea nu e direct terenul
    //    (relieful SRTM are "zgomot" de cativa metri), ci terenul esantionat la fiecare ~10 m si netezit
    //    (medie alunecatoare pe cateva sute de metri), ca panta sa fie lina;
    //  - terasamentul: terenul din jurul liniei (pana la ~20 m) adus la inaltimea platformei de sub sina,
    //    cu trecere lina mai departe (Heightfield::At), INAINTE de terrain.BuildMesh;
    //  - prisma de piatra cu traverse (assets/traverse.png, Spline::BuildRibbon sau o extrudare a unui
    //    profil) si cele doua sine (ecartament 1435 mm), plus taluzurile;
    //  - pentru fiecare gara, s = pozitia pe linie cea mai apropiata de station.position.
    void BuildTrack()
    {
    }

    // TODO (cerinta 2): trenul pe curba. Fiecare vehicul are doua boghiuri (la +-kLocoBogie sau
    // +-kCarBogie de centru) care stau pe sina: pozitia vehiculului e mijlocul dintre ele, directia e de
    // la boghiul din spate la cel din fata. Vagoanele sunt in spatele locomotivei, cu kGap intre ele.
    // Deocamdata trenul sta in linie dreapta, langa gara Sinaia (primul punct al traseului aproape de ea).
    void PlaceTrain()
    {
        std::size_t k = 0;
        for (std::size_t i = 0; i + 1 < plan.size(); ++i) {
            if (glm::distance(plan[i], stations[0].position) < glm::distance(plan[k], stations[0].position)) k = i;
        }
        const glm::vec2 a = plan[k + 1], b = plan[k + 2];
        const glm::vec2 dir = glm::normalize(b - a);
        const float yaw = std::atan2(-dir.x, -dir.y);
        auto matrixAt = [&](float back) {
            const glm::vec2 p = a - dir * back;
            const glm::mat4 m = glm::translate(glm::mat4(1.0f), {p.x, terrain.HeightAt(p.x, p.y) + 1.0f, p.y});
            return glm::rotate(m, yaw, kUp);
        };
        train.clear();
        train.push_back(matrixAt(0.0f));
        float back = kLocoLength * 0.5f + kGap + kCarLength * 0.5f;
        for (int i = 0; i < kCars; ++i, back += kCarLength + kGap) train.push_back(matrixAt(back));
    }

    // TODO (cerinta 3): conducerea. W/S schimba treapta controlerului (0..5), Space/X frana (0..4).
    // Acceleratia = tractiunea (scade cu viteza) - frana - g * panta - rezistenta la inaintare; viteza
    // nu scade sub 0. Trenul opreste in gari (pilot automat: franeaza la timp ca sa opreasca pe peron).
    void UpdateTrain(float dt)
    {
        (void)dt;
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_N)) hours = hours > 6.5f && hours < 17.5f ? 20.5f : 13.0f;
        }
        UpdateTrain(dt);
        // TODO (cerinta 4): camerele. 1 = exterior (urmarire / orbita), 2 = cabina mecanicului (fara
        // caroseria locomotivei, cu pupitrul), 3 = un loc in vagon langa geam (interiorul vagonului),
        // 4 = libera; in cabina si in vagon privirea se roteste cu mouse-ul.
        rig.Update(in, dt, train[0]);
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = DayNight(hours, 0.00007f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights({});
        frame->Upload();
        gl::Framebuffer::BindDefault(Width(), Height());
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        terrainShader.Use();
        ortho.Bind(0);
        detail.Bind(1);
        terrainMesh->Draw();
        lit.DrawInstanced(*marker, markerInstances, Material{.color = {0.9f, 0.15f, 0.1f, 1.0f}, .emissive = {0.3f, 0.0f, 0.0f}});

        // TODO (cerinta 5): garile: peronul langa linie, cladirea (gara.obj, cu fata spre linie), panourile
        // cu numele (cate doua, pe peron, citibile din tren) si ceasul garii cu ora simularii.
        for (const auto& st : stations) {
            const glm::vec3 p(st.position.x, terrain.HeightAt(st.position.x, st.position.y), st.position.y);
            lit.Draw(*stationMesh, glm::translate(glm::mat4(1.0f), p), Material{.texture = &decorTexture});
            lit.Draw(*quad, glm::scale(glm::translate(glm::mat4(1.0f), p + glm::vec3(0.0f, 14.0f, 0.0f)), {8.0f, 1.5f, 1.0f}), Material{.texture = &*st.board, .unlit = true});
        }

        for (std::size_t i = 0; i < train.size(); ++i) {
            if (i == 0) lit.Draw(*locoMesh, train[i], Material{.texture = &locoTexture, .shininess = 48.0f, .specular = 0.45f});
            else lit.Draw(*carMesh, train[i], Material{.texture = &carTexture, .shininess = 40.0f, .specular = 0.35f});
        }
        sky.Draw(env, t, 0.35f);
    }

    void OnGui() override
    {
        char line[96];
        std::snprintf(line, sizeof line, "Ora %02d:%02d   camera: %s", static_cast<int>(hours), static_cast<int>(std::fmod(hours, 1.0f) * 60.0f), rig.ModeName());
        // TODO (cerinta 5): HUD-ul mecanicului: viteza (km/h), treapta si frana, altitudinea, panta (%),
        // urmatoarea gara si distanta pana la ea.
        Hud("Proiect 10 - Trenul pe Valea Prahovei", {"C: camera (libera / din spate / cabina)   N: zi/noapte", line,
                                                     "Date: (c) OpenStreetMap contributors (Overture Maps), SRTM, Copernicus Sentinel 2022"});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Heightfield terrain;
    std::vector<glm::vec2> plan;
    std::vector<Station> stations;
    std::vector<glm::mat4> train; // matricile vehiculelor: [0] = locomotiva
    gl::Shader terrainShader;
    gl::Texture2D ortho, detail, locoTexture, carTexture, decorTexture;
    std::optional<Mesh> terrainMesh, locoMesh, carMesh, stationMesh, quad, marker;
    InstanceBuffer markerInstances;
    float hours = 15.5f;
    Camera camera;
    CameraRig rig{camera};
};

} // namespace

int main()
{
    static TrainApp app;
    return app.Run();
}
