// Laborator 14 - WebGPU 2: cub 3D texturat
//
// Codul de baza are vertex/index buffer-ele cubului (din geometry::Box()) si un pipeline fara uniforme
// si fara depth buffer. Rezolvati cerintele din README.md in ordine ("TODO (cerinta N)").

#include <webgl3d/webgpu.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace {

// TODO (cerinta 1): structurile FrameUniforms si ObjectUniforms, identice cu cele din scene.wgsl.

wgpu::ShaderModule LoadShaderModule(const wgpu::Device& device, const std::string& path)
{
    const std::string code = webgl3d::paths::ReadTextFile(path);
    wgpu::ShaderSourceWGSL wgsl{};
    wgsl.code = code.c_str();
    wgpu::ShaderModuleDescriptor desc{};
    desc.nextInChain = &wgsl;
    desc.label = path.c_str();
    return device.CreateShaderModule(&desc);
}

wgpu::Buffer CreateBuffer(const wgpu::Device& device, const void* data, std::size_t size,
                          wgpu::BufferUsage usage, const char* label)
{
    wgpu::BufferDescriptor desc{};
    desc.label = label;
    desc.size = webgl3d::webgpu::AlignTo(size, 4);
    desc.usage = usage | wgpu::BufferUsage::CopyDst;
    wgpu::Buffer buffer = device.CreateBuffer(&desc);
    device.GetQueue().WriteBuffer(buffer, 0, data, size);
    return buffer;
}

// Un mesh pe GPU: vertex buffer + index buffer (formatul Vertex din engine, 60 de octeti pe varf).
struct GpuMesh {
    wgpu::Buffer vertices;
    wgpu::Buffer indices;
    std::uint32_t indexCount = 0;

    GpuMesh() = default;
    GpuMesh(const wgpu::Device& device, const webgl3d::MeshData& data, const char* label)
    {
        vertices = CreateBuffer(device, data.vertices.data(), data.vertices.size() * sizeof(webgl3d::Vertex),
                                wgpu::BufferUsage::Vertex, label);
        indices = CreateBuffer(device, data.indices.data(), data.indices.size() * sizeof(std::uint32_t),
                               wgpu::BufferUsage::Index, label);
        indexCount = static_cast<std::uint32_t>(data.indices.size());
    }

    void Draw(wgpu::RenderPassEncoder& pass) const
    {
        pass.SetVertexBuffer(0, vertices);
        pass.SetIndexBuffer(indices, wgpu::IndexFormat::Uint32);
        pass.DrawIndexed(indexCount);
    }
};

// TODO (cerinta 4): Downsample(image) - nivelul urmator de mipmap (media blocurilor de 2x2 pixeli).

} // namespace

