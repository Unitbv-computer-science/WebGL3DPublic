// Aplicatia WebGPU: simularea in compute shader (galaxie.wgsl), stelele desenate din acelasi storage buffer
// (stele.wgsl), fundalul si planeta cu inele (scena.wgsl), tone mapping-ul (post.wgsl).

#include "Galaxy.h"

#include <proiect/Common.h>
#include <webgl3d/webgpu.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace webgl3d;
using galaxie::Star;

namespace {

constexpr wgpu::TextureFormat kHdrFormat = wgpu::TextureFormat::RGBA16Float;
constexpr wgpu::TextureFormat kDepthFormat = wgpu::TextureFormat::Depth32Float;
constexpr std::uint32_t kShadowSize = 2048;
constexpr int kMaxSubsteps = 8;
constexpr std::size_t kSimStride = 256; // offset-urile dinamice din uniform buffer: multiplu de 256

// Uniformele cadrului (aceeasi structura ca Frame din shadere).
struct FrameData {
    glm::mat4 view, proj, viewProj, invViewProj, lightViewProj;
    glm::vec4 camPos;     // xyz, timpul
    glm::vec4 lightDir;   // directia spre lumina, intensitatea
    glm::vec4 lightColor; // culoarea, lumina ambientala
    glm::vec4 screen;     // latime, inaltime, raza minima a stelelor (px), luminozitatea cerului
    glm::vec4 kindSize;
    glm::vec4 kindLight;
    glm::vec4 starParams; // marimea, intensitatea, culoarea dupa viteza, 0
};

struct ObjectData {
    glm::mat4 model;
    glm::vec4 params;
};

struct PostData {
    glm::vec2 texel;
    float threshold, strength, exposure, horizontal, pad0, pad1;
};

// ---------------------------------------------------------------------------------------------
// Utilitare WebGPU

wgpu::ShaderModule LoadModule(const wgpu::Device& device, const std::string& path)
{
    const std::string code = paths::ReadTextFile(path);
    wgpu::ShaderSourceWGSL wgsl{};
    wgsl.code = code.c_str();
    wgpu::ShaderModuleDescriptor desc{};
    desc.nextInChain = &wgsl;
    desc.label = path.c_str();
    return device.CreateShaderModule(&desc);
}

wgpu::Buffer MakeBuffer(const wgpu::Device& device, std::size_t size, wgpu::BufferUsage usage, const char* label,
                        const void* data = nullptr)
{
    wgpu::BufferDescriptor desc{};
    desc.label = label;
    desc.size = webgpu::AlignTo(size, 4);
    desc.usage = usage | wgpu::BufferUsage::CopyDst;
    wgpu::Buffer b = device.CreateBuffer(&desc);
    if (data) device.GetQueue().WriteBuffer(b, 0, data, size);
    return b;
}

wgpu::Texture MakeTexture(const wgpu::Device& device, std::uint32_t w, std::uint32_t h, wgpu::TextureFormat format,
                          wgpu::TextureUsage usage, const char* label)
{
    wgpu::TextureDescriptor desc{};
    desc.label = label;
    desc.size = {w, h, 1};
    desc.format = format;
    desc.usage = usage;
    return device.CreateTexture(&desc);
}

wgpu::Texture LoadTexture(const wgpu::Device& device, const std::string& path, bool flip)
{
    const gl::Image image = gl::ReadImage(path, 4, flip);
    const auto w = static_cast<std::uint32_t>(image.width), h = static_cast<std::uint32_t>(image.height);
    wgpu::Texture t = MakeTexture(device, w, h, wgpu::TextureFormat::RGBA8Unorm,
                                  wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst, path.c_str());
    wgpu::TexelCopyTextureInfo dst{};
    dst.texture = t;
    wgpu::TexelCopyBufferLayout layout{};
    layout.bytesPerRow = w * 4;
    layout.rowsPerImage = h;
    const wgpu::Extent3D size{w, h, 1};
    device.GetQueue().WriteTexture(&dst, image.pixels.data(), image.pixels.size(), &layout, &size);
    log::Info("Textura {} ({}x{})", path, w, h);
    return t;
}

// Intrarile unui bind group layout
wgpu::BindGroupLayoutEntry UniformEntry(std::uint32_t binding, wgpu::ShaderStage vis, bool dynamic = false, std::uint64_t size = 0)
{
    wgpu::BindGroupLayoutEntry e{};
    e.binding = binding;
    e.visibility = vis;
    e.buffer.type = wgpu::BufferBindingType::Uniform;
    e.buffer.hasDynamicOffset = dynamic;
    e.buffer.minBindingSize = size;
    return e;
}
wgpu::BindGroupLayoutEntry StorageEntry(std::uint32_t binding, wgpu::ShaderStage vis, bool readOnly)
{
    wgpu::BindGroupLayoutEntry e{};
    e.binding = binding;
    e.visibility = vis;
    e.buffer.type = readOnly ? wgpu::BufferBindingType::ReadOnlyStorage : wgpu::BufferBindingType::Storage;
    return e;
}
wgpu::BindGroupLayoutEntry TextureEntry(std::uint32_t binding, wgpu::ShaderStage vis,
                                        wgpu::TextureSampleType type = wgpu::TextureSampleType::Float)
{
    wgpu::BindGroupLayoutEntry e{};
    e.binding = binding;
    e.visibility = vis;
    e.texture.sampleType = type;
    e.texture.viewDimension = wgpu::TextureViewDimension::e2D;
    return e;
}
wgpu::BindGroupLayoutEntry SamplerEntry(std::uint32_t binding, wgpu::ShaderStage vis,
                                        wgpu::SamplerBindingType type = wgpu::SamplerBindingType::Filtering)
{
    wgpu::BindGroupLayoutEntry e{};
    e.binding = binding;
    e.visibility = vis;
    e.sampler.type = type;
    return e;
}

wgpu::BindGroupLayout MakeLayout(const wgpu::Device& device, const std::vector<wgpu::BindGroupLayoutEntry>& entries, const char* label)
{
    wgpu::BindGroupLayoutDescriptor desc{};
    desc.label = label;
    desc.entryCount = entries.size();
    desc.entries = entries.data();
    return device.CreateBindGroupLayout(&desc);
}

wgpu::PipelineLayout MakePipelineLayout(const wgpu::Device& device, const std::vector<wgpu::BindGroupLayout>& layouts)
{
    wgpu::PipelineLayoutDescriptor desc{};
    desc.bindGroupLayoutCount = layouts.size();
    desc.bindGroupLayouts = layouts.data();
    return device.CreatePipelineLayout(&desc);
}

// Un element al unui bind group: buffer, textura sau sampler.
struct Bind {
    std::uint32_t binding;
    wgpu::Buffer buffer = nullptr;
    std::uint64_t size = 0;
    wgpu::TextureView view = nullptr;
    wgpu::Sampler sampler = nullptr;
};

wgpu::BindGroup MakeGroup(const wgpu::Device& device, const wgpu::BindGroupLayout& layout, const std::vector<Bind>& binds)
{
    std::vector<wgpu::BindGroupEntry> entries(binds.size());
    for (std::size_t i = 0; i < binds.size(); ++i) {
        entries[i].binding = binds[i].binding;
        if (binds[i].buffer) {
            entries[i].buffer = binds[i].buffer;
            entries[i].size = binds[i].size ? binds[i].size : binds[i].buffer.GetSize();
        }
        entries[i].textureView = binds[i].view;
        entries[i].sampler = binds[i].sampler;
    }
    wgpu::BindGroupDescriptor desc{};
    desc.layout = layout;
    desc.entryCount = entries.size();
    desc.entries = entries.data();
    return device.CreateBindGroup(&desc);
}

struct GpuMesh {
    wgpu::Buffer vertices, indices;
    std::uint32_t indexCount = 0;

