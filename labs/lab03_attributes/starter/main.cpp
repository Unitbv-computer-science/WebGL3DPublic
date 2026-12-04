// Laborator 3 - Atribute de varf si buffere
//
// Datele fiecarui varf (pozitie, dimensiune, culoare) stau intr-un Vertex Buffer Object,
// iar un Vertex Array Object retine cum se citesc. Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <array>
#include <cstddef>

namespace {

// TODO (cerinta 1): adaugati campurile 'float pointSize' si 'glm::vec4 color'.
struct Vertex {
    glm::vec2 position;
};

} // namespace

class Lab03 : public webgl3d::Application {
public:
    Lab03() : Application({.title = "Lab 3 - Atribute si buffere"}) {}

private:
    void OnInit() override
    {
        shader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/vertex.vert"),
                                     webgl3d::paths::Lab("shaders/vertex.frag"));

        // TODO (cerinta 1): dati fiecarui varf o dimensiune si o culoare.
        const std::array<Vertex, 3> vertices = {{
            {{0.0f, 0.8f}},
            {{-0.8f, -0.8f}},
            {{0.8f, -0.8f}},
        }};

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(), GL_STATIC_DRAW);

        // Atributul 0: 2 float-uri, distanta intre doua varfuri = sizeof(Vertex).
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, position)));

        // TODO (cerinta 1): atributul 1 (pointSize, 1 float) si atributul 2 (color, 4 float-uri).
        // TODO (cerinta 3): cand atributul 2 nu e activ (glDisableVertexAttribArray), WebGL foloseste
        //                   valoarea constanta setata cu glVertexAttrib4f(2, r, g, b, a).

        glBindVertexArray(0);

        // TODO (cerinta 4): un al doilea VAO + VBO cu aceleasi varfuri, dar pozitiile ca GLshort
        //                   si culorile ca GLubyte, citite normalizat (normalized = GL_TRUE).
        // TODO (cerinta 5): un al treilea VAO cu doua VBO-uri separate: unul doar cu pozitii,
        //                   unul doar cu culori (atribute "non-interleaved").
    }

    void OnShutdown() override
    {
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
    }

    void OnRender() override
    {
        shader.Use();
        glBindVertexArray(vao);
        // TODO (cerinta 2): desenati ca GL_TRIANGLES, GL_POINTS sau GL_LINE_LOOP, dupa alegerea din ImGui.
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 3", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        // TODO (cerinta 2): ImGui::RadioButton pentru primitiva.
        // TODO (cerinta 3): ImGui::Checkbox "Culoare constanta" + ImGui::ColorEdit4.
        // TODO (cerintele 4-5): ImGui::RadioButton pentru buffer-ul folosit (float / normalizat / separat)
        //                       si dimensiunea in octeti a fiecarui buffer (ImGui::Text).
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader shader;
    GLuint vao = 0;
    GLuint vbo = 0;
};

int main()
{
    static Lab03 app;
    return app.Run();
}
