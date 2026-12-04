// Laborator 8 - Camera, proiectie si transparenta
//
// Codul de baza deseneaza o scena 3D (podea, cutii, panouri de sticla) vazuta de o camera fixa.
// Panourile au alpha 0.4, dar fara blending apar opace. Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <algorithm>
#include <optional>
#include <vector>

namespace {

struct Object {
    webgl3d::Transform transform;
    glm::vec4 color;
};

// Scena: podea, cutii opace pe o grila, un "afis" lipit de podea si panouri de sticla colorata.
void BuildScene(std::vector<Object>& opaque, std::vector<Object>& transparent, Object& decal)
{
    Object floor;
    floor.transform.scale = {30.0f, 1.0f, 30.0f};
    floor.color = {0.45f, 0.45f, 0.5f, 1.0f};
    opaque.push_back(floor);

    for (int z = -2; z <= 2; ++z) {
        for (int x = -2; x <= 2; ++x) {
            const float h = 0.5f + 0.35f * static_cast<float>((x * 7 + z * 13 + 20) % 5);
            Object box;
            box.transform.position = {static_cast<float>(x) * 3.0f, h * 0.5f, static_cast<float>(z) * 3.0f};
            box.transform.scale = {1.0f, h, 1.0f};
            box.color = {0.35f + 0.12f * static_cast<float>(x + 2), 0.4f, 0.35f + 0.12f * static_cast<float>(z + 2),
                         1.0f};
            opaque.push_back(box);
        }
    }

    // Un patrat rosu la 1 mm deasupra podelei: la distanta mare si cu near foarte mic apare z-fighting.
    decal.transform.position = {0.0f, 0.001f, 7.5f};
    decal.transform.scale = {4.0f, 1.0f, 2.0f};
    decal.color = {0.8f, 0.15f, 0.15f, 1.0f};

    const glm::vec4 glass[] = {{1.0f, 0.2f, 0.2f, 0.4f}, {0.2f, 1.0f, 0.2f, 0.4f}, {0.2f, 0.4f, 1.0f, 0.4f},
                               {1.0f, 1.0f, 0.2f, 0.4f}, {1.0f, 0.2f, 1.0f, 0.4f}};
    for (int i = 0; i < 5; ++i) {
        Object pane;
        pane.transform.position = {-3.0f + 1.5f * static_cast<float>(i), 1.25f, 4.5f - 2.0f * static_cast<float>(i)};
        pane.transform.scale = {2.0f, 2.5f, 0.05f};
        pane.color = glass[i];
        transparent.push_back(pane);
    }
}

} // namespace

class Lab08 : public webgl3d::Application {
public:
    Lab08() : Application({.title = "Lab 8 - Camera, proiectie, transparenta"}) {}

private:
    void OnInit() override
    {
        shader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/scene.vert"),
                                     webgl3d::paths::Lab("shaders/scene.frag"));
        // Mesh creeaza obiecte WebGL in constructor, deci se construieste abia aici, dupa crearea contextului.
        box.emplace(webgl3d::geometry::Box());
        plane.emplace(webgl3d::geometry::Grid(1.0f, 1.0f, 30, 30));
        BuildScene(opaque, transparent, decal);

        camera = webgl3d::Camera({0.0f, 4.0f, 14.0f});
        camera.LookAt({0.0f, 0.5f, 0.0f});

        glEnable(GL_DEPTH_TEST);
    }

    void OnUpdate(float /*deltaTime*/) override
    {
        // TODO (cerinta 1): miscati camera cu webgl3d::CameraController.
        // TODO (cerinta 2): pointer lock (emscripten_request_pointerlock) si rotirea camerei cu
        //                   movementX / movementY din emscripten_set_mousemove_callback.
    }

    void Draw(const webgl3d::Mesh& mesh, const Object& object) const
    {
        shader.Set("uModel", object.transform.Matrix());
        shader.Set("uColor", object.color);
        mesh.Draw();
    }

    void OnRender() override
    {
        shader.Use();
        shader.Set("uView", camera.ViewMatrix());
        shader.Set("uProjection", camera.ProjectionMatrix(AspectRatio()));

        Draw(*plane, opaque[0]); // podeaua
        for (std::size_t i = 1; i < opaque.size(); ++i) {
            Draw(*box, opaque[i]);
        }
        Draw(*plane, decal);

        // TODO (cerinta 4): blending, panourile dupa obiectele opace, sortate de la departe la aproape.
        // TODO (cerinta 5): varianta aditiva (GL_ONE, GL_ONE).
        for (const Object& pane : transparent) {
            Draw(*box, pane);
        }
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 8", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        const glm::vec3& p = camera.Position();
        ImGui::Text("Camera: (%.1f, %.1f, %.1f), yaw %.0f, pitch %.0f", p.x, p.y, p.z, camera.Yaw(), camera.Pitch());
        // TODO (cerinta 3): proiectie perspectiva / ortografica, FOV, near, far.
        // TODO (cerinta 4): ImGui::Checkbox "Sortare".  TODO (cerinta 5): ImGui::Checkbox "Aditiv".
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader shader;
    std::optional<webgl3d::Mesh> box;
    std::optional<webgl3d::Mesh> plane;
    std::vector<Object> opaque;
    std::vector<Object> transparent;
    Object decal;
    webgl3d::Camera camera;
};

int main()
{
    static Lab08 app;
    return app.Run();
}
