// Laborator 10 - Uniform Buffer Objects si lumini multiple
//
// Codul de baza deseneaza o scena (podea, sfere, cutii) luminata de o singura lumina punctuala.
// Matricile camerei se trimit separat fiecarui shader. Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <cmath>
#include <optional>
#include <vector>

namespace {

struct Object {
    webgl3d::Transform transform;
    glm::vec3 color;
    bool sphere;
};

std::vector<Object> BuildScene()
{
    std::vector<Object> objects;
    for (int z = -1; z <= 1; ++z) {
        for (int x = -1; x <= 1; ++x) {
            Object o;
            o.sphere = (x + z) % 2 == 0;
            o.transform.position = {static_cast<float>(x) * 3.0f, o.sphere ? 0.8f : 0.6f, static_cast<float>(z) * 3.0f};
            o.transform.scale = glm::vec3(o.sphere ? 1.6f : 1.2f);
            o.transform.SetEulerDegrees({0.0f, static_cast<float>(x * 30 + z * 15), 0.0f});
            o.color = {0.55f + 0.15f * static_cast<float>(x), 0.6f, 0.55f + 0.15f * static_cast<float>(z)};
            objects.push_back(o);
        }
    }
    return objects;
}

const glm::vec3 kLightColors[8] = {{1.0f, 0.3f, 0.3f}, {0.3f, 1.0f, 0.3f}, {0.3f, 0.5f, 1.0f}, {1.0f, 1.0f, 0.3f},
                                   {1.0f, 0.3f, 1.0f}, {0.3f, 1.0f, 1.0f}, {1.0f, 0.6f, 0.2f}, {1.0f, 1.0f, 1.0f}};

// Luminile se rotesc pe un cerc deasupra scenei.
glm::vec3 LightPosition(int i, int count, float time)
{
    const float angle = time * 0.5f + glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(count);
    return {5.0f * std::cos(angle), 1.2f + 0.4f * std::sin(time + static_cast<float>(i)), 5.0f * std::sin(angle)};
}

} // namespace

class Lab10 : public webgl3d::Application {
public:
    Lab10() : Application({.title = "Lab 10 - UBO si lumini multiple"}) {}

private:
    void OnInit() override
    {
        sceneShader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/scene.vert"),
                                          webgl3d::paths::Lab("shaders/scene.frag"));
        markerShader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/marker.vert"),
                                           webgl3d::paths::Lab("shaders/marker.frag"));
        floor.emplace(webgl3d::geometry::Grid(20.0f, 20.0f, 20, 20));
        sphere.emplace(webgl3d::geometry::Sphere(0.5f));
        box.emplace(webgl3d::geometry::Box());
        objects = BuildScene();

        camera = webgl3d::Camera({0.0f, 6.0f, 11.0f});
        camera.LookAt({0.0f, 0.0f, 0.0f});
        glEnable(GL_DEPTH_TEST);

        // TODO (cerinta 1): bufferul GL_UNIFORM_BUFFER pentru blocul Camera, legat la binding point 0
        //                   (glBindBufferBase), si glUniformBlockBinding pentru fiecare shader.
        // TODO (cerinta 4): bufferul pentru blocul Lights, la binding point 1.
    }

    void OnUpdate(float deltaTime) override
    {
        if (!GetInput().GuiWantsKeyboard()) {
            controller.Update(GetInput(), deltaTime);
        }
        if (animate) {
            time += deltaTime;
        }
    }

    void DrawObject(const webgl3d::Mesh& mesh, const glm::mat4& model, const glm::vec3& color) const
    {
        sceneShader.Set("uModel", model);
        sceneShader.Set("uNormalMatrix", webgl3d::Transform::NormalMatrix(model));
        sceneShader.Set("uObjectColor", color);
        mesh.Draw();
    }

    void OnRender() override
    {
        const glm::mat4 view = camera.ViewMatrix();
        const glm::mat4 projection = camera.ProjectionMatrix(AspectRatio());
        const glm::vec3 lightPosition = LightPosition(0, 1, time);

        sceneShader.Use();
        sceneShader.Set("uView", view);
        sceneShader.Set("uProjection", projection);
        sceneShader.Set("uLightPosition", lightPosition);
        sceneShader.Set("uLightColor", glm::vec3(1.0f));
        sceneShader.Set("uAmbient", glm::vec3(0.08f));
        DrawObject(*floor, glm::mat4(1.0f), glm::vec3(0.6f));
        for (const Object& o : objects) {
            DrawObject(o.sphere ? *sphere : *box, o.transform.Matrix(), o.color);
        }

        markerShader.Use();
        markerShader.Set("uView", view);
        markerShader.Set("uProjection", projection);
        markerShader.Set("uModel", glm::scale(glm::translate(glm::mat4(1.0f), lightPosition), glm::vec3(0.3f)));
        markerShader.Set("uColor", glm::vec3(1.0f));
        sphere->Draw();
        // TODO (cerinta 3): pana la 8 lumini colorate (kLightColors), fiecare cu sfera ei.
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 10", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::Checkbox("Animatie", &animate);
        // TODO (cerinta 2): raza luminii, intensitate, stralucire (shininess).
        // TODO (cerinta 3): ImGui::SliderInt "Lumini" 0..8.
        // TODO (cerinta 4): offset-urile din blocul Lights (glGetActiveUniformsiv cu GL_UNIFORM_OFFSET).
        // TODO (cerinta 5): lanterna: on/off, unghiul interior si exterior.
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader sceneShader;
    webgl3d::gl::Shader markerShader;
    std::optional<webgl3d::Mesh> floor, sphere, box;
    std::vector<Object> objects;
    webgl3d::Camera camera;
    webgl3d::CameraController controller{camera};
    bool animate = true;
    float time = 0.0f;
};

int main()
{
    static Lab10 app;
    return app.Run();
}