    void Create(const wgpu::Device& device, const MeshData& data, const char* label)
    {
        vertices = MakeBuffer(device, data.vertices.size() * sizeof(Vertex), wgpu::BufferUsage::Vertex, label, data.vertices.data());
        indices = MakeBuffer(device, data.indices.size() * sizeof(std::uint32_t), wgpu::BufferUsage::Index, label, data.indices.data());
        indexCount = static_cast<std::uint32_t>(data.indices.size());
    }
    void Draw(const wgpu::RenderPassEncoder& pass) const
    {
        pass.SetVertexBuffer(0, vertices);
        pass.SetIndexBuffer(indices, wgpu::IndexFormat::Uint32);
        pass.DrawIndexed(indexCount);
    }
};

// Inelul planetei: o coroana circulara in planul XZ; u = pozitia pe raza (0 interior, 1 exterior).
MeshData Ring(float inner, float outer, int segments)
{
    MeshData m;
    for (int i = 0; i <= segments; ++i) {
        const float a = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
        const glm::vec3 d(std::cos(a), 0.0f, std::sin(a));
        Vertex vi, vo;
        vi.position = d * inner;
        vo.position = d * outer;
        vi.normal = vo.normal = glm::vec3(0.0f, 1.0f, 0.0f);
        vi.texCoords = glm::vec2(0.0f, 0.0f);
        vo.texCoords = glm::vec2(1.0f, 0.0f);
        m.vertices.push_back(vi);
        m.vertices.push_back(vo);
    }
    for (int i = 0; i < segments; ++i) {
        const auto b = static_cast<std::uint32_t>(i * 2);
        m.indices.insert(m.indices.end(), {b, b + 1, b + 3, b, b + 3, b + 2});
    }
    return m;
}

const char* const kViewNames[] = {"Galaxia (orbita)", "De pe planeta"};
const int kCounts[] = {16384, 65536, 262144, 524288, 1048576, 2097152};
const char* const kCountNames[] = {"16 K", "64 K", "256 K", "512 K", "1 M", "2 M"};

} // namespace

