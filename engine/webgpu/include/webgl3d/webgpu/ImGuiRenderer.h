#pragma once

#include <webgpu/webgpu_cpp.h>

#include <cstddef>

struct ImDrawData;

namespace webgl3d::webgpu {

// Desenarea interfetei Dear ImGui cu WebGPU (echivalentul lui imgui_impl_opengl3 din aplicatiile WebGL2):
// un pipeline cu blending, textura fontului si cate un scissor rect pentru fiecare comanda de desenare.
// Folosit de WebGPUApplication cand WebGPUAppConfig::gui = true.
class ImGuiRenderer {
public:
    void Init(const wgpu::Device& device, wgpu::TextureFormat format);
    // Deseneaza peste "target" (LoadOp::Load), intr-un render pass separat.
    void Render(const ImDrawData* data, wgpu::CommandEncoder& encoder, const wgpu::TextureView& target);

private:
    void EnsureBuffers(std::size_t vertexBytes, std::size_t indexBytes);

    wgpu::Device device;
    wgpu::RenderPipeline pipeline;
    wgpu::Buffer uniforms, vertices, indices;
    std::size_t vertexCapacity = 0, indexCapacity = 0;
    wgpu::BindGroup bindGroup;
    wgpu::Texture font;
};

} // namespace webgl3d::webgpu
