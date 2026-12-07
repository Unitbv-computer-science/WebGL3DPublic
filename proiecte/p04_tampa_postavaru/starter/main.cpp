// Proiect 4 - Tampa si Postavaru in 3D, cu imagine satelitara (cod de pornire)
//
// Scena porneste deja: relieful SRTM (12 x 12 km) din jurul Brasovului, desenat cu shaderul propriu
// (shaders/terrain.*) intr-o singura culoare, cerul cu ciclu zi-noapte si camera libera.
// In assets/ sunt imaginea satelitara, traseele GPX, literele BRASOV si piesele telegondolei.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kCell = 12000.0f / 512.0f; // 12 km / 512 celule (vezi make_assets.py)
constexpr double kCenterLat = 45.605, kCenterLon = 25.585;

// Coordonate geografice -> metri in scena (x spre est, z spre sud). Aceeasi grila ca srtm_crop.py.
glm::vec2 GeoToLocal(double lat, double lon)
{
    const double mLat = 111320.0, mLon = 111320.0 * std::cos(glm::radians(kCenterLat));
    return {static_cast<float>((lon - kCenterLon) * mLon), static_cast<float>(-(lat - kCenterLat) * mLat)};
}

class TampaApp : public Application {
public:
    TampaApp() : Application({.title = "Proiect 4 - Tampa si Postavaru"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(4);

        terrain = Heightfield::FromPng16(Asset("relief.png"), kCell);
        terrainMesh.emplace(terrain.BuildMesh(1));
        terrainShader = LoadShader(paths::Lab("shaders/terrain.vert"), paths::Lab("shaders/terrain.frag"));
        terrainShader.Use();
        terrainShader.Set("uOrtho", 0);
        // TODO (cerinta 1): incarcati assets/ortofoto.jpg cu mipmap-uri (LoadTexture) si legati-o la
        // unitatea 0 inainte de desenarea terenului. Marginile: GL_CLAMP_TO_EDGE.

        // TODO (cerinta 3): cititi traseele assets/traseu_*.gpx (punctele <trkpt lat=".." lon="..">),
        // transformati-le cu GeoToLocal, indesiti-le la ~10 m, asezati-le pe teren si construiti
        // o banda (mesh) de cativa metri latime. Calculati lungimea si diferenta de nivel urcata.

        // TODO (cerinta 4): literele BRASOV (assets/litere.obj) pe versantul Tampei dinspre centrul
        // vechi (varful: 45.6353 N, 25.5967 E; Piata Sfatului: 45.6425 N, 25.5888 E), cu fata spre oras.

        camera = Camera({2600.0f, 1350.0f, -5600.0f}); // deasupra orasului, spre sud
        camera.LookAt({200.0f, 750.0f, -1500.0f});
        camera.farPlane = 40000.0f;
        camera.nearPlane = 1.0f;
        controller.moveSpeed = 250.0f;
        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float dt) override
    {
        const Input& in = GetInput();
        if (!in.GuiWantsMouse()) controller.Update(in, dt);
        // TODO (cerinta 2): camera nu intra in relief si nu iese din zona; tasta F = modul pe jos
        // (camera la 1.8 m deasupra solului, viteza unui om).
        hours = std::fmod(hours + dt * timeSpeed / 3600.0f, 24.0f);
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = DayNight(hours, 0.00003f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        LightSet lights;
        // TODO (cerinta 4): noaptea literele sunt luminate (lumini punctuale in fata lor + Material::emissive).
        frame->SetLights(lights);
        frame->Upload();

        terrainShader.Use();
        terrainMesh->Draw();
        sky.Draw(env, t, cloudCover);
    }

    void OnGui() override
    {
        const glm::vec3 p = camera.Position();
        char where[96];
        std::snprintf(where, sizeof where, "Camera: %.0f m (sol %.0f m)", p.y, terrain.HeightAt(p.x, p.z));
        // TODO (cerinta 5): coordonatele geografice ale camerei in HUD si etichete pentru varfuri
        // (Tampa, Postavaru, Poiana Brasov...), proiectate pe ecran cu matricile camerei.
        Hud("Proiect 4 - Tampa si Postavaru", {"WASD/QE + click dreapta: deplasare", where});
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
    std::optional<Mesh> terrainMesh;
    gl::Shader terrainShader;
    Camera camera;
    CameraController controller{camera};
    float hours = 12.0f, timeSpeed = 20.0f, cloudCover = 0.35f;
};

} // namespace

int main()
{
    static TampaApp app;
    return app.Run();
}
