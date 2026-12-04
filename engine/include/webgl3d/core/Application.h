#pragma once

#include "webgl3d/core/Input.h"

#include <glm/vec3.hpp>
#include <string>

struct GLFWwindow;

namespace webgl3d {

struct AppConfig {
    std::string title = "WebGL3D";
    int width = 1280;
    int height = 720;
    // In browser fereastra este canvas-ul din pagina; implicit ocupa toata pagina
    // si se redimensioneaza odata cu ea. width/height sunt folosite doar daca fillPage = false.
    bool fillPage = true;
    bool antialias = true; // MSAA pentru canvas (atributul antialias al contextului WebGL2)
    glm::vec3 clearColor{0.1f, 0.1f, 0.12f};
};

// Clasa de baza pentru orice aplicatie (laborator).
//
// Mostenim din Application si suprascriem doar metodele de care avem nevoie:
//
//   class Lab01 : public webgl3d::Application {
//       void OnInit() override;            // o singura data, dupa crearea contextului OpenGL
//       void OnUpdate(float dt) override;  // la fiecare cadru: logica, input
//       void OnRender() override;          // la fiecare cadru: desenare
//       void OnGui() override;             // la fiecare cadru: ferestre ImGui
//   };
//
//   int main() { static Lab01 app; return app.Run(); }
//
// In browser bucla principala este condusa de requestAnimationFrame (emscripten_set_main_loop),
// deci Run() nu se intoarce: obiectul aplicatiei trebuie sa fie static (sau alocat dinamic).
class Application {
public:
    explicit Application(AppConfig config = {});
    virtual ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    // Porneste bucla principala (nu se intoarce in browser).
    int Run();
    // Opreste bucla de randare la sfarsitul cadrului curent.
    void Quit();
    // Numarul de cadre desenate de la pornire.
    long long FrameCount() const { return frameCount; }

    Input& GetInput() { return input; }
    const Input& GetInput() const { return input; }
    GLFWwindow* GetWindow() const { return window; }

    int Width() const { return framebufferWidth; }
    int Height() const { return framebufferHeight; }
    float AspectRatio() const;
    // Timpul (secunde) de la pornirea aplicatiei.
    double Time() const;
    const AppConfig& Config() const { return config; }

protected:
    virtual void OnInit() {}
    virtual void OnUpdate(float /*deltaTime*/) {}
    virtual void OnRender() {}
    virtual void OnGui() {}
    virtual void OnResize(int /*width*/, int /*height*/) {}
    virtual void OnShutdown() {}

    // Culoarea de fundal folosita la inceputul fiecarui cadru.
    glm::vec3 clearColor;

private:
    bool CreateWindowAndContext();
    void InitGui();
    void ShutdownGui();
    void BeginGuiFrame();
    void EndGuiFrame();
    void Frame();
    void UpdateFramebufferSize();

    static void MainLoop(void* app);
    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);

    AppConfig config;
    GLFWwindow* window = nullptr;
    Input input;
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    bool guiEnabled = false;
    bool running = false;
    bool quitRequested = false;
    double lastTime = 0.0;
    long long frameCount = 0;
};

} // namespace webgl3d
