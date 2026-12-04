// Laborator 12 - Framebuffer si post-procesare
//
// Codul de baza deseneaza direct pe ecran o scena cu 9 obiecte si 3 lampi.
// Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <algorithm>
#include <optional>
#include <vector>

namespace {

struct Object {
    webgl3d::Transform transform;
    glm::vec3 color;
    bool sphere = false;
    bool emissive = false; // lampa: culoare fara iluminare
    float spin = 0.0f;     // grade pe secunda
};

std::vector<Object> BuildScene()
{
    std::vector<Object> objects;
    for (int z = -1; z <= 1; ++z) {
        for (int x = -1; x <= 1; ++x) {
            Object o;
            o.sphere = (x + z) % 2 != 0;
            o.transform.position = {static_cast<float>(x) * 2.5f, 0.6f, static_cast<float>(z) * 2.5f};
            o.transform.scale = glm::vec3(o.sphere ? 1.3f : 1.1f);
            o.color = {0.4f + 0.2f * static_cast<float>(x + 1), 0.35f, 0.4f + 0.2f * static_cast<float>(z + 1)};
            o.spin = o.sphere ? 0.0f : 20.0f + 10.0f * static_cast<float>(x + z + 2);
            objects.push_back(o);
        }
    }
    const glm::vec3 lamps[3] = {{1.0f, 0.95f, 0.7f}, {0.6f, 0.9f, 1.0f}, {1.0f, 0.6f, 0.9f}};
    for (int i = 0; i < 3; ++i) {
        Object lamp;
        lamp.sphere = true;
        lamp.emissive = true;
        lamp.transform.position = {-2.5f + 2.5f * static_cast<float>(i), 2.2f, -3.8f};
        lamp.transform.scale = glm::vec3(0.5f);
        lamp.color = lamps[i];
        objects.push_back(lamp);
    }
    return objects;
}

} // namespace

class Lab12 : public webgl3d::Application {
public:
    Lab12() : Application({.title = "Lab 12 - Framebuffer si post-procesare"}) {}

private:
    void OnInit() override
    {
        sceneShader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/scene.vert"),
                                          webgl3d::paths::Lab("shaders/scene.frag"));
        postShader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/fullscreen.vert"),
                                         webgl3d::paths::Lab("shaders/post.frag"));
        box.emplace(webgl3d::geometry::Box());
        sphere.emplace(webgl3d::geometry::Sphere(0.5f));
        floor.emplace(webgl3d::geometry::Grid(16.0f, 16.0f, 16, 16));
        quad.emplace(webgl3d::geometry::Quad());
        objects = BuildScene();

        camera = webgl3d::Camera({0.0f, 4.5f, 9.0f});
        camera.LookAt({0.0f, 0.5f, 0.0f});

        // TODO (cerinta 1): framebuffer cu o textura de culoare RGBA8 si un renderbuffer de adancime,
        //                   de dimensiunea ferestrei (si recreat in OnResize).
        // TODO (cerinta 3): framebuffer pentru picking.  TODO (cerinta 4): framebuffer multisample.
        // TODO (cerinta 5): doua framebuffere la jumatate de rezolutie pentru bloom.
    }

    void OnUpdate(float deltaTime) override
    {
        if (!GetInput().GuiWantsKeyboard()) {
            controller.Update(GetInput(), deltaTime);
        }
        for (Object& o : objects) {
            if (o.spin != 0.0f) {
                o.transform.rotation = glm::rotate(o.transform.rotation, glm::radians(o.spin * deltaTime), glm::vec3(0, 1, 0));
            }
        }
        // TODO (cerinta 3): la click stanga (nu pe ImGui), alegeti obiectul de sub mouse.
    }

    void DrawScene(const webgl3d::gl::Shader& shader) const
    {
        shader.Use();
        shader.Set("uViewProjection", camera.ProjectionMatrix(AspectRatio()) * camera.ViewMatrix());
        shader.Set("uCameraPosition", camera.Position());
        shader.Set("uEmissive", false);
        shader.Set("uHighlight", false);
        shader.Set("uModel", glm::mat4(1.0f));
        shader.Set("uNormalMatrix", glm::mat3(1.0f));
        shader.Set("uColor", glm::vec3(0.5f));
        floor->Draw();
        for (std::size_t i = 0; i < objects.size(); ++i) {
            const Object& o = objects[i];
            const glm::mat4 model = o.transform.Matrix();
            shader.Set("uModel", model);
            shader.Set("uNormalMatrix", webgl3d::Transform::NormalMatrix(model));
            shader.Set("uColor", o.color);
            shader.Set("uEmissive", o.emissive);
            (o.sphere ? *sphere : *box).Draw();
        }
    }

    void OnRender() override
    {
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawScene(sceneShader);

        // TODO (cerinta 1): scena se deseneaza in framebuffer; pe ecran se deseneaza doar quad-ul
        //                   (postShader) cu textura scenei, fara test de adancime.
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 12", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::Text("Click dreapta + mouse, W/A/S/D: camera");
        // TODO (cerinta 1-2): ImGui::Combo "Efect".  TODO (cerinta 3): obiectul selectat.
        // TODO (cerinta 4): ImGui::Checkbox "MSAA".  TODO (cerinta 5): bloom: prag, intensitate.
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader sceneShader;
    webgl3d::gl::Shader postShader;
    std::optional<webgl3d::Mesh> box, sphere, floor, quad;
    std::vector<Object> objects;
    webgl3d::Camera camera;
    webgl3d::CameraController controller{camera};
};

int main()
{
    static Lab12 app;
    return app.Run();
}
