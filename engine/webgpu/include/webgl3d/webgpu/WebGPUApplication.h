#pragma once

#include "webgl3d/core/Input.h"
#include "webgl3d/webgpu/ImGuiRenderer.h"

#include <glm/vec3.hpp>
#include <webgpu/webgpu_cpp.h>

#include <string>

struct GLFWwindow;

namespace webgl3d {

struct WebGPUAppConfig {
    std::string title = "WebGL3D - WebGPU";
    glm::vec3 clearColor{0.1f, 0.1f, 0.12f};
    // true: interfata Dear ImGui (OnGui), desenata cu WebGPU peste imaginea cadrului (proiectele WebGPU).
    bool gui = false;
};

// Clasa de baza pentru laboratoarele WebGPU (L13, L14). Aceeasi idee ca Application:
//
//   class Lab13 : public webgl3d::WebGPUApplication {
//       void OnInit() override;                       // dupa ce avem Device()
//       void OnUpdate(float dt) override;             // logica, input
//       void OnRender(wgpu::CommandEncoder& encoder,   // comenzile de desenare ale cadrului
//                     const wgpu::TextureView& target) override;
//   };
//
//   int main() { static Lab13 app; return app.Run(); }
//
// Diferente fata de WebGL2:
//   - Nu exista "context curent" si stare globala: totul trece prin obiecte (device, queue, pipeline).
//   - Adapter-ul si device-ul se obtin asincron (promisiuni in JS). Run() le cere si apeleaza
//     OnInit() abia cand device-ul este gata, apoi porneste bucla de cadre.
//   - Fiecare cadru inregistreaza comenzi intr-un CommandEncoder, iar aplicatia le trimite
//     la GPU (queue.Submit) dupa OnRender. "target" este imaginea canvas-ului din acest cadru.
class WebGPUApplication {
public:
    explicit WebGPUApplication(WebGPUAppConfig config = {});
    virtual ~WebGPUApplication();

    WebGPUApplication(const WebGPUApplication&) = delete;
    WebGPUApplication& operator=(const WebGPUApplication&) = delete;

    // Cere adapter-ul si device-ul, apoi porneste bucla principala.
    int Run();
    void Quit();
    long long FrameCount() const { return frameCount; }

    const wgpu::Device& Device() const { return device; }
    // Adapter-ul ales (GetInfo: producatorul, tipul: placa video sau CPU, ca SwiftShader).
    const wgpu::Adapter& Adapter() const { return adapter; }
    const wgpu::Queue& Queue() const { return queue; }
    // Formatul texturii canvas-ului (de obicei BGRA8Unorm): pipeline-urile care deseneaza pe ecran il folosesc.
    wgpu::TextureFormat SurfaceFormat() const { return surfaceFormat; }

    Input& GetInput() { return input; }
    const Input& GetInput() const { return input; }
    GLFWwindow* GetWindow() const { return window; }

    int Width() const { return width; }
    int Height() const { return height; }
    float AspectRatio() const;
    double Time() const;
    const WebGPUAppConfig& Config() const { return config; }

protected:
    virtual void OnInit() {}
    virtual void OnUpdate(float /*deltaTime*/) {}
    virtual void OnRender(wgpu::CommandEncoder& /*encoder*/, const wgpu::TextureView& /*target*/) {}
    // Ferestrele ImGui ale cadrului (doar cu WebGPUAppConfig::gui = true); apelat dupa OnUpdate.
    virtual void OnGui() {}
    // Dupa redimensionarea canvas-ului (texturile de aceeasi dimensiune, ex. depth, se recreeaza aici).
    virtual void OnResize(int /*width*/, int /*height*/) {}
    virtual void OnShutdown() {}

    glm::vec3 clearColor;

private:
    void RequestAdapter();
    void RequestDevice();
    void Start();
    void ConfigureSurface();
    void Frame();

    static void MainLoop(void* app);

    WebGPUAppConfig config;
    GLFWwindow* window = nullptr;
    Input input;

    wgpu::Instance instance;
    wgpu::Surface surface;
    wgpu::Adapter adapter;
    wgpu::Device device;
    wgpu::Queue queue;
    wgpu::TextureFormat surfaceFormat = wgpu::TextureFormat::Undefined;

    int width = 0;
    int height = 0;
    bool running = false;
    bool quitRequested = false;
    double lastTime = 0.0;
    long long frameCount = 0;
    bool guiEnabled = false;
    webgpu::ImGuiRenderer guiRenderer;
};

} // namespace webgl3d