// ---------------------------------------------------------------------------------------------

class GalaxyGPU : public WebGPUApplication {
public:
    GalaxyGPU() : WebGPUApplication({.title = "Proiect 21 - Galaxie cu 1 milion de stele (WebGPU)", .clearColor = {0, 0, 0}, .gui = true}) {}

private:
    void OnInit() override
    {
        const wgpu::Device& device = Device();
        wgpu::AdapterInfo info;
        Adapter().GetInfo(&info);
        software = info.adapterType == wgpu::AdapterType::CPU;
        countIndex = software ? 2 : 4; // pe un adapter software (SwiftShader, fara placa video): 256 K stele
        log::Info("Adapter: {} ({})", webgpu::ToString(info.description), software ? "software" : "placa video");

        // Texturile si sampler-ele
        skyTexture = LoadTexture(device, proiect::Asset("cer.png"), false);
        planetTexture = LoadTexture(device, proiect::Asset("planeta.png"), true);
        ringTexture = LoadTexture(device, proiect::Asset("inele.png"), false);
        colorTexture = LoadTexture(device, proiect::Asset("stele.png"), false);
        wgpu::SamplerDescriptor sd{};
        sd.magFilter = wgpu::FilterMode::Linear;
        sd.minFilter = wgpu::FilterMode::Linear;
        sd.addressModeU = wgpu::AddressMode::Repeat;
        linearSampler = device.CreateSampler(&sd);
        sd.addressModeU = wgpu::AddressMode::ClampToEdge;
        clampSampler = device.CreateSampler(&sd);
        sd.compare = wgpu::CompareFunction::LessEqual;
        shadowSampler = device.CreateSampler(&sd);

        frameBuffer = MakeBuffer(device, sizeof(FrameData), wgpu::BufferUsage::Uniform, "cadru");
        shadowFrameBuffer = MakeBuffer(device, sizeof(FrameData), wgpu::BufferUsage::Uniform, "cadru umbre");
        simBuffer = MakeBuffer(device, kSimStride * kMaxSubsteps, wgpu::BufferUsage::Uniform, "simulare");
        planetBuffer = MakeBuffer(device, sizeof(ObjectData), wgpu::BufferUsage::Uniform, "planeta");
        ringBuffer = MakeBuffer(device, sizeof(ObjectData), wgpu::BufferUsage::Uniform, "inele");
        postBuffer = MakeBuffer(device, sizeof(PostData), wgpu::BufferUsage::Uniform, "post");

        planetMesh.Create(device, geometry::Sphere(1.0f, 96, 48), "planeta");
        ringMesh.Create(device, Ring(kRingInner, kRingOuter, 160), "inele");
        // harta de umbre: legata deja in shader (scena.wgsl), dar inca nedesenata (cerintele comune)
        shadowMap = MakeTexture(device, kShadowSize, kShadowSize, kDepthFormat,
                                wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::TextureBinding, "harta de umbre");
        shadowView = shadowMap.CreateView();

        CreatePipelines();

        planetGroup = MakeGroup(device, objectLayout, {{0, planetBuffer}, {1, nullptr, 0, planetTexture.CreateView()}, {2, nullptr, 0, nullptr, linearSampler}});
        ringGroup = MakeGroup(device, objectLayout, {{0, ringBuffer}, {1, nullptr, 0, ringTexture.CreateView()}, {2, nullptr, 0, nullptr, clampSampler}});
        sceneGroup = MakeGroup(device, sceneLayout, {{0, frameBuffer}, {1, nullptr, 0, skyTexture.CreateView()}, {2, nullptr, 0, shadowView},
                                                     {3, nullptr, 0, nullptr, shadowSampler}, {4, nullptr, 0, nullptr, linearSampler}});

        audio.Init();
        sounds.space = audio.Load(proiect::Asset("sunete/spatiu.wav"));
        sounds.whoosh = audio.Load(proiect::Asset("sunete/zbor.wav"));
        sounds.click = audio.Load(proiect::Asset("sunete/click.wav"));
        sounds.start = audio.Load(proiect::Asset("sunete/start.wav"));
        audio.Play(sounds.space, 0.35f, 1.0f, true);

        camera.fovDegrees = 55.0f;
        camera.nearPlane = 0.05f;
        camera.farPlane = 2000.0f;
        Rebuild();
        SetView(view, true);
    }

    // ---------------------------------------------------------------------------------------------
    // Pipeline-urile

