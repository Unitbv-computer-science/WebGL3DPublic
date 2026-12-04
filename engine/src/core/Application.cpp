#include "webgl3d/core/Application.h"

#include "webgl3d/core/Log.h"
#include "webgl3d/gl/Debug.h"

#include <GLES3/gl3.h>
#include <GLFW/glfw3.h>
#include <GLFW/emscripten_glfw3.h>
#include <emscripten/emscripten.h>

#if WEBGL3D_WITH_IMGUI
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#endif

#include <algorithm>
#include <stdexcept>

namespace webgl3d {

namespace {

void GlfwErrorCallback(int code, const char* description)
{
    log::Error("GLFW ({}): {}", code, description);
}

} // namespace

Application::Application(AppConfig cfg)
    : clearColor(cfg.clearColor), config(std::move(cfg))
{
    glfwSetErrorCallback(GlfwErrorCallback);
    if (!glfwInit()) {
        throw std::runtime_error("glfwInit a esuat");
    }
    if (!CreateWindowAndContext()) {
        glfwTerminate();
        throw std::runtime_error("Nu am putut crea contextul WebGL2");
    }
    InitGui();
}

Application::~Application()
{
    ShutdownGui();
    if (window) {
        glfwDestroyWindow(window);
    }
    glfwTerminate();
}

bool Application::CreateWindowAndContext()
{
    // Fereastra GLFW este canvas-ul cu id-ul "canvas" din pagina HTML.
    // In portul GLFW pentru browser, versiunea contextului este versiunea WebGL:
    // 2.0 = WebGL2, adica OpenGL ES 3.0 si shadere "#version 300 es".
    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_SAMPLES, config.antialias ? 4 : 0);
    glfwWindowHint(GLFW_SCALE_FRAMEBUFFER, GLFW_TRUE); // ecrane HiDPI: framebuffer la rezolutia reala

    window = glfwCreateWindow(config.width, config.height, config.title.c_str(), nullptr, nullptr);
    if (!window) {
        log::Error("Browserul nu suporta WebGL2.");
        return false;
    }
    if (config.fillPage) {
        // Canvas-ul urmareste dimensiunea paginii (elementul "window").
        emscripten::glfw3::MakeCanvasResizable(window, "window");
    }

    glfwMakeContextCurrent(window);
    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);

    log::Info("{} | {} | {}",
              reinterpret_cast<const char*>(glGetString(GL_VERSION)),
              reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION)),
              reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

    UpdateFramebufferSize();
    input.Attach(window);
    return true;
}

void Application::UpdateFramebufferSize()
{
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
}

void Application::InitGui()
{
#if WEBGL3D_WITH_IMGUI
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::StyleColorsDark();
    // install_callbacks = true: ImGui inlantuie callback-urile noastre de input.
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 300 es");
    guiEnabled = true;
#endif
}

void Application::ShutdownGui()
{
#if WEBGL3D_WITH_IMGUI
    if (guiEnabled) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        guiEnabled = false;
    }
#endif
}

void Application::BeginGuiFrame()
{
#if WEBGL3D_WITH_IMGUI
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    input.guiWantsMouse = ImGui::GetIO().WantCaptureMouse;
    input.guiWantsKeyboard = ImGui::GetIO().WantCaptureKeyboard;
#endif
}

void Application::EndGuiFrame()
{
#if WEBGL3D_WITH_IMGUI
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
#endif
}

int Application::Run()
{
    try {
        OnInit();
    } catch (const std::exception& e) {
        log::Error("OnInit: {}", e.what());
        return 1;
    }

    lastTime = glfwGetTime();
    running = true;
    // fps = 0: browserul apeleaza Frame() la fiecare requestAnimationFrame (sincronizat cu ecranul).
    // simulate_infinite_loop = true: Run() nu se intoarce, deci obiectul aplicatiei ramane valid.
    emscripten_set_main_loop_arg(&Application::MainLoop, this, 0, true);
    return 0;
}

void Application::MainLoop(void* app)
{
    static_cast<Application*>(app)->Frame();
}

void Application::Frame()
{
    glfwPollEvents();
    input.AfterPollEvents();

    const double now = glfwGetTime();
    const float deltaTime = static_cast<float>(std::min(now - lastTime, 0.1));
    lastTime = now;

    BeginGuiFrame();

    if (input.WasKeyPressed(GLFW_KEY_ESCAPE)) {
        Quit();
    }

    OnUpdate(deltaTime);

    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    OnRender();
    OnGui();
    EndGuiFrame();
    gl::CheckErrors("cadru");

    ++frameCount;
    input.EndFrame();

    if (quitRequested && running) {
        running = false;
        OnShutdown();
        log::Info("Aplicatia s-a oprit (Esc). Reincarcati pagina pentru a porni din nou.");
        emscripten_cancel_main_loop();
    }
}

void Application::Quit()
{
    quitRequested = true;
}

float Application::AspectRatio() const
{
    return framebufferHeight > 0 ? static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight)
                                 : 1.0f;
}

double Application::Time() const
{
    return glfwGetTime();
}

void Application::FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (!app || width == 0 || height == 0) {
        return;
    }
    app->framebufferWidth = width;
    app->framebufferHeight = height;
    app->OnResize(width, height);
}

} // namespace webgl3d
