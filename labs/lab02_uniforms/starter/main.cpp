// Laborator 2 - Shadere si variabile uniforme
//
// In acest laborator compilam si legam shaderele "de mana", cu functiile WebGL2
// (fara clasa webgl3d::gl::Shader), si trimitem date din C++ catre shadere prin
// variabile uniforme. Cerintele complete sunt in README.md din acest folder.

#include <webgl3d/webgl3d.h>

#include <string>

namespace {

// Compileaza o etapa (vertex sau fragment shader) din fisierul 'path'.
GLuint CompileShader(GLenum stage, const std::string& path)
{
    const std::string source = webgl3d::paths::ReadTextFile(path);
    const char* text = source.c_str();

    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    // TODO (cerinta 1): verificati GL_COMPILE_STATUS cu glGetShaderiv. Daca a esuat,
    //   cititi mesajul cu glGetShaderInfoLog, afisati-l cu webgl3d::log::Error(...)
    //   impreuna cu 'path', stergeti shader-ul si intoarceti 0.

    return shader;
}

// Leaga cele doua etape intr-un program.
GLuint LinkProgram(GLuint vertexShader, GLuint fragmentShader)
{
    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    // TODO (cerinta 1): verificati GL_LINK_STATUS cu glGetProgramiv si afisati
    //   glGetProgramInfoLog daca link-ul a esuat.

    // Dupa link, etapele nu mai sunt necesare.
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

} // namespace

class Lab02 : public webgl3d::Application {
public:
    Lab02() : Application({.title = "Lab 2 - Shadere si uniforme"}) {}

private:
    void OnInit() override
    {
        GLuint vs = CompileShader(GL_VERTEX_SHADER, webgl3d::paths::Lab("shaders/point.vert"));
        GLuint fs = CompileShader(GL_FRAGMENT_SHADER, webgl3d::paths::Lab("shaders/point.frag"));
        program = LinkProgram(vs, fs);

        // TODO (cerinta 2): aflati locatiile uniformelor uPosition si uPointSize (glGetUniformLocation).
        // TODO (cerinta 3): aflati locatiile uniformelor uColors si uIndex.
        // TODO (cerinta 4): cititi precizia float in fragment shader cu glGetShaderPrecisionFormat
        //                   pentru GL_HIGH_FLOAT si GL_MEDIUM_FLOAT.
    }

    void OnShutdown() override
    {
        glDeleteProgram(program);
    }

    void OnUpdate(float /*deltaTime*/) override
    {
        // TODO (cerinta 2): la click stanga pe canvas (si nu pe fereastra ImGui), mutati punctul
        //   acolo. Pozitia mouse-ului e in pixeli (0,0 = coltul stanga-sus); transformati-o in NDC:
        //   x = 2 * mx / latime - 1,  y = 1 - 2 * my / inaltime  (latimea/inaltimea ferestrei:
        //   glfwGetWindowSize(GetWindow(), &w, &h)).
    }

    void OnRender() override
    {
        glUseProgram(program);

        // TODO (cerinta 2): trimiteti uPosition (glUniform2f) si uPointSize (glUniform1f).
        // TODO (cerinta 3): trimiteti tabloul uColors (glUniform4fv cu count = 3) si uIndex (glUniform1i).
        // TODO (cerinta 5): desenati un sir de puncte: in bucla, schimbati uPosition si uIndex
        //                   si apelati glDrawArrays pentru fiecare punct.

        glDrawArrays(GL_POINTS, 0, 1);
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 2", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        // TODO (cerinta 2): ImGui::DragFloat2 pentru pozitie si ImGui::SliderFloat pentru dimensiune.
        // TODO (cerinta 3): ImGui::ColorEdit4 pentru cele 3 culori si ImGui::RadioButton pentru indice.
        // TODO (cerinta 4): afisati precizia (range si precision) pentru highp si mediump.
        // TODO (cerinta 5): un ImGui::Checkbox "Sir de puncte" si un ImGui::SliderInt pentru numarul lor.
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    GLuint program = 0;
};

int main()
{
    static Lab02 app;
    return app.Run();
}