    void CreatePipelines()
    {
        const wgpu::Device& device = Device();
        using S = wgpu::ShaderStage;
        const S vf = S::Vertex | S::Fragment;

        // simularea
        simLayout = MakeLayout(device, {UniformEntry(0, S::Compute, true, sizeof(galaxie::GpuSim)), StorageEntry(1, S::Compute, true),
                                        StorageEntry(2, S::Compute, false)}, "simulare");
        const wgpu::ShaderModule sim = LoadModule(device, paths::Lab("shaders/galaxie.wgsl"));
        const wgpu::PipelineLayout simPipelineLayout = MakePipelineLayout(device, {simLayout});
        wgpu::ComputePipelineDescriptor simDesc{};
        simDesc.label = "cs_main";
        simDesc.layout = simPipelineLayout;
        simDesc.compute.module = sim;
        simDesc.compute.entryPoint = "cs_main";
        simPipeline = device.CreateComputePipeline(&simDesc);

        // stelele: test de adancime fara scriere (planeta le acopera)
        starLayout = MakeLayout(device, {UniformEntry(0, vf), StorageEntry(1, S::Vertex, true), TextureEntry(2, S::Vertex),
                                         SamplerEntry(3, S::Vertex)}, "stele");
        {
            const wgpu::ShaderModule m = LoadModule(device, paths::Lab("shaders/stele.wgsl"));
            // TODO (cerinta 3): blending aditiv: fiecare stea adauga lumina peste ce e deja in textura HDR
            // (wgpu::BlendState: culoarea = sursa * One + destinatia * One), ca pentru particulele din lab11.
            const wgpu::BlendState* blend = nullptr;
            starPipeline = RenderPipeline(m, "vs_main", "fs_main", MakePipelineLayout(device, {starLayout}), {}, kHdrFormat, blend,
                                          wgpu::CompareFunction::Less, false, wgpu::CullMode::None, "stele");
        }

        // scena: cerul, planeta, inelele, harta de umbre
        sceneLayout = MakeLayout(device, {UniformEntry(0, vf), TextureEntry(1, S::Fragment), TextureEntry(2, S::Fragment, wgpu::TextureSampleType::Depth),
                                          SamplerEntry(3, S::Fragment, wgpu::SamplerBindingType::Comparison), SamplerEntry(4, S::Fragment)}, "scena");
        objectLayout = MakeLayout(device, {UniformEntry(0, vf), TextureEntry(1, S::Fragment), SamplerEntry(2, S::Fragment)}, "obiect");
        shadowLayout = MakeLayout(device, {UniformEntry(0, S::Vertex)}, "cadru umbre");
        const wgpu::ShaderModule scene = LoadModule(device, paths::Lab("shaders/scena.wgsl"));
        static std::array<wgpu::VertexAttribute, 3> attributes{};
        attributes[0] = {.format = wgpu::VertexFormat::Float32x3, .offset = offsetof(Vertex, position), .shaderLocation = 0};
        attributes[1] = {.format = wgpu::VertexFormat::Float32x3, .offset = offsetof(Vertex, normal), .shaderLocation = 1};
        attributes[2] = {.format = wgpu::VertexFormat::Float32x2, .offset = offsetof(Vertex, texCoords), .shaderLocation = 2};
        wgpu::VertexBufferLayout vertexLayout{};
        vertexLayout.arrayStride = sizeof(Vertex);
        vertexLayout.attributeCount = attributes.size();
        vertexLayout.attributes = attributes.data();

        skyPipeline = RenderPipeline(scene, "vs_sky", "fs_sky", MakePipelineLayout(device, {sceneLayout}), {}, kHdrFormat, nullptr,
                                     wgpu::CompareFunction::Always, false, wgpu::CullMode::None, "cer");
        const wgpu::PipelineLayout objectPipelineLayout = MakePipelineLayout(device, {sceneLayout, objectLayout});
        planetPipeline = RenderPipeline(scene, "vs_object", "fs_planet", objectPipelineLayout, {vertexLayout}, kHdrFormat, nullptr,
                                        wgpu::CompareFunction::Less, true, wgpu::CullMode::Back, "planeta");
        wgpu::BlendState alpha{};
        alpha.color = {wgpu::BlendOperation::Add, wgpu::BlendFactor::SrcAlpha, wgpu::BlendFactor::OneMinusSrcAlpha};
        alpha.alpha = {wgpu::BlendOperation::Add, wgpu::BlendFactor::One, wgpu::BlendFactor::OneMinusSrcAlpha};
        ringPipeline = RenderPipeline(scene, "vs_object", "fs_ring", objectPipelineLayout, {vertexLayout}, kHdrFormat, &alpha,
                                      wgpu::CompareFunction::Less, false, wgpu::CullMode::None, "inele");
        // TODO (cerintele comune): pipeline-ul hartii de umbre: doar adancime (fara tinta de culoare,
        // wgpu::TextureFormat::Undefined in RenderPipeline), cu layout-ul {shadowLayout, objectLayout} si shaderele
        // vs_shadow / fs_shadow (de scris in scena.wgsl).

        // post-procesarea
        postLayout = MakeLayout(device, {UniformEntry(0, S::Fragment), TextureEntry(1, S::Fragment), TextureEntry(2, S::Fragment),
                                         SamplerEntry(3, S::Fragment)}, "post");
        const wgpu::ShaderModule post = LoadModule(device, paths::Lab("shaders/post.wgsl"));
        const wgpu::PipelineLayout postPipelineLayout = MakePipelineLayout(device, {postLayout});
        composePipeline = RenderPipeline(post, "vs_full", "fs_compose", postPipelineLayout, {}, SurfaceFormat(), nullptr,
                                         wgpu::CompareFunction::Undefined, false, wgpu::CullMode::None, "compunere");
    }