class Lab14 : public webgl3d::WebGPUApplication {
public:
    Lab14() : WebGPUApplication({.title = "Lab 14 - WebGPU: cub 3D texturat", .clearColor = {0.55f, 0.7f, 0.85f}}),
              camera({0.0f, 2.5f, 7.0f}), controller(camera)
    {
        camera.LookAt({0.0f, 0.5f, 0.0f});
    }

protected:
    void OnInit() override
    {
        const wgpu::Device& device = Device();

        cube = GpuMesh(device, webgl3d::geometry::Box(), "cub");
        // TODO (cerinta 5): podeaua, geometry::Grid(20.0f, 20.0f, 1, 1)

        // TODO (cerinta 1): uniform buffer pentru cadru (FrameUniforms) si pentru obiecte (ObjectUniforms,
        // la offset-uri multiple de 256, ca in Lab 13), BindGroupLayout-uri pentru grupurile 0 si 1,
        // bind group-urile si un PipelineLayout (desc.layout mai jos).

        // TODO (cerinta 3): textura (CreateTexture) si sampler-ul, adaugate in grupul 0.

        wgpu::ShaderModule module = LoadShaderModule(device, webgl3d::paths::Lab("shaders/scene.wgsl"));

        // Varfurile din engine: pozitie (location 0), normala (1), coordonate de textura (2).
        std::array<wgpu::VertexAttribute, 3> attributes{};
        attributes[0] = {.format = wgpu::VertexFormat::Float32x3, .offset = offsetof(webgl3d::Vertex, position), .shaderLocation = 0};
        attributes[1] = {.format = wgpu::VertexFormat::Float32x3, .offset = offsetof(webgl3d::Vertex, normal), .shaderLocation = 1};
        attributes[2] = {.format = wgpu::VertexFormat::Float32x2, .offset = offsetof(webgl3d::Vertex, texCoords), .shaderLocation = 2};
        wgpu::VertexBufferLayout vertexLayout{};
        vertexLayout.arrayStride = sizeof(webgl3d::Vertex);
        vertexLayout.attributeCount = attributes.size();
        vertexLayout.attributes = attributes.data();

        wgpu::ColorTargetState colorTarget{};
        colorTarget.format = SurfaceFormat();
        wgpu::FragmentState fragment{};
        fragment.module = module;
        fragment.entryPoint = "fs_main";
        fragment.targetCount = 1;
        fragment.targets = &colorTarget;

        // TODO (cerinta 2): wgpu::DepthStencilState (format Depth24Plus, depthWriteEnabled, depthCompare Less)
        // legat in desc.depthStencil.

        wgpu::RenderPipelineDescriptor desc{};
        desc.label = "scena";
        desc.vertex.module = module;
        desc.vertex.entryPoint = "vs_main";
        desc.vertex.bufferCount = 1;
        desc.vertex.buffers = &vertexLayout;
        desc.fragment = &fragment;
        desc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
        desc.primitive.cullMode = wgpu::CullMode::Back;
        desc.primitive.frontFace = wgpu::FrontFace::CCW;
        pipeline = device.CreateRenderPipeline(&desc);

        webgl3d::log::Info("Lab 14: W/A/S/D/Q/E + click dreapta = camera; cerintele sunt in README.md");
    }

    void OnResize(int width, int height) override
    {
        // TODO (cerinta 2): textura de adancime (Depth24Plus, usage RenderAttachment) de width x height
        // si view-ul ei. Se recreeaza la fiecare redimensionare a canvas-ului.
        (void)width;
        (void)height;
    }

    void OnUpdate(float deltaTime) override
    {
        controller.Update(GetInput(), deltaTime);
        time += deltaTime;

        // TODO (cerinta 1): viewProjection = webgl3d::webgpu::DepthZeroToOne() * camera.ProjectionMatrix(AspectRatio())
        //                                    * camera.ViewMatrix(), scris in uniform buffer-ul cadrului;
        // matricea model a cubului (rotatie in timp) in uniform buffer-ul obiectelor.
        // TODO (cerinta 4): tasta M comuta intre sampler-ul cu mipmaps si cel fara.
    }

    void OnRender(wgpu::CommandEncoder& encoder, const wgpu::TextureView& target) override
    {
        wgpu::RenderPassColorAttachment color{};
        color.view = target;
        color.loadOp = wgpu::LoadOp::Clear;
        color.storeOp = wgpu::StoreOp::Store;
        color.clearValue = {clearColor.r, clearColor.g, clearColor.b, 1.0};

        // TODO (cerinta 2): wgpu::RenderPassDepthStencilAttachment (depthLoadOp Clear, depthClearValue 1)
        // in passDesc.depthStencilAttachment.

        wgpu::RenderPassDescriptor passDesc{};
        passDesc.colorAttachmentCount = 1;
        passDesc.colorAttachments = &color;
        wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&passDesc);

        pass.SetPipeline(pipeline);
        // TODO (cerinta 1): pass.SetBindGroup(0, ...) si, pentru fiecare obiect, pass.SetBindGroup(1, ..., 1, &offset)
        cube.Draw(pass);
        pass.End();
    }

private:
    webgl3d::Camera camera;
    webgl3d::CameraController controller;

    GpuMesh cube;
    wgpu::RenderPipeline pipeline;
    float time = 0.0f;
};

int main()
{
    static Lab14 app;
    return app.Run();
}
