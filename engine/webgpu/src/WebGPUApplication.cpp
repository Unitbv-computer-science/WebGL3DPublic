#include "webgl3d/webgpu/WebGPUApplication.h"

#include "webgl3d/core/Log.h"
#include "webgl3d/webgpu/Utils.h"

#include <GLFW/glfw3.h>
#include <GLFW/emscripten_glfw3.h>
#include <emscripten/emscripten.h>

#if WEBGL3D_WITH_IMGUI
#include <imgui.h>
#include <imgui_impl_glfw.h>
#endif

#include <algorithm>
#include <stdexcept>

namespace webgl3d {

namespace {

void GlfwErrorCallback(int code, const char* description)
{
    log::Error("GLFW ({}): {}", code, description);
}

const char* ErrorTypeName(wgpu::ErrorType type)
{
    switch (type) {
    case wgpu::ErrorType::Validation: return "validare";
    case wgpu::ErrorType::OutOfMemory: return "memorie insuficienta";
    case wgpu::ErrorType::Internal: return "interna";
    default: return "necunoscuta";
    }
}

} // namespace

WebGPUApplication::WebGPUApplication(WebGPUAppConfig cfg)
    : clearColor(cfg.clearColor), config(std::move(cfg))
{
    glfwSetErrorCallback(GlfwErrorCallback);
    if (!glfwInit()) {
        throw std::runtime_error("glfwInit a esuat");
    }
    // GLFW_NO_API: GLFW nu creeaza context WebGL; canvas-ul va fi folosit de WebGPU.
    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_SCALE_FRAMEBUFFER, GLFW_TRUE);
    window = glfwCreateWindow(1280, 720, config.title.c_str(), nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        throw std::runtime_error("Nu am putut crea fereastra (canvas-ul)");
    }
    emscripten::glfw3::MakeCanvasResizable(window, "window");
    glfwSetWindowUserPointer(window, this);
    input.Attach(window);
}

WebGPUApplication::~WebGPUApplication()
{
#if WEBGL3D_WITH_IMGUI
    if (guiEnabled) {
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }
#endif
    if (window) {
        glfwDestroyWindow(window);
    }
    glfwTerminate();
}

float WebGPUApplication::AspectRatio() const
{
    return height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
}

double WebGPUApplication::Time() const
{
    return glfwGetTime();
}

int WebGPUApplication::Run()
{
    // 1. Instanta WebGPU (navigator.gpu) si suprafata de desenare (canvas-ul #canvas).
    wgpu::InstanceDescriptor instanceDesc{};
    instance = wgpu::CreateInstance(&instanceDesc);
    if (!instance) {
        log::Error("Browserul nu suporta WebGPU.");
        return 1;
    }
    wgpu::EmscriptenSurfaceSourceCanvasHTMLSelector canvas{};
    canvas.selector = "#canvas";
    wgpu::SurfaceDescriptor surfaceDesc{};
    surfaceDesc.nextInChain = &canvas;
    surface = instance.CreateSurface(&surfaceDesc);

    // 2. Adapter -> 3. Device -> Start(). Fiecare pas se termina intr-un callback.
    RequestAdapter();
    return 0;
}

void WebGPUApplication::RequestAdapter()
{
    wgpu::RequestAdapterOptions options{};
    options.compatibleSurface = surface;
    options.powerPreference = wgpu::PowerPreference::HighPerformance;
    instance.RequestAdapter(
        &options, wgpu::CallbackMode::AllowSpontaneous,
        [this](wgpu::RequestAdapterStatus status, wgpu::Adapter result, wgpu::StringView message) {
            if (status != wgpu::RequestAdapterStatus::Success) {
                log::Error("Nu am gasit un adapter WebGPU: {}", webgpu::ToString(message));
                return;
            }
            adapter = std::move(result);
            wgpu::AdapterInfo info;
            adapter.GetInfo(&info);
            log::Info("WebGPU | {} | {}", webgpu::ToString(info.vendor), webgpu::ToString(info.architecture));
            RequestDevice();
        });
}

void WebGPUApplication::RequestDevice()
{
    wgpu::DeviceDescriptor desc{};
    desc.label = "device";
    // Erorile de validare (pipeline gresit, buffer prea mic etc.) ajung aici, nu ca exceptii.
    desc.SetUncapturedErrorCallback(
        [](const wgpu::Device&, wgpu::ErrorType type, wgpu::StringView message) {
            log::Error("WebGPU (eroare {}): {}", ErrorTypeName(type), webgpu::ToString(message));
        });
    desc.SetDeviceLostCallback(
        wgpu::CallbackMode::AllowSpontaneous,
        [](const wgpu::Device&, wgpu::DeviceLostReason reason, wgpu::StringView message) {
            if (reason != wgpu::DeviceLostReason::Destroyed) {
                log::Error("Device WebGPU pierdut: {}", webgpu::ToString(message));
            }
        });
    adapter.RequestDevice(
        &desc, wgpu::CallbackMode::AllowSpontaneous,
        [this](wgpu::RequestDeviceStatus status, wgpu::Device result, wgpu::StringView message) {
            if (status != wgpu::RequestDeviceStatus::Success) {
                log::Error("Nu am putut crea device-ul WebGPU: {}", webgpu::ToString(message));
                return;
            }
            device = std::move(result);
            queue = device.GetQueue();
            Start();
        });
}