    // format = Undefined: fara tinta de culoare (doar adancime); depth = Undefined: fara depth buffer.
    wgpu::RenderPipeline RenderPipeline(const wgpu::ShaderModule& module, const char* vs, const char* fs, const wgpu::PipelineLayout& layout,
                                        std::vector<wgpu::VertexBufferLayout> buffers, wgpu::TextureFormat format, const wgpu::BlendState* blend,
                                        wgpu::CompareFunction depth, bool depthWrite, wgpu::CullMode cull, const char* label)
    {
        wgpu::ColorTargetState target{};
        target.format = format;
        target.blend = blend;
        wgpu::FragmentState fragment{};
        fragment.module = module;
        fragment.entryPoint = fs;
        fragment.targetCount = format == wgpu::TextureFormat::Undefined ? 0 : 1;
        fragment.targets = &target;
        wgpu::DepthStencilState ds{};
        ds.format = kDepthFormat;
        ds.depthWriteEnabled = depthWrite ? wgpu::OptionalBool::True : wgpu::OptionalBool::False;
        ds.depthCompare = depth;
        wgpu::RenderPipelineDescriptor desc{};
        desc.label = label;
        desc.layout = layout;
        desc.vertex.module = module;
        desc.vertex.entryPoint = vs;
        desc.vertex.bufferCount = buffers.size();
        desc.vertex.buffers = buffers.data();
        desc.fragment = &fragment;
        desc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
        desc.primitive.cullMode = cull;
        desc.primitive.frontFace = wgpu::FrontFace::CCW;
        if (depth != wgpu::CompareFunction::Undefined) desc.depthStencil = &ds;
        return Device().CreateRenderPipeline(&desc);
    }

    // Texturile de dimensiunea ecranului (HDR, adancime), cu bind group-ul compunerii.
    void OnResize(int w, int h) override
    {
        const wgpu::Device& device = Device();
        const auto W = static_cast<std::uint32_t>(w), H = static_cast<std::uint32_t>(h);
        const auto rt = wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::TextureBinding;
        hdr = MakeTexture(device, W, H, kHdrFormat, rt, "hdr");
        depth = MakeTexture(device, W, H, kDepthFormat, wgpu::TextureUsage::RenderAttachment, "adancime");
        hdrView = hdr.CreateView();
        depthView = depth.CreateView();
        // a doua textura (binding 2) e pentru bloom (extindere): deocamdata tot imaginea HDR, cu taria 0
        composeGroup = MakeGroup(device, postLayout, {{0, postBuffer}, {1, nullptr, 0, hdrView}, {2, nullptr, 0, hdrView},
                                                      {3, nullptr, 0, nullptr, clampSampler}});
    }

    // ---------------------------------------------------------------------------------------------
    // Galaxiile: stelele noi in buffer-ele de simulare (doua, "ping-pong": un pas citeste din unul si scrie in celalalt)

    int StarCount() const { return kCounts[countIndex]; }

    void Rebuild()
    {
        const wgpu::Device& device = Device();
        const int count = StarCount();
        std::vector<Star> stars = model.Build(scenario, params, count, seed);
        const std::size_t bytes = stars.size() * sizeof(Star);
        for (int i = 0; i < 2; ++i)
            starBuffers[i] = MakeBuffer(device, bytes, wgpu::BufferUsage::Storage, i == 0 ? "stele A" : "stele B", stars.data());
        for (int i = 0; i < 2; ++i) {
            simGroups[i] = MakeGroup(device, simLayout, {{0, simBuffer, sizeof(galaxie::GpuSim)}, {1, starBuffers[i]}, {2, starBuffers[1 - i]}});
            starGroups[i] = MakeGroup(device, starLayout, {{0, frameBuffer}, {1, starBuffers[i]}, {2, nullptr, 0, colorTexture.CreateView()},
                                                           {3, nullptr, 0, nullptr, clampSampler}});
        }
        current = 0;
        starsInBuffer = count;
        log::Info("{} stele", count);
    }

    // ---------------------------------------------------------------------------------------------
    // Camera

