#pragma once

#include <glm/glm.hpp>
#include <webgpu/webgpu_cpp.h>

#include <cstddef>
#include <string>

namespace webgl3d::webgpu {

// Proiectia din Camera / glm::perspective duce z in [-1, 1] (conventia OpenGL).
// In WebGPU (ca in Vulkan si DirectX), z din NDC trebuie sa fie in [0, 1]:
//   proj_webgpu = DepthZeroToOne() * proj_opengl
glm::mat4 DepthZeroToOne();

// Rotunjeste n in sus la un multiplu de "alignment" (de exemplu 256 pentru offset-urile din uniform buffer).
constexpr std::size_t AlignTo(std::size_t n, std::size_t alignment)
{
    return (n + alignment - 1) / alignment * alignment;
}

// Textul unui StringView din webgpu.h (mesaje de eroare, nume de adapter).
std::string ToString(wgpu::StringView view);

} // namespace webgl3d::webgpu
