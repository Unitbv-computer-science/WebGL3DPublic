// Laborator 11 - Transform feedback: particule actualizate pe GPU
//
// Codul de baza simuleaza o fantana de particule pe CPU: la fiecare cadru actualizeaza toate
// particulele in C++ si trimite bufferul intreg cu glBufferSubData. Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr int kMaxParticles = 500000;

// 8 float-uri = 32 de octeti, in aceeasi ordine ca iesirile din update.vert.
struct Particle {
    glm::vec3 position;
    glm::vec3 velocity;
    float age;  // negativ: particula asteapta sa apara
    float life;
};
static_assert(sizeof(Particle) == 32);

// Particulele pornesc "moarte", cu varste negative diferite, ca sa apara treptat.
std::vector<Particle> InitialParticles()
{
    std::mt19937 rng(11);
    std::uniform_real_distribution<float> wait(0.0f, 3.5f);
    std::vector<Particle> particles(kMaxParticles);
    for (Particle& p : particles) {
        // life aproape 0: imediat ce varsta devine pozitiva, particula renaste cu o viteza reala.
        p = {glm::vec3(0.0f), glm::vec3(0.0f), -wait(rng), 1e-4f};
    }
    return particles;
}

// Atributele unei particule: 0 pozitie, 1 viteza, 2 varsta, 3 durata de viata.
void SetupParticleAttributes()
{
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Particle), reinterpret_cast<const void*>(offsetof(Particle, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Particle), reinterpret_cast<const void*>(offsetof(Particle, velocity)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Particle), reinterpret_cast<const void*>(offsetof(Particle, age)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Particle), reinterpret_cast<const void*>(offsetof(Particle, life)));
}

std::string ReadFile(const std::string& path)
{
    std::ifstream file(path);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

[[maybe_unused]] GLuint CompileShader(GLenum type, const std::string& path)
{
    const std::string source = ReadFile(path);
    const char* text = source.c_str();
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        webgl3d::log::Error("Eroare de compilare in {}:\n{}", path, log);
    }
    return shader;
}

} // namespace

class Lab11 : public webgl3d::Application {
public:
    Lab11() : Application({.title = "Lab 11 - Transform feedback"}) {}

private:
    void OnInit() override
    {
        renderShader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/render.vert"),
                                           webgl3d::paths::Lab("shaders/render.frag"));
        particles = InitialParticles();

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(particles.size() * sizeof(Particle)), particles.data(),
                     GL_DYNAMIC_DRAW);
        SetupParticleAttributes();
        glBindVertexArray(0);

        camera = webgl3d::Camera({0.0f, 3.0f, 12.0f});
        camera.LookAt({0.0f, 3.0f, 0.0f});

        // TODO (cerinta 1): programul de actualizare: CompileShader(update.vert / update.frag),
        //                   glTransformFeedbackVaryings(...) INAINTE de glLinkProgram.
        // TODO (cerinta 2): doua buffere si doua VAO-uri (ping-pong).
    }

    void OnShutdown() override
    {
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
    }

    void OnUpdate(float deltaTime) override
    {
        if (!GetInput().GuiWantsKeyboard()) {
            controller.Update(GetInput(), deltaTime);
        }
        dt = std::min(deltaTime, 0.05f);
        time += dt;

        // TODO (cerinta 2): stergeti actualizarea pe CPU; o face update.vert, cu transform feedback.
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        const glm::vec3 gravity(0.0f, -9.8f, 0.0f);
        for (int i = 0; i < count; ++i) {
            Particle& p = particles[static_cast<std::size_t>(i)];
            p.age += dt;
            if (p.age >= p.life) {
                const float angle = unit(rng) * glm::two_pi<float>();
                const float spread = 0.35f * std::sqrt(unit(rng));
                const glm::vec3 direction = glm::normalize(glm::vec3(std::cos(angle) * spread, 1.0f, std::sin(angle) * spread));
                p.age -= p.life;
                p.position = glm::vec3(0.0f);
                p.velocity = direction * 9.0f * (0.7f + 0.3f * unit(rng));
                p.life = 1.5f + 2.0f * unit(rng);
            } else if (p.age >= 0.0f) {
                p.velocity += gravity * dt;
                p.position += p.velocity * dt;
            }
        }
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(count * sizeof(Particle)), particles.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    void OnRender() override
    {
        glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // TODO (cerinta 4): blending aditiv (GL_ONE, GL_ONE).
        renderShader.Use();
        renderShader.Set("uView", camera.ViewMatrix());
        renderShader.Set("uProjection", camera.ProjectionMatrix(AspectRatio()));
        renderShader.Set("uPointSize", pointSize * static_cast<float>(Height()) / 600.0f);
        glBindVertexArray(vao);
        glDrawArrays(GL_POINTS, 0, count);
        glBindVertexArray(0);
    }

    void OnGui() override
    {
        const ImGuiIO& io = ImGui::GetIO();
        ImGui::Begin("Laborator 11", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::SliderInt("Particule", &count, 1000, kMaxParticles, "%d", ImGuiSliderFlags_Logarithmic);
        ImGui::SliderFloat("Marime", &pointSize, 5.0f, 200.0f);
        ImGui::Text("%.1f cadre/s (%.2f ms)", io.Framerate, 1000.0f / io.Framerate);
        // TODO (cerinta 3): pozitia emitter-ului si viteza.  TODO (cerinta 5): gravitatie si vant.
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader renderShader;
    std::vector<Particle> particles;
    std::mt19937 rng{5};
    GLuint vao = 0;
    GLuint vbo = 0;
    webgl3d::Camera camera;
    webgl3d::CameraController controller{camera};
    int count = 20000;
    float pointSize = 60.0f;
    float dt = 0.0f;
    float time = 0.0f;
};

int main()
{
    static Lab11 app;
    return app.Run();
}
