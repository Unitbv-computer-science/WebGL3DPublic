#include "webgl3d/webgpu/ImGuiRenderer.h"

#if WEBGL3D_WITH_IMGUI

#include "webgl3d/webgpu/Utils.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace webgl3d::webgpu {

namespace {

const char* kShader = R"(
struct Uniforms { scale: vec2f, translate: vec2f }
@group(0) @binding(0) var<uniform> u: Uniforms;
@group(0) @binding(1) var fontSampler: sampler;
@group(0) @binding(2) var fontTexture: texture_2d<f32>;

struct VertexOut {
    @builtin(position) position: vec4f,
    @location(0) uv: vec2f,
    @location(1) color: vec4f,
}

@vertex
fn vs_main(@location(0) position: vec2f, @location(1) uv: vec2f, @location(2) color: vec4f) -> VertexOut {
    var out: VertexOut;
    out.position = vec4f(position * u.scale + u.translate, 0.0, 1.0);
    out.uv = uv;
    out.color = color;
    return out;
}

@fragment
fn fs_main(in: VertexOut) -> @location(0) vec4f {
    return in.color * textureSample(fontTexture, fontSampler, in.uv);
}
)";

} // namespace

void ImGuiRenderer::Init(const wgpu::Device& dev, wgpu::TextureFormat format)
{
    device = dev;
    wgpu::ShaderSourceWGSL wgsl{};
    wgsl.code = kShader;
    wgpu::ShaderModuleDescriptor moduleDesc{};
    moduleDesc.nextInChain = &wgsl;
    moduleDesc.label = "imgui";
    wgpu::ShaderModule module = device.CreateShaderModule(&moduleDesc);

    // Textura fontului (RGBA8), construita de ImGui.
    ImGuiIO& io = ImGui::GetIO();
    unsigned char* pixels = nullptr;
    int w = 0, h = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    wgpu::TextureDescriptor texDesc{};
    texDesc.label = "imgui font";
    texDesc.size = {static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), 1};
    texDesc.format = wgpu::TextureFormat::RGBA8Unorm;
    texDesc.usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst;
    font = device.CreateTexture(&texDesc);
    wgpu::TexelCopyTextureInfo dst{};
    dst.texture = font;
    wgpu::TexelCopyBufferLayout layout{};
    layout.bytesPerRow = static_cast<std::uint32_t>(w) * 4;
    layout.rowsPerImage = static_cast<std::uint32_t>(h);
    device.GetQueue().WriteTexture(&dst, pixels, static_cast<std::size_t>(w) * h * 4, &layout, &texDesc.size);
    io.Fonts->SetTexID(static_cast<ImTextureID>(1));

    wgpu::SamplerDescriptor samplerDesc{};
    samplerDesc.magFilter = wgpu::FilterMode::Linear;
    samplerDesc.minFilter = wgpu::FilterMode::Linear;
    wgpu::Sampler sampler = device.CreateSampler(&samplerDesc);

    wgpu::BufferDescriptor uDesc{};
    uDesc.label = "imgui uniforme";
    uDesc.size = 16;
    uDesc.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;
    uniforms = device.CreateBuffer(&uDesc);

    std::array<wgpu::VertexAttribute, 3> attributes{};
    attributes[0] = {.format = wgpu::VertexFormat::Float32x2, .offset = offsetof(ImDrawVert, pos), .shaderLocation = 0};
    attributes[1] = {.format = wgpu::VertexFormat::Float32x2, .offset = offsetof(ImDrawVert, uv), .shaderLocation = 1};
    attributes[2] = {.format = wgpu::VertexFormat::Unorm8x4, .offset = offsetof(ImDrawVert, col), .shaderLocation = 2};
    wgpu::VertexBufferLayout vertexLayout{};
    vertexLayout.arrayStride = sizeof(ImDrawVert);
    vertexLayout.attributeCount = attributes.size();
    vertexLayout.attributes = attributes.data();

    wgpu::BlendState blend{};
    blend.color = {wgpu::BlendOperation::Add, wgpu::BlendFactor::SrcAlpha, wgpu::BlendFactor::OneMinusSrcAlpha};
    blend.alpha = {wgpu::BlendOperation::Add, wgpu::BlendFactor::One, wgpu::BlendFactor::OneMinusSrcAlpha};
    wgpu::ColorTargetState target{};
    target.format = format;
    target.blend = &blend;
    wgpu::FragmentState fragment{};
    fragment.module = module;
    fragment.entryPoint = "fs_main";
    fragment.targetCount = 1;
    fragment.targets = &target;

    wgpu::RenderPipelineDescriptor desc{};
    desc.label = "imgui";
    desc.vertex.module = module;
    desc.vertex.entryPoint = "vs_main";
    desc.vertex.bufferCount = 1;
    desc.vertex.buffers = &vertexLayout;
    desc.fragment = &fragment;
    desc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
    desc.primitive.cullMode = wgpu::CullMode::None;
    pipeline = device.CreateRenderPipeline(&desc);

    std::array<wgpu::BindGroupEntry, 3> entries{};
    entries[0].binding = 0;
    entries[0].buffer = uniforms;
    entries[0].size = 16;
    entries[1].binding = 1;
    entries[1].sampler = sampler;
    entries[2].binding = 2;
    entries[2].textureView = font.CreateView();
    wgpu::BindGroupDescriptor groupDesc{};
    groupDesc.layout = pipeline.GetBindGroupLayout(0);
    groupDesc.entryCount = entries.size();
    groupDesc.entries = entries.data();
    bindGroup = device.CreateBindGroup(&groupDesc);
}

