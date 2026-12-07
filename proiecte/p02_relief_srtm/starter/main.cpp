// Proiect 2 - Explorator de relief SRTM cu harta hipsometrica (cod de pornire)
//
// Relieful real Bucegi - Piatra Craiului - Brasov (SRTM, 40 x 40 km) este incarcat dintr-un PNG
// pe 16 biti si desenat cu un shader propriu (shaders/terrain.*), deocamdata intr-o singura culoare.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <cstdio>
#include <string>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kCell = 78.125f; // 40 km / 512 puncte

class ReliefApp : public Application {
public:
    ReliefApp() : Application({.title = "Proiect 2 - Explorator de relief SRTM"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        sky.Init(3);
        // TODO (cerinta 1): zona voastra. Decupati un tile SRTM .hgt cu tools/srtm_crop.py (vezi README)
        // si incarcati-l in locul acestui PNG; afisati in HUD numele zonei si altitudinile min / max.
        terrain = Heightfield::FromPng16(Asset("relief_bucegi.png"), kCell);
        terrainMesh.emplace(terrain.BuildMesh(1));
        terrainShader = LoadShader(paths::Lab("shaders/terrain.vert"), paths::Lab("shaders/terrain.frag"));

        camera = Camera({-2000.0f, 3500.0f, 9000.0f});
        camera.LookAt({0.0f, 1200.0f, 0.0f});
        camera.farPlane = 80000.0f;
        camera.nearPlane = 1.0f;
        controller.moveSpeed = 400.0f;
        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float dt) override
    {
        if (!GetInput().GuiWantsMouse()) controller.Update(GetInput(), dt);
        // TODO (cerinta 3): camera nu are voie sa intre sub relief. Folositi terrain.HeightAt(x, z)
        // (interpolare biliniara intre cele 4 puncte din jur) si pastrati camera la cativa metri deasupra.
        // Tasta F comuta modul "pe jos": camera la 1.7 m deasupra solului, viteza unui om.

        // TODO (cerinta 5): profilul de altitudine. Click stanga pe teren alege punctele A si B
        // (ScreenRay + terrain.Raycast); esantionati inaltimea pe segmentul AB si desenati-o cu
        // ImGui::PlotLines in OnGui.
    }

    void OnRender() override
    {
        const Environment env = DayNight(11.0f, 0.000012f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetLights({});
        frame->Upload();
        terrainShader.Use();
        // TODO (cerinta 2): trimiteti shaderului altitudinile minima si maxima (terrain.MinHeight(), MaxHeight()).
        // TODO (cerinta 4): echidistanta curbelor de nivel si exagerarea verticala, reglabile din ImGui.
        terrainMesh->Draw();
        sky.Draw(env, static_cast<float>(Time()), 0.3f);
    }

    void OnGui() override
    {
        char cam[96];
        const glm::vec3 p = camera.Position();
        std::snprintf(cam, sizeof cam, "Camera: %.0f m, solul la %.0f m", p.y, terrain.HeightAt(p.x, p.z));
        Hud("Proiect 2 - Explorator de relief SRTM", {"WASD/QE + click dreapta: zbor   Shift: repede", cam});
    }

    std::optional<FrameUniforms> frame;
    Sky sky;
    Heightfield terrain;
    std::optional<Mesh> terrainMesh;
    gl::Shader terrainShader;
    Camera camera;
    CameraController controller{camera};
};

} // namespace

int main()
{
    static ReliefApp app;
    return app.Run();
}
