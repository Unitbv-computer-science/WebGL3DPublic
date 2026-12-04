// Laborator 13 - WebGPU 1: primul triunghi
//
// Codul de baza sterge ecranul cu o culoare. Rezolvati cerintele din README.md in ordine;
// sarcinile sunt marcate cu "TODO (cerinta N)".

#include <webgl3d/webgpu.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace {

// TODO (cerinta 2): un varf = pozitie 2D + culoare RGB, intercalate in acelasi buffer.
struct Vertex2D {
    float x, y;
    float r, g, b;
};

// TODO (cerinta 4): aceeasi structura ca ObjectUniforms din scene.wgsl.
struct ObjectUniforms {
    glm::mat4 transform;
    glm::vec4 tint;
};

// Incarca un fisier .wgsl si creeaza modulul de shader.
wgpu::ShaderModule LoadShaderModule(const wgpu::Device& device, const std::string& path)
{
    // TODO (cerinta 1): cititi fisierul cu webgl3d::paths::ReadTextFile(path), puneti textul intr-un
    // wgpu::ShaderSourceWGSL (campul code) si legati-l in nextInChain al unui wgpu::ShaderModuleDescriptor.
    // Apoi: return device.CreateShaderModule(&desc);
    (void)device;
    (void)path;
    return nullptr;
}

} // namespace

class Lab13 : public webgl3d::WebGPUApplication {
public:
    Lab13() : WebGPUApplication({.title = "Lab 13 - WebGPU: primul triunghi"}) {}

protected:
    void OnInit() override
    {
        // TODO (cerinta 1): LoadShaderModule(Device(), webgl3d::paths::Lab("shaders/first.wgsl")),
        // apoi un wgpu::RenderPipelineDescriptor cu:
        //   vertex.module / vertex.entryPoint = "vs_main"
        //   fragment (FragmentState) cu un ColorTargetState de format SurfaceFormat(), entryPoint "fs_main"
        //   primitive.topology = TriangleList, layout = nullptr ("auto")
        // firstPipeline = Device().CreateRenderPipeline(&desc);

        // TODO (cerinta 2): vertex buffer (BufferUsage::Vertex | CopyDst) cu 3 varfuri Vertex2D,
        // umplut cu Queue().WriteBuffer, si al doilea pipeline cu shaders/scene.wgsl si un
        // VertexBufferLayout (arrayStride = sizeof(Vertex2D), doua VertexAttribute: Float32x2 si Float32x3).

        // TODO (cerinta 3): inca 4 varfuri pentru un patrat si un index buffer cu 6 indici uint16.

        // TODO (cerinta 4): uniform buffer (Uniform | CopyDst) de sizeof(ObjectUniforms) si un bind group
        // (layout: scenePipeline.GetBindGroupLayout(0)).

        // TODO (cerinta 5): mai multe obiecte; fiecare la offset-ul i * 256 in acelasi uniform buffer,
        // cu BindGroupLayout explicit (hasDynamicOffset = true) si PipelineLayout.

        webgl3d::log::Info("Lab 13: cerintele sunt in README.md");
    }

    void OnUpdate(float deltaTime) override
    {
        time += deltaTime;
        // TODO (cerinta 4): calculati transformarea (rotatie in timp + corectia de aspect cu AspectRatio())
        // si scrieti-o in uniform buffer cu Queue().WriteBuffer.
    }

    void OnRender(wgpu::CommandEncoder& encoder, const wgpu::TextureView& target) override
    {
        // Un render pass care sterge imaginea canvas-ului (target) cu culoarea de fundal.
        wgpu::RenderPassColorAttachment color{};
        color.view = target;
        color.loadOp = wgpu::LoadOp::Clear;
        color.storeOp = wgpu::StoreOp::Store;
        color.clearValue = {clearColor.r, clearColor.g, clearColor.b, 1.0};

        wgpu::RenderPassDescriptor passDesc{};
        passDesc.colorAttachmentCount = 1;
        passDesc.colorAttachments = &color;
        wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&passDesc);

        // TODO (cerinta 1): pass.SetPipeline(firstPipeline); pass.Draw(3);
        // TODO (cerinta 2-5): SetPipeline, SetVertexBuffer, SetIndexBuffer, SetBindGroup, Draw / DrawIndexed.

        pass.End();
    }

private:
    wgpu::RenderPipeline firstPipeline;
    wgpu::RenderPipeline scenePipeline;
    float time = 0.0f;
};

int main()
{
    static Lab13 app;
    return app.Run();
}
