// Laborator 9 - Lumina difuza si incarcarea modelelor OBJ
//
// Codul de baza afiseaza o cutie sau o sfera (din engine), care se roteste, colorata uniform.
// Camera se misca la fel ca in Lab 8. Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <optional>
#include <string>

namespace {

// TODO (cerinta 3): webgl3d::MeshData LoadObj(const std::string& path)
//                   v, vt, vn si fete f cu 3 sau mai multe colturi, in formatele
//                   "v", "v/vt", "v//vn" si "v/vt/vn"; poligoanele se impart in triunghiuri (fan).
// TODO (cerinta 4): varfuri comune (std::unordered_map) si normale calculate cand fisierul nu are vn.

constexpr const char* kModelNames[] = {"Cutie (engine)", "Sfera (engine)"};

} // namespace

class Lab09 : public webgl3d::Application {
public:
    Lab09() : Application({.title = "Lab 9 - Lumina difuza si modele OBJ"}) {}

private:
    void OnInit() override
    {
        shader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/lit.vert"), webgl3d::paths::Lab("shaders/lit.frag"));
        camera = webgl3d::Camera({0.0f, 1.5f, 4.0f});
        camera.LookAt({-1.0f, 0.0f, 0.0f}); // modelul apare in dreapta ferestrei ImGui
        LoadModel();
        glEnable(GL_DEPTH_TEST);
    }

    void LoadModel()
    {
        switch (model) {
        case 0: mesh.emplace(webgl3d::geometry::Box(1.5f, 1.5f, 1.5f)); break;
        default: mesh.emplace(webgl3d::geometry::Sphere(1.0f)); break;
        }
        // TODO (cerinta 3): modelele din resources/models: torus.obj, gem.obj, hill.obj.
    }

    void OnUpdate(float deltaTime) override
    {
        if (!GetInput().GuiWantsKeyboard()) {
            controller.Update(GetInput(), deltaTime);
        }
        if (rotate) {
            angle += deltaTime * 30.0f;
        }
    }

    void OnRender() override
    {
        webgl3d::Transform transform;
        transform.SetEulerDegrees({0.0f, angle, 0.0f});
        transform.scale = scale;
        const glm::mat4 model = transform.Matrix();

        shader.Use();
        shader.Set("uModel", model);
        shader.Set("uView", camera.ViewMatrix());
        shader.Set("uProjection", camera.ProjectionMatrix(AspectRatio()));
        shader.Set("uObjectColor", objectColor);
        // TODO (cerinta 1): uToLight, uLightColor, uAmbient.
        // TODO (cerinta 2): uNormalMatrix = webgl3d::Transform::NormalMatrix(model).
        mesh->Draw();
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 9", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        if (ImGui::Combo("Model", &model, kModelNames, IM_ARRAYSIZE(kModelNames))) {
            LoadModel();
        }
        ImGui::Text("%zu varfuri, %zu indici", mesh->VertexCount(), mesh->IndexCount());
        ImGui::Checkbox("Rotatie", &rotate);
        ImGui::SliderFloat3("Scalare", &scale.x, 0.2f, 2.0f);
        ImGui::ColorEdit3("Culoare", &objectColor.x);
        // TODO (cerinta 1): directia luminii (azimut, elevatie), culoarea luminii, ambient.
        // TODO (cerinta 2): ImGui::Checkbox "Matricea normalelor".
        // TODO (cerinta 4): ImGui::Checkbox "Varfuri comune".  TODO (cerinta 5): "Normale ca RGB".
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader shader;
    std::optional<webgl3d::Mesh> mesh; // se creeaza dupa contextul WebGL
    webgl3d::Camera camera;
    webgl3d::CameraController controller{camera};
    int model = 0;
    bool rotate = true;
    float angle = 0.0f;
    glm::vec3 scale{1.0f};
    glm::vec3 objectColor{0.9f, 0.6f, 0.3f};
};

int main()
{
    static Lab09 app;
    return app.Run();
}
