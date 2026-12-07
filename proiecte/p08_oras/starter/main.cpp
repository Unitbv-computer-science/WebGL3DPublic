// Proiect 8 - Oras explorabil: centrul vechi al Brasovului (cod de pornire)
//
// Scena porneste deja: relieful SRTM (1.6 x 1.6 km in jurul Pietei Sfatului), amprentele celor ~1300
// de cladiri din OpenStreetMap (assets/cladiri.txt) si strazile (assets/strazi.txt), desenate deocamdata
// ca linii pe sol, camera libera si ciclul zi-noapte (N). Fisierele text sunt generate de make_assets.py
// din GeoJSON; coordonatele sunt deja in metri: x spre est, z spre sud, fata de centru.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.
//
// Date: (c) OpenStreetMap contributors, via Overture Maps (ODbL). Relief: SRTM (NASA).

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kCell = 1600.0f / 128.0f; // relief.png: 129 x 129 pixeli pe 1.6 km
constexpr double kCenterLat = 45.6425, kCenterLon = 25.589;
constexpr double kMetersPerDegLat = 111320.0;

glm::dvec2 LocalToGeo(float x, float z)
{
    return {kCenterLat - z / kMetersPerDegLat, kCenterLon + x / (kMetersPerDegLat * std::cos(glm::radians(kCenterLat)))};
}

// Fontul ImGui are doar caractere ASCII: literele romanesti devin litere simple.
std::string Ascii(const std::string& text)
{
    static const std::pair<const char*, const char*> table[] = {
        {"\xC4\x83", "a"}, {"\xC3\xA2", "a"}, {"\xC3\xAE", "i"}, {"\xC8\x99", "s"}, {"\xC5\x9F", "s"}, {"\xC8\x9B", "t"},
        {"\xC5\xA3", "t"}, {"\xC4\x82", "A"}, {"\xC3\x82", "A"}, {"\xC3\x8E", "I"}, {"\xC8\x98", "S"}, {"\xC8\x9A", "T"}};
    std::string out = text;
    for (const auto& [from, to] : table) {
        for (std::size_t pos = out.find(from); pos != std::string::npos; pos = out.find(from, pos)) out.replace(pos, std::strlen(from), to);
    }
    return out;
}

float SignedArea(const std::vector<glm::vec2>& p)
{
    float a = 0.0f;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const glm::vec2& u = p[i];
        const glm::vec2& v = p[(i + 1) % p.size()];
        a += u.x * v.y - v.x * u.y;
    }
    return 0.5f * a;
}

struct Building {
    std::string name, label, kind, roof; // label = numele fara diacritice
    float osmHeight = 0.0f;              // 0 = necunoscuta
    int levels = 0;                      // numarul de etaje din OSM (0 = necunoscut)
    std::vector<glm::vec2> outline;      // (x, z), orientat trigonometric (aria cu semn > 0)
    glm::vec2 center{0.0f};
    float area = 0.0f;
};

// O cladire pe linie: nume;inaltime;etaje;clasa;acoperis;x1 z1 x2 z2 ...
std::vector<Building> LoadBuildings(const std::string& path)
{
    std::vector<Building> list;
    std::istringstream file(paths::ReadTextFile(path));
    std::string line;
    while (std::getline(file, line)) {
        std::vector<std::string> f;
        std::stringstream ss(line);
        std::string part;
        while (std::getline(ss, part, ';')) f.push_back(part);
        if (f.size() < 6) continue;
        Building b;
        b.name = f[0];
        b.label = Ascii(f[0]);
        b.osmHeight = std::stof(f[1]);
        b.levels = std::stoi(f[2]);
        b.kind = f[3];
        b.roof = f[4];
        std::istringstream coords(f[5]);
        glm::vec2 p;
        while (coords >> p.x >> p.y) {
            if (b.outline.empty() || glm::distance(b.outline.back(), p) > 0.05f) b.outline.push_back(p);
        }
        if (b.outline.size() < 3) continue;
        b.area = SignedArea(b.outline);
        if (b.area < 0.0f) {
            std::reverse(b.outline.begin(), b.outline.end());
            b.area = -b.area;
        }
        for (const auto& q : b.outline) b.center += q;
        b.center /= static_cast<float>(b.outline.size());
        list.push_back(std::move(b));
    }
    return list;
}

struct Street {
    std::string kind, name; // kind: primary, tertiary, residential, service, pedestrian, footway...
    std::vector<glm::vec2> points;
};

// O strada pe linie: clasa;nume;x1 z1 x2 z2 ...
std::vector<Street> LoadStreets(const std::string& path)
{
    std::vector<Street> list;
    std::istringstream file(paths::ReadTextFile(path));
    std::string line;
    while (std::getline(file, line)) {
        const auto a = line.find(';');
        const auto b = line.find(';', a + 1);
        if (a == std::string::npos || b == std::string::npos) continue;
        Street s;
        s.kind = line.substr(0, a);
        s.name = line.substr(a + 1, b - a - 1);
        std::istringstream coords(line.substr(b + 1));
        glm::vec2 p;
        while (coords >> p.x >> p.y) s.points.push_back(p);
        if (s.points.size() >= 2) list.push_back(std::move(s));
    }
    return list;
}

