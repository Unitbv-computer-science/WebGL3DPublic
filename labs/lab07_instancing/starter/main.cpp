// Laborator 7 - Instancing: mii de obiecte cu un singur draw call
//
// Codul de baza misca pana la 50000 de sageti si le deseneaza pe rand: pentru fiecare se seteaza
// uniformele uModel si uColor si se face un glDrawArrays. Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

namespace {

constexpr int kMaxShips = 50000;

// O sageata din doua triunghiuri, cu varful spre +x.
constexpr std::array<glm::vec2, 6> kArrow = {{
    {1.0f, 0.0f}, {-0.6f, 0.5f}, {-0.3f, 0.0f},
    {1.0f, 0.0f}, {-0.3f, 0.0f}, {-0.6f, -0.5f},
}};

struct Ship {
    glm::vec2 position;
    glm::vec2 velocity;
    float scale;
    std::array<std::uint8_t, 4> color;
};

std::vector<Ship> CreateShips()
{
    std::mt19937 rng(2026);
    std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
    std::uniform_real_distribution<float> speed(0.1f, 0.5f);
    std::uniform_real_distribution<float> size(0.008f, 0.025f);
    std::uniform_int_distribution<int> channel(80, 255);
    std::vector<Ship> ships(kMaxShips);
    for (Ship& s : ships) {
        const float angle = unit(rng) * glm::pi<float>();
        s.position = {unit(rng) * 1.6f, unit(rng)};
        s.velocity = glm::vec2(std::cos(angle), std::sin(angle)) * speed(rng);
        s.scale = size(rng);
        s.color = {static_cast<std::uint8_t>(channel(rng)), static_cast<std::uint8_t>(channel(rng)),
                   static_cast<std::uint8_t>(channel(rng)), 255};
    }
    return ships;
}

// Matricea de modelare: scalare, apoi rotatie dupa directia de deplasare, apoi translatie.
glm::mat4 ModelMatrix(const Ship& s)
{
    glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(s.position, 0.0f));
    m = glm::rotate(m, std::atan2(s.velocity.y, s.velocity.x), glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::scale(m, glm::vec3(s.scale));
}

} // namespace

class Lab07 : public webgl3d::Application {
public:
    Lab07() : Application({.title = "Lab 7 - Instancing"}) {}

private:
    void OnInit() override
    {
        singleShader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/single.vert"),
                                           webgl3d::paths::Lab("shaders/color.frag"));
        instancedShader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/instanced.vert"),
                                              webgl3d::paths::Lab("shaders/color.frag"));
        ships = CreateShips();

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &shapeVbo);
        glBindBuffer(GL_ARRAY_BUFFER, shapeVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(kArrow), kArrow.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);

        // TODO (cerinta 1): un buffer cu un vec2 (pozitia) pentru fiecare instanta, atributul 1,
        //                   glVertexAttribDivisor(1, 1).
        // TODO (cerinta 2): un buffer cu culorile (4 x GLubyte, normalizate), atributul 2, divisor 1.
        // TODO (cerinta 3): un buffer cu matricile (mat4 = 4 atribute vec4: 3, 4, 5, 6), divisor 1,
        //                   alocat pentru kMaxShips cu GL_DYNAMIC_DRAW.
        glBindVertexArray(0);
    }

    void OnShutdown() override
    {
        glDeleteBuffers(1, &shapeVbo);
        glDeleteVertexArrays(1, &vao);
    }

    void OnUpdate(float deltaTime) override
    {
        const float halfWidth = AspectRatio();
        for (int i = 0; i < count; ++i) {
            Ship& s = ships[static_cast<std::size_t>(i)];
            s.position += s.velocity * deltaTime;
            if (std::abs(s.position.x) > halfWidth) {
                s.velocity.x = -s.velocity.x;
                s.position.x = glm::clamp(s.position.x, -halfWidth, halfWidth);
            }
            if (std::abs(s.position.y) > 1.0f) {
                s.velocity.y = -s.velocity.y;
                s.position.y = glm::clamp(s.position.y, -1.0f, 1.0f);
            }
        }
    }

    void OnRender() override
    {
        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        const float aspect = AspectRatio();
        const glm::mat4 projection = glm::ortho(-aspect, aspect, -1.0f, 1.0f);

        glBindVertexArray(vao);
        singleShader.Use();
        singleShader.Set("uProjection", projection);
        drawCalls = 0;
        for (int i = 0; i < count; ++i) {
            const Ship& s = ships[static_cast<std::size_t>(i)];
            singleShader.Set("uModel", ModelMatrix(s));
            singleShader.Set("uColor", glm::vec4(s.color[0], s.color[1], s.color[2], s.color[3]) / 255.0f);
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(kArrow.size()));
            ++drawCalls;
        }
        // TODO (cerintele 1-3): cu instancing, desenati toate sagetile cu un singur
        //                        glDrawArraysInstanced(GL_TRIANGLES, 0, 6, count).
        glBindVertexArray(0);
    }

    void OnGui() override
    {
        const ImGuiIO& io = ImGui::GetIO();
        ImGui::Begin("Laborator 7", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::SliderInt("Sageti", &count, 1, kMaxShips, "%d", ImGuiSliderFlags_Logarithmic);
        ImGui::Text("%.1f cadre/s (%.2f ms), %d draw calls", io.Framerate, 1000.0f / io.Framerate, drawCalls);
        // TODO (cerinta 4): ImGui::Checkbox "Instancing".
        // TODO (cerinta 5): ImGui::Checkbox "Culoare dupa gl_InstanceID".
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader singleShader;
    webgl3d::gl::Shader instancedShader;
    std::vector<Ship> ships;
    GLuint vao = 0;
    GLuint shapeVbo = 0;
    int count = 2000;
    int drawCalls = 0;
};

int main()
{
    static Lab07 app;
    return app.Run();
}