    void SetView(int v, bool instant)
    {
        view = v;
        if (v == 1) { // din spatele planetei, spre centrul galaxiei: planeta in prim-plan, jos
            const glm::vec3 away = glm::normalize(kPlanetPos), side = glm::normalize(glm::cross(away, glm::vec3(0, 1, 0)));
            const glm::vec3 d = kPlanetPos + away * 13.0f + glm::vec3(0.0f, 4.0f, 0.0f) + side * 7.0f;
            goal = {std::atan2(d.x, d.z), std::asin(d.y / glm::length(d)), glm::length(d)};
        } else {
            goal = {-0.9f, 0.6f, 46.0f};
        }
        if (instant) orbit = goal;
        else audio.Play(sounds.whoosh, 0.5f);
    }

    glm::vec3 ViewTarget() const
    {
        return model.Center();
    }

    void UpdateCamera(float dt)
    {
        const Input& in = GetInput();
        if (!in.GuiWantsMouse()) {
            if (in.IsMouseDown(GLFW_MOUSE_BUTTON_LEFT)) {
                goal.x -= in.MouseDelta().x * 0.005f;
                goal.y = glm::clamp(goal.y + in.MouseDelta().y * 0.004f, -1.45f, 1.45f);
            }
            goal.z = glm::clamp(goal.z * std::pow(0.9f, in.ScrollDelta().y), 2.0f, 400.0f);
        }
        if (!in.GuiWantsKeyboard()) {
            if (in.IsKeyDown(GLFW_KEY_A) || in.IsKeyDown(GLFW_KEY_LEFT)) goal.x -= dt;
            if (in.IsKeyDown(GLFW_KEY_D) || in.IsKeyDown(GLFW_KEY_RIGHT)) goal.x += dt;
            if (in.IsKeyDown(GLFW_KEY_W) || in.IsKeyDown(GLFW_KEY_UP)) goal.z *= 1.0f - dt;
            if (in.IsKeyDown(GLFW_KEY_S) || in.IsKeyDown(GLFW_KEY_DOWN)) goal.z *= 1.0f + dt;
        }
        if (autoRotate && view != 1) goal.x += dt * 0.03f;
        const float k = 1.0f - std::exp(-dt * 5.0f);
        orbit += (goal - orbit) * k;
        target += (ViewTarget() - target) * (1.0f - std::exp(-dt * 3.0f));
        const glm::vec3 dir(std::cos(orbit.y) * std::sin(orbit.x), std::sin(orbit.y), std::cos(orbit.y) * std::cos(orbit.x));
        camera.SetPosition(target + dir * orbit.z);
        camera.LookAt(target);
    }

    // ---------------------------------------------------------------------------------------------