class CityApp : public Application {
public:
    CityApp() : Application({.title = "Proiect 8 - Orasul vechi al Brasovului"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(1235, 512);
        facadeShader = LoadShader(paths::Lab("shaders/facade.vert"), paths::Lab("shaders/facade.frag"));
        facadeTexture = LoadTexture(Asset("fatada.png"));

        terrain = Heightfield::FromPng16(Asset("relief.png"), kCell);
        terrainMesh.emplace(terrain.BuildMesh(1));
        buildings = LoadBuildings(Asset("cladiri.txt"));
        streets = LoadStreets(Asset("strazi.txt"));

        // Amprentele si strazile ca linii pe sol (GL_LINES: perechi de indici).
        MeshData lines;
        auto addLine = [&](const std::vector<glm::vec2>& pts, bool closed, glm::vec4 color) {
            const std::size_t n = pts.size();
            for (std::size_t i = 0; i + (closed ? 0 : 1) < n; ++i) {
                for (const glm::vec2& p : {pts[i], pts[(i + 1) % n]}) {
                    Vertex v;
                    v.position = {p.x, terrain.HeightAt(p.x, p.y) + 0.5f, p.y};
                    v.color = color;
                    lines.indices.push_back(static_cast<std::uint32_t>(lines.vertices.size()));
                    lines.vertices.push_back(v);
                }
            }
        };
        for (const auto& b : buildings) addLine(b.outline, true, {1.0f, 0.85f, 0.4f, 1.0f});
        for (const auto& s : streets) addLine(s.points, false, {0.3f, 0.3f, 0.35f, 1.0f});
        outlines.emplace(lines, GL_LINES);

        // TODO (cerinta 1): extrudarea cladirilor intr-un singur mesh (peretii) + acoperisurile:
        //  - inaltimea: osmHeight, altfel levels * 3.2 m, altfel estimata (clasa, suprafata, aleator);
        //  - baza: cea mai joasa inaltime a reliefului sub conturul cladirii;
        //  - peretii: un dreptunghi pe latura, normala spre exterior, u = travee de 4 m, v = etaje de
        //    3.2 m, culoarea fatadei in aColor.rgb si un numar aleator al cladirii in aColor.a;
        //  - acoperisul: poligonul triangulat prin ear clipping (apoi, ca extindere, in panta).
        // TODO (cerinta 2): Biserica Neagra (numele incepe cu "Biserica Neagr"): in locul extrudarii,
        // modelul assets/biserica_neagra.obj (sau unul propriu, mai detaliat) asezat pe amprenta ei:
        // dreptunghiul orientat (axa principala a punctelor) da pozitia, rotatia si scalarea.
        // TODO (cerinta 4): felinare de-a lungul strazilor (assets/felinar.obj, instancing).
        // TODO (cerinta 5): strazile ca benzi pe relief, cu latimea dupa clasa, in loc de linii.

        camera.farPlane = 6000.0f;
        camera.nearPlane = 0.3f;
        camera.SetPosition({-190.0f, terrain.HeightAt(-190.0f, -150.0f) + 75.0f, -150.0f});
        camera.LookAt({10.0f, terrain.HeightAt(0, 120) + 5.0f, 120.0f});
        controller.moveSpeed = 60.0f;
        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard() && in.WasKeyPressed(GLFW_KEY_N)) hours = hours > 6.5f && hours < 18.5f ? 21.5f : 12.0f;
        if (!in.GuiWantsMouse()) controller.Update(in, dt);
        glm::vec3 p = camera.Position();
        p.y = std::max(p.y, terrain.HeightAt(p.x, p.z) + 2.0f);
        // TODO (cerinta 3): modul "pe jos" (F): camera la 1.75 m deasupra solului si coliziunea cu
        // peretii (punct in poligon; o grila de celule cu cladirile din fiecare, ca sa nu testam 1300 de
        // poligoane la fiecare cadru). Lovit un perete: alunecati de-a lungul lui (doar x sau doar z).
        camera.SetPosition(p);
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = DayNight(hours, 0.0004f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        LightSet lights;
        // TODO (cerinta 4): noaptea, cele mai apropiate 32 de felinare de camera sunt lumini punctuale.
        frame->SetLights(lights);
        frame->Upload();
        glClearColor(env.fogColor.r, env.fogColor.g, env.fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        lit.Draw(*terrainMesh, glm::mat4(1.0f), Material{.color = {0.5f, 0.52f, 0.42f, 1.0f}, .shininess = 8.0f, .specular = 0.05f});
        lit.Draw(*outlines, glm::mat4(1.0f), Material{.vertexColor = true, .unlit = true});
        // Peretii se deseneaza cu facadeShader (uFacade = 0, uWindowsLit = fractia ferestrelor aprinse).
        sky.Draw(env, t, 0.35f);
    }

    void OnGui() override
    {
        const glm::vec3 p = camera.Position();
        const glm::dvec2 g = LocalToGeo(p.x, p.z);
        char where[128], info[96];
        std::snprintf(where, sizeof where, "%.5f N  %.5f E   altitudine %.0f m", g.x, g.y, p.y);
        std::snprintf(info, sizeof info, "%zu cladiri, %zu strazi", buildings.size(), streets.size());
        // TODO (cerinta 5): ora si atributia datelor pe ecran:
        // "(c) OpenStreetMap contributors, via Overture Maps (ODbL)" (obligatorie la datele OSM).
        Hud("Proiect 8 - Orasul vechi al Brasovului", {"WASD/QE + click dreapta: deplasare   N: zi/noapte", where, info});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Heightfield terrain;
    gl::Shader facadeShader;
    gl::Texture2D facadeTexture;
    std::optional<Mesh> terrainMesh, outlines;
    std::vector<Building> buildings;
    std::vector<Street> streets;
    float hours = 16.5f;
    Camera camera;
    CameraController controller{camera};
};

} // namespace

int main()
{
    static CityApp app;
    return app.Run();
}
