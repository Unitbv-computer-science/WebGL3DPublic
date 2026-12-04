// Laborator 4 - Indici (glDrawElements) si mai multe obiecte cu VAO-uri
//
// Codul de baza deseneaza un pentagon din 5 triunghiuri cu glDrawArrays: centrul si
// varfurile de pe margine se repeta in buffer (15 varfuri pentru 6 puncte distincte).
// Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <cstdint>
#include <vector>

namespace {

struct Vertex {
    glm::vec2 position;
    glm::vec3 color;
};

// 5 triunghiuri (centru, varful i, varful i+1), fiecare cu culoarea lui.
std::vector<Vertex> PentagonTriangles()
{
    const glm::vec3 colors[5] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {1, 0, 1}};
    std::vector<Vertex> vertices;
    for (int i = 0; i < 5; ++i) {
        const float a0 = glm::radians(90.0f - 72.0f * static_cast<float>(i));
        const float a1 = glm::radians(90.0f - 72.0f * static_cast<float>(i + 1));
        vertices.push_back({{0.0f, 0.0f}, colors[i]});
        vertices.push_back({{std::cos(a0), std::sin(a0)}, colors[i]});
        vertices.push_back({{std::cos(a1), std::sin(a1)}, colors[i]});
    }
    return vertices;
}

} // namespace

class Lab04 : public webgl3d::Application {
public:
    Lab04() : Application({.title = "Lab 4 - Indici si VAO-uri"}) {}

private:
    void OnInit() override
    {
        shader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/color.vert"),
                                     webgl3d::paths::Lab("shaders/color.frag"));

        const std::vector<Vertex> vertices = PentagonTriangles();
        vertexCount = static_cast<GLsizei>(vertices.size());

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(),
                     GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, position)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, color)));
        glBindVertexArray(0);

        // TODO (cerinta 1): un al doilea VAO cu 6 varfuri distincte (centrul + 5 pe margine) si un
        //                   index buffer (GL_ELEMENT_ARRAY_BUFFER) cu 15 indici de tip GLubyte.
        // TODO (cerinta 2): generati un poligon regulat cu N laturi (N din ImGui) si indicii lui (GLushort).
        // TODO (cerinta 4): un al doilea index buffer pentru conturul poligonului (GL_LINES).
    }

    void OnShutdown() override
    {
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
    }

    void OnRender() override
    {
        shader.Use();
        shader.Set("uScale", 0.6f);
        shader.Set("uOffset", glm::vec2(0.0f));
        shader.Set("uUseOverride", false);

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);

        // TODO (cerinta 1): desenati pentagonul indexat cu glDrawElements(GL_TRIANGLES, 15, GL_UNSIGNED_BYTE, 0).
        // TODO (cerinta 3): desenati doua obiecte (pentagonul si poligonul cu N laturi) unul langa altul,
        //                   schimband doar VAO-ul legat si uniforma uOffset intre apeluri.
        // TODO (cerinta 5): peste umplere, desenati conturul triunghiurilor cu uUseOverride = true.
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 4", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::Text("glDrawArrays: %d varfuri", vertexCount);
        // TODO (cerinta 1): afisati octetii folositi de varianta glDrawArrays si de varianta indexata.
        // TODO (cerinta 2): ImGui::SliderInt pentru numarul de laturi.
        // TODO (cerinta 5): ImGui::Checkbox "Contur".
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader shader;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertexCount = 0;
};

int main()
{
    static Lab04 app;
    return app.Run();
}