void WebGPUApplication::ConfigureSurface()
{
    glfwGetFramebufferSize(window, &width, &height);
    width = std::max(width, 1);
    height = std::max(height, 1);
    wgpu::SurfaceConfiguration surfaceConfig{};
    surfaceConfig.device = device;
    surfaceConfig.format = surfaceFormat;
    surfaceConfig.width = static_cast<uint32_t>(width);
    surfaceConfig.height = static_cast<uint32_t>(height);
    surfaceConfig.alphaMode = wgpu::CompositeAlphaMode::Opaque;
    surface.Configure(&surfaceConfig);
}

void WebGPUApplication::Start()
{
    wgpu::SurfaceCapabilities caps;
    surface.GetCapabilities(adapter, &caps);
    surfaceFormat = caps.formatCount > 0 ? caps.formats[0] : wgpu::TextureFormat::BGRA8Unorm;
    ConfigureSurface();

#if WEBGL3D_WITH_IMGUI
    if (config.gui) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::StyleColorsDark();
        ImGui_ImplGlfw_InitForOther(window, true); // inlantuie callback-urile de input ale engine-ului
        guiEnabled = true;
    }
#endif

    try {
        OnInit();
    } catch (const std::exception& e) {
        log::Error("OnInit: {}", e.what());
        return;
    }
    OnResize(width, height);
#if WEBGL3D_WITH_IMGUI
    // Dupa OnInit: aplicatia poate adauga fonturi; textura fontului se construieste aici.
    if (guiEnabled) guiRenderer.Init(device, surfaceFormat);
#endif

    lastTime = glfwGetTime();
    running = true;
    // Ca la Application: browserul apeleaza Frame() la fiecare requestAnimationFrame.
    // simulate_infinite_loop = false: suntem intr-un callback, nu in main().
    emscripten_set_main_loop_arg(&WebGPUApplication::MainLoop, this, 0, false);
}

void WebGPUApplication::MainLoop(void* app)
{
    static_cast<WebGPUApplication*>(app)->Frame();
}

void WebGPUApplication::Frame()
{
    glfwPollEvents();
    input.AfterPollEvents();

    int fbWidth = 0;
    int fbHeight = 0;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    if (fbWidth > 0 && fbHeight > 0 && (fbWidth != width || fbHeight != height)) {
        ConfigureSurface();
        OnResize(width, height);
    }

    const double now = glfwGetTime();
    const float deltaTime = static_cast<float>(std::min(now - lastTime, 0.1));
    lastTime = now;

    if (input.WasKeyPressed(GLFW_KEY_ESCAPE)) {
        Quit();
    }

#if WEBGL3D_WITH_IMGUI
    if (guiEnabled) {
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        input.guiWantsMouse = ImGui::GetIO().WantCaptureMouse;
        input.guiWantsKeyboard = ImGui::GetIO().WantCaptureKeyboard;
    }
#endif
    OnUpdate(deltaTime);
#if WEBGL3D_WITH_IMGUI
    if (guiEnabled) {
        OnGui();
        ImGui::Render();
    }
#endif

    // Imaginea canvas-ului pentru acest cadru.
    wgpu::SurfaceTexture surfaceTexture;
    surface.GetCurrentTexture(&surfaceTexture);
    if (surfaceTexture.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessOptimal &&
        surfaceTexture.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessSuboptimal) {
        input.EndFrame();
        return;
    }
    wgpu::TextureView target = surfaceTexture.texture.CreateView();

    wgpu::CommandEncoderDescriptor encoderDesc{};
    encoderDesc.label = "cadru";
    wgpu::CommandEncoder encoder = device.CreateCommandEncoder(&encoderDesc);
    OnRender(encoder, target);
#if WEBGL3D_WITH_IMGUI
    if (guiEnabled) guiRenderer.Render(ImGui::GetDrawData(), encoder, target);
#endif
    wgpu::CommandBuffer commands = encoder.Finish();
    queue.Submit(1, &commands);
    // In browser nu apelam surface.Present(): canvas-ul se afiseaza singur la sfarsitul cadrului.

    ++frameCount;
    input.EndFrame();

    if (quitRequested && running) {
        running = false;
        OnShutdown();
        log::Info("Aplicatia s-a oprit (Esc). Reincarcati pagina pentru a porni din nou.");
        emscripten_cancel_main_loop();
    }
}

void WebGPUApplication::Quit()
{
    quitRequested = true;
}

} // namespace webgl3d