    void OnUpdate(float dt) override
    {
        const Input& in = GetInput();
        frameTime = dt;
        clock += dt;
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_SPACE)) paused = !paused;
            if (in.WasKeyPressed(GLFW_KEY_R)) { Rebuild(); audio.Play(sounds.start, 0.5f); }
            if (in.WasKeyPressed(GLFW_KEY_V)) SetView(1 - view, false);
            if (in.WasKeyPressed(GLFW_KEY_M)) audio.SetMuted(!audio.Muted());
        }
        if (starsInBuffer != StarCount()) Rebuild();

        // pasii simularii din acest cadru (cel mult 8): nucleele pe CPU, uniformele fiecarui pas in buffer
        substeps = 0;
        if (!paused) {
            const float span = std::min(dt, 0.05f) * simSpeed;
            substeps = std::clamp(static_cast<int>(std::ceil(span / maxStep)), 1, kMaxSubsteps);
            const float h = span / static_cast<float>(substeps);
            std::array<std::uint8_t, kSimStride * kMaxSubsteps> data{};
            for (int s = 0; s < substeps; ++s) {
                const galaxie::GpuSim g = model.Gpu(h, starsInBuffer);
                std::memcpy(data.data() + s * kSimStride, &g, sizeof g);
                model.Step(h);
            }
            Queue().WriteBuffer(simBuffer, 0, data.data(), kSimStride * static_cast<std::size_t>(substeps));
        }

        UpdateCamera(dt);
        audio.SetListener(camera);
        WriteFrame();
    }

    void WriteFrame()
    {
        const float aspect = AspectRatio();
        const glm::mat4 proj = webgpu::DepthZeroToOne() * camera.ProjectionMatrix(aspect);
        const glm::mat4 viewM = camera.ViewMatrix();
        const glm::vec3 lightDir = glm::normalize(model.Center() - kPlanetPos);

        FrameData f{};
        f.view = viewM;
        f.proj = proj;
        f.viewProj = proj * viewM;
        f.invViewProj = glm::inverse(f.viewProj);
        // TODO (cerintele comune): lumina vine de la galaxie (directionala, lightDir): matricea luminii pentru harta
        // de umbre = proiectie ortografica in jurul planetei si a inelelor (glm::ortho, corectata cu DepthZeroToOne)
        // * lookAt dinspre lumina spre planeta.
        f.lightViewProj = glm::mat4(1.0f);
        f.camPos = glm::vec4(camera.Position(), static_cast<float>(clock));
        f.lightDir = glm::vec4(lightDir, lightIntensity);
        f.lightColor = glm::vec4(1.0f, 0.9f, 0.78f, 0.04f);
        f.screen = glm::vec4(static_cast<float>(Width()), static_cast<float>(Height()), minPixels, skyBrightness);
        f.kindSize = glm::vec4(0.05f, 0.04f, 0.06f, 0.9f);
        f.kindLight = glm::vec4(0.55f, 0.55f, 1.3f, 0.035f);
        // intensitatea pe stea scade cand sunt mai multe stele (galaxia are aceeasi luminozitate totala)
        const float density = 1048576.0f / static_cast<float>(std::max(starsInBuffer, 1));
        f.starParams = glm::vec4(starSize, starBrightness * std::pow(density, 0.85f), 0.0f, 0.0f);
        Queue().WriteBuffer(frameBuffer, 0, &f, sizeof f);

        // planeta (inclinata, se roteste incet) si inelele, in acelasi plan ecuatorial
        const glm::mat4 tilt = glm::rotate(glm::translate(glm::mat4(1.0f), kPlanetPos), glm::radians(24.0f), glm::vec3(0.3f, 0.0f, 1.0f));
        ObjectData planet{glm::scale(glm::rotate(tilt, static_cast<float>(clock) * 0.05f, glm::vec3(0, 1, 0)), glm::vec3(kPlanetRadius)),
                          glm::vec4(0.0f)};
        ObjectData ring{glm::scale(tilt, glm::vec3(kPlanetRadius)), glm::vec4(1.0f, 0.0f, 0.0f, 0.0f)};
        Queue().WriteBuffer(planetBuffer, 0, &planet, sizeof planet);
        Queue().WriteBuffer(ringBuffer, 0, &ring, sizeof ring);
    }

    // ---------------------------------------------------------------------------------------------

    void OnRender(wgpu::CommandEncoder& encoder, const wgpu::TextureView& target) override
    {
        // 1. Simularea: cate un dispatch pentru fiecare pas, alternand buffer-ele (A -> B, B -> A)
        if (substeps > 0) {
            wgpu::ComputePassEncoder pass = encoder.BeginComputePass();
            pass.SetPipeline(simPipeline);
            const auto groups = static_cast<std::uint32_t>((starsInBuffer + 255) / 256);
            for (int s = 0; s < substeps; ++s) {
                const auto offset = static_cast<std::uint32_t>(s * kSimStride);
                pass.SetBindGroup(0, simGroups[current], 1, &offset);
                pass.DispatchWorkgroups(groups);
                current = 1 - current;
            }
            pass.End();
        }

        // 2. TODO (cerintele comune): harta de umbre a planetei si a inelelor: un render pass doar cu adancime
        // (shadowView), cu pipeline-ul umbrelor; planeta (planetGroup) si inelele (ringGroup).

        // 3. Scena in textura HDR: cerul, planeta, stelele (aditiv), inelele (transparente)
        {
            wgpu::RenderPassColorAttachment color{};
            color.view = hdrView;
            color.loadOp = wgpu::LoadOp::Clear;
            color.storeOp = wgpu::StoreOp::Store;
            color.clearValue = {0.0, 0.0, 0.0, 1.0};
            wgpu::RenderPassDepthStencilAttachment d{};
            d.view = depthView;
            d.depthLoadOp = wgpu::LoadOp::Clear;
            d.depthStoreOp = wgpu::StoreOp::Discard;
            d.depthClearValue = 1.0f;
            wgpu::RenderPassDescriptor desc{};
            desc.label = "scena";
            desc.colorAttachmentCount = 1;
            desc.colorAttachments = &color;
            desc.depthStencilAttachment = &d;
            wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&desc);
            pass.SetPipeline(skyPipeline);
            pass.SetBindGroup(0, sceneGroup);
            pass.Draw(3);
            if (showPlanet) {
                pass.SetPipeline(planetPipeline);
                pass.SetBindGroup(0, sceneGroup);
                pass.SetBindGroup(1, planetGroup);
                planetMesh.Draw(pass);
            }
            pass.SetPipeline(starPipeline);
            pass.SetBindGroup(0, starGroups[current]);
            pass.Draw(6, static_cast<std::uint32_t>(starsInBuffer));
            if (showPlanet) {
                pass.SetPipeline(ringPipeline);
                pass.SetBindGroup(0, sceneGroup);
                pass.SetBindGroup(1, ringGroup);
                ringMesh.Draw(pass);
            }
            pass.End();
        }

        // 4. Extindere: bloom (pixelii luminosi, estompati la o rezolutie mai mica, adunati inapoi in compunere)
        PostData pd{};
        pd.texel = glm::vec2(1.0f / static_cast<float>(Width()), 1.0f / static_cast<float>(Height()));
        pd.exposure = exposure;
        Queue().WriteBuffer(postBuffer, 0, &pd, sizeof pd);
        wgpu::RenderPassColorAttachment color{};
        color.view = target;
        color.loadOp = wgpu::LoadOp::Clear;
        color.storeOp = wgpu::StoreOp::Store;
        wgpu::RenderPassDescriptor desc{};
        desc.colorAttachmentCount = 1;
        desc.colorAttachments = &color;
        wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&desc);
        pass.SetPipeline(composePipeline);
        pass.SetBindGroup(0, composeGroup);
        pass.Draw(3);
        pass.End();
    }
    // ---------------------------------------------------------------------------------------------

    void OnGui() override
    {
        proiect::Hud("Proiect 21 - Galaxie (WebGPU, compute shader)",
                     {std::to_string(starsInBuffer) + " stele" + (software ? "   [adapter software]" : ""),
                      "trageti: rotire   rotita / W S: zoom   V: vederea   R: din nou   Space: pauza"});
        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) / ImGui::GetIO().DisplayFramebufferScale.x - 10.0f, 10.0f),
                                ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Galaxia")) {
            if (ImGui::Combo("vederea (V)", &view, kViewNames, 2)) SetView(view, false);
            ImGui::Combo("stele", &countIndex, kCountNames, static_cast<int>(std::size(kCountNames)));
            ImGui::SliderFloat("viteza timpului", &simSpeed, 0.0f, 8.0f);
            ImGui::Checkbox("pauza (Space)", &paused);
            if (ImGui::Button("Din nou (R)")) {
                Rebuild();
                audio.Play(sounds.start, 0.5f);
            }
            // Extindere: parametrii simularii (masa bulbului, haloul, spirala...) modificati in timp real.
            ImGui::SeparatorText("Imaginea");
            ImGui::SliderFloat("marimea stelelor", &starSize, 0.2f, 4.0f);
            ImGui::SliderFloat("luminozitatea", &starBrightness, 0.05f, 4.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
            ImGui::SliderFloat("raza minima (px)", &minPixels, 0.5f, 3.0f);
            ImGui::SliderFloat("expunerea", &exposure, 0.1f, 4.0f);
            ImGui::Checkbox("planeta", &showPlanet);
            ImGui::SameLine();
            ImGui::Checkbox("rotire automata", &autoRotate);
            audio.Gui();
        }
        ImGui::End();
    }

    // ---------------------------------------------------------------------------------------------

    static constexpr float kPlanetRadius = 3.0f, kRingInner = 1.3f, kRingOuter = 2.35f;
    const glm::vec3 kPlanetPos{20.0f, 13.0f, 28.0f};

    galaxie::Model model;
    galaxie::Scenario scenario;
    galaxie::GalaxyParams params;
    std::uint32_t seed = 3;
    int countIndex = 4, starsInBuffer = 0, current = 0, substeps = 0;
    bool software = false, paused = false;
    float simSpeed = 1.0f, maxStep = 0.01f, frameTime = 0.0f;
    double clock = 0.0;

    // imaginea
    float starSize = 1.0f, starBrightness = 0.15f, minPixels = 1.1f, exposure = 1.2f, skyBrightness = 0.35f, lightIntensity = 1.5f;
    bool showPlanet = true, autoRotate = true;

    // camera: orbit = (unghiul in jurul tintei, inaltimea, distanta)
    Camera camera;
    int view = 1;
    glm::vec3 orbit{0.0f}, goal{0.0f}, target{0.0f};

    proiect::Audio audio;
    struct {
        int space = -1, whoosh = -1, click = -1, start = -1;
    } sounds;

    // resursele GPU
    wgpu::Texture skyTexture, planetTexture, ringTexture, colorTexture, shadowMap, hdr, depth;
    wgpu::TextureView shadowView, hdrView, depthView;
    wgpu::Sampler linearSampler, clampSampler, shadowSampler;
    wgpu::Buffer frameBuffer, shadowFrameBuffer, simBuffer, planetBuffer, ringBuffer, starBuffers[2], postBuffer;
    wgpu::BindGroupLayout simLayout, starLayout, sceneLayout, objectLayout, shadowLayout, postLayout;
    wgpu::ComputePipeline simPipeline;
    wgpu::RenderPipeline starPipeline, skyPipeline, planetPipeline, ringPipeline, composePipeline;
    wgpu::BindGroup simGroups[2], starGroups[2], sceneGroup, planetGroup, ringGroup, composeGroup;
    GpuMesh planetMesh, ringMesh;
};

int RunWebGPU()
{
    static GalaxyGPU app;
    return app.Run();
}
