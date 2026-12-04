// Laborator 5 - Texturi
//
// Codul de baza deseneaza un patrat texturat cu o textura de 4x4 pixeli creata direct din cod
// (glTexImage2D dintr-un tablou de octeti). Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <array>
#include <cstdint>

namespace {

struct Vertex {
    glm::vec2 position;
    glm::vec2 texCoord;
    glm::vec3 color;
};

// Doua triunghiuri; (0, 0) in coordonatele de textura este coltul din stanga jos.
constexpr std::array<Vertex, 4> kQuad = {{
    {{-1.0f, -1.0f}, {0.0f, 0.0f}, {1.0f, 0.3f, 0.3f}},
    {{1.0f, -1.0f}, {1.0f, 0.0f}, {0.3f, 1.0f, 0.3f}},
    {{1.0f, 1.0f}, {1.0f, 1.0f}, {0.3f, 0.3f, 1.0f}},
    {{-1.0f, 1.0f}, {0.0f, 1.0f}, {1.0f, 1.0f, 0.3f}},
}};
constexpr std::array<GLubyte, 6> kIndices = {0, 1, 2, 0, 2, 3};

// Textura de 4x4 pixeli RGBA: o tabla de sah cu un pixel rosu in coltul din stanga jos.
GLuint CreatePixelTexture()
{
    std::array<std::uint8_t, 4 * 4 * 4> pixels{};
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            const std::uint8_t v = ((x + y) % 2 == 0) ? 230 : 40;
            std::uint8_t* p = &pixels[static_cast<std::size_t>((y * 4 + x) * 4)];
            p[0] = v;
            p[1] = v;
            p[2] = v;
            p[3] = 255;
        }
    }
    pixels[0] = 255; // primul rand din tablou este randul de jos al texturii
    pixels[1] = 0;
    pixels[2] = 0;

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 4, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    // Fara mipmap-uri: filtrul de micsorare implicit (GL_NEAREST_MIPMAP_LINEAR) ar face textura incompleta.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    return texture;
}

} // namespace

class Lab05 : public webgl3d::Application {
public:
    Lab05() : Application({.title = "Lab 5 - Texturi"}) {}

private:
    void OnInit() override
    {
        shader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/texture.vert"),
                                     webgl3d::paths::Lab("shaders/texture.frag"));

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(2, buffers);
        glBindBuffer(GL_ARRAY_BUFFER, buffers[0]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(kQuad), kQuad.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, position)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, texCoord)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, color)));
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[1]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(kIndices), kIndices.data(), GL_STATIC_DRAW);
        glBindVertexArray(0);

        pixelTexture = CreatePixelTexture();

        // TODO (cerinta 1): incarcati webgl3d::paths::Resource("textures/bricks.png") intr-un
        //                   webgl3d::gl::Texture2D si afisati-o in locul texturii de 4x4.
        // TODO (cerinta 2): a doua textura, "textures/stones.png", pe unitatea de texturare 1.
    }

    void OnShutdown() override
    {
        glDeleteTextures(1, &pixelTexture);
        glDeleteBuffers(2, buffers);
        glDeleteVertexArrays(1, &vao);
    }

    void OnRender() override
    {
        glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        shader.Use();
        shader.Set("uScale", scale);
        shader.Set("uTiling", 1.0f);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, pixelTexture);
        shader.Set("uTexture0", 0); // sampler-ul primeste numarul unitatii, nu id-ul texturii

        // TODO (cerinta 2): legati a doua textura la unitatea 1, setati uTexture1 = 1 si uMix.
        // TODO (cerinta 3): uTiling din ImGui.
        // TODO (cerinta 5): uUseVertexColor din ImGui.

        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(kIndices.size()), GL_UNSIGNED_BYTE, nullptr);
        glBindVertexArray(0);
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 5", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::SliderFloat("Marime", &scale, 0.02f, 1.0f);
        // TODO (cerinta 1): ImGui::Combo pentru textura afisata (4x4 / caramizi).
        // TODO (cerinta 2): ImGui::SliderFloat "Amestec" intre 0 si 1.
        // TODO (cerinta 3): repetare (uTiling) si modul de wrap.
        // TODO (cerinta 4): filtrele de marire si de micsorare.
        // TODO (cerinta 5): ImGui::Checkbox "Culoare din varfuri".
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader shader;
    GLuint vao = 0;
    GLuint buffers[2] = {0, 0};
    GLuint pixelTexture = 0;
    float scale = 0.8f;
};

int main()
{
    static Lab05 app;
    return app.Run();
}
