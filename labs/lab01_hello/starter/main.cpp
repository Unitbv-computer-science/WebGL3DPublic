// Laborator 1 - Toolchain-ul si primul punct in WebGL2
//
// Codul de baza deseneaza un punct rosu in centrul canvas-ului, fara niciun buffer:
// pozitia este scrisa direct in vertex shader (ca in primul exemplu din seria WebGL2
// de la scriptfoundry, portat in C++). Rezolvati cerintele marcate cu TODO.
// Cerintele complete sunt in README.md din acest folder.
//
// Dupa ce modificati un shader, recompilati (cmake --build build/web) si reincarcati pagina:
// shaderele sunt impachetate in fisierul .data la build.

#include <webgl3d/webgl3d.h>

class Lab01 : public webgl3d::Application {
public:
    Lab01() : Application({.title = "Lab 1 - Hello WebGL2"}) {}

private:
    void OnInit() override
    {
        // Programul = vertex shader + fragment shader, compilate de driverul WebGL din browser.
        // Erorile de compilare apar in consola browserului (F12) si in caseta rosie din pagina.
        shader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/point.vert"),
                                     webgl3d::paths::Lab("shaders/point.frag"));

        // In WebGL2 (OpenGL ES 3.0) dimensiunea punctelor are o limita data de placa video.
        GLfloat range[2] = {0.0f, 0.0f};
        glGetFloatv(GL_ALIASED_POINT_SIZE_RANGE, range);
        maxPointSize = range[1];
        webgl3d::log::Info("Dimensiunea maxima a unui punct: {}", maxPointSize);

        // TODO (cerinta 3): aflati locatiile uniformelor uPointSize si uColor
        //                   (glGetUniformLocation) sau folositi shader.Set(...) in OnRender.
    }

    void OnUpdate(float /*deltaTime*/) override
    {
        // TODO (cerinta 5): actualizati timpul animatiei (de exemplu time += deltaTime).
    }

    void OnRender() override
    {
        shader.Use();

        // TODO (cerinta 3): trimiteti uPointSize si uColor catre shader.
        // TODO (cerinta 5): trimiteti uTime catre shader.

        // Un singur varf, fara atribute: vertex shader-ul ruleaza o data, iar
        // gl_Position si gl_PointSize vin direct din cod.
        // TODO (cerinta 4): desenati 5 varfuri (X din 5 puncte) cand scena aleasa este "X".
        glDrawArrays(GL_POINTS, 0, 1);
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 1", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::Text("Canvas: %d x %d", Width(), Height());
        ImGui::Text("Punct maxim: %.0f px", maxPointSize);
        // TODO (cerinta 2): un ImGui::ColorEdit3 care modifica 'clearColor' (culoarea de fundal).
        // TODO (cerinta 3): ImGui::SliderFloat pentru dimensiune si ImGui::ColorEdit3 pentru culoare.
        // TODO (cerintele 4-5): ImGui::RadioButton pentru scena (punct / X) si un checkbox pentru animatie.
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader shader;
    float maxPointSize = 0.0f;
};

int main()
{
    // static: in browser Run() nu se intoarce, iar bucla de randare foloseste obiectul in continuare.
    static Lab01 app;
    return app.Run();
}