void ImGuiRenderer::EnsureBuffers(std::size_t vertexBytes, std::size_t indexBytes)
{
    if (vertexBytes > vertexCapacity) {
        vertexCapacity = AlignTo(vertexBytes + vertexBytes / 2, 1024);
        wgpu::BufferDescriptor d{};
        d.label = "imgui varfuri";
        d.size = vertexCapacity;
        d.usage = wgpu::BufferUsage::Vertex | wgpu::BufferUsage::CopyDst;
        vertices = device.CreateBuffer(&d);
    }
    if (indexBytes > indexCapacity) {
        indexCapacity = AlignTo(indexBytes + indexBytes / 2, 1024);
        wgpu::BufferDescriptor d{};
        d.label = "imgui indici";
        d.size = indexCapacity;
        d.usage = wgpu::BufferUsage::Index | wgpu::BufferUsage::CopyDst;
        indices = device.CreateBuffer(&d);
    }
}

void ImGuiRenderer::Render(const ImDrawData* data, wgpu::CommandEncoder& encoder, const wgpu::TextureView& target)
{
    if (!data || data->CmdListsCount == 0 || data->TotalVtxCount == 0) return;
    const float fbW = data->DisplaySize.x * data->FramebufferScale.x;
    const float fbH = data->DisplaySize.y * data->FramebufferScale.y;
    if (fbW <= 0.0f || fbH <= 0.0f) return;

    // Toate listele intr-un singur vertex buffer si un singur index buffer (dimensiuni multiplu de 4).
    std::vector<ImDrawVert> vtx;
    std::vector<ImDrawIdx> idx;
    vtx.reserve(static_cast<std::size_t>(data->TotalVtxCount));
    idx.reserve(static_cast<std::size_t>(data->TotalIdxCount) + 2);
    for (int n = 0; n < data->CmdListsCount; ++n) {
        const ImDrawList* list = data->CmdLists[n];
        vtx.insert(vtx.end(), list->VtxBuffer.Data, list->VtxBuffer.Data + list->VtxBuffer.Size);
        idx.insert(idx.end(), list->IdxBuffer.Data, list->IdxBuffer.Data + list->IdxBuffer.Size);
    }
    while ((idx.size() * sizeof(ImDrawIdx)) % 4 != 0) idx.push_back(0);
    const std::size_t vBytes = vtx.size() * sizeof(ImDrawVert), iBytes = idx.size() * sizeof(ImDrawIdx);
    EnsureBuffers(vBytes, iBytes);
    const wgpu::Queue queue = device.GetQueue();
    queue.WriteBuffer(vertices, 0, vtx.data(), vBytes);
    queue.WriteBuffer(indices, 0, idx.data(), iBytes);
    const float u[4] = {2.0f / data->DisplaySize.x, -2.0f / data->DisplaySize.y,
                        -1.0f - data->DisplayPos.x * 2.0f / data->DisplaySize.x,
                        1.0f + data->DisplayPos.y * 2.0f / data->DisplaySize.y};
    queue.WriteBuffer(uniforms, 0, u, sizeof u);

    wgpu::RenderPassColorAttachment color{};
    color.view = target;
    color.loadOp = wgpu::LoadOp::Load;
    color.storeOp = wgpu::StoreOp::Store;
    wgpu::RenderPassDescriptor passDesc{};
    passDesc.label = "imgui";
    passDesc.colorAttachmentCount = 1;
    passDesc.colorAttachments = &color;
    wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&passDesc);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, bindGroup);
    pass.SetVertexBuffer(0, vertices, 0, vBytes);
    pass.SetIndexBuffer(indices, sizeof(ImDrawIdx) == 2 ? wgpu::IndexFormat::Uint16 : wgpu::IndexFormat::Uint32, 0, iBytes);
    pass.SetViewport(0.0f, 0.0f, fbW, fbH, 0.0f, 1.0f);

    const ImVec2 clipOff = data->DisplayPos, clipScale = data->FramebufferScale;
    std::uint32_t vOffset = 0, iOffset = 0;
    for (int n = 0; n < data->CmdListsCount; ++n) {
        const ImDrawList* list = data->CmdLists[n];
        for (const ImDrawCmd& cmd : list->CmdBuffer) {
            if (cmd.UserCallback) {
                if (cmd.UserCallback != ImDrawCallback_ResetRenderState) cmd.UserCallback(list, &cmd);
                continue;
            }
            const float x0 = std::max((cmd.ClipRect.x - clipOff.x) * clipScale.x, 0.0f);
            const float y0 = std::max((cmd.ClipRect.y - clipOff.y) * clipScale.y, 0.0f);
            const float x1 = std::min((cmd.ClipRect.z - clipOff.x) * clipScale.x, fbW);
            const float y1 = std::min((cmd.ClipRect.w - clipOff.y) * clipScale.y, fbH);
            if (x1 <= x0 || y1 <= y0) continue;
            pass.SetScissorRect(static_cast<std::uint32_t>(x0), static_cast<std::uint32_t>(y0),
                                static_cast<std::uint32_t>(x1 - x0), static_cast<std::uint32_t>(y1 - y0));
            pass.DrawIndexed(cmd.ElemCount, 1, iOffset + cmd.IdxOffset, static_cast<std::int32_t>(vOffset + cmd.VtxOffset));
        }
        vOffset += static_cast<std::uint32_t>(list->VtxBuffer.Size);
        iOffset += static_cast<std::uint32_t>(list->IdxBuffer.Size);
    }
    pass.End();
}

} // namespace webgl3d::webgpu

#else

namespace webgl3d::webgpu {
void ImGuiRenderer::Init(const wgpu::Device&, wgpu::TextureFormat) {}
void ImGuiRenderer::Render(const ImDrawData*, wgpu::CommandEncoder&, const wgpu::TextureView&) {}
void ImGuiRenderer::EnsureBuffers(std::size_t, std::size_t) {}
} // namespace webgl3d::webgpu

#endif
