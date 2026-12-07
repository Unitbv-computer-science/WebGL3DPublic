#include "proiect/Common.h"

#include <stb_image.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace webgl3d::proiect {

Heightfield::Heightfield(int w, int d, float cell)
    : width(w), depth(d), cellSize(cell), heights(static_cast<std::size_t>(w) * d, 0.0f)
{
}

Heightfield Heightfield::FromPng16(const std::string& path, float cell, float verticalScale)
{
    int w = 0, h = 0, channels = 0;
    stbi_set_flip_vertically_on_load(0); // randul 0 = nord = z minim
    stbi_us* data = stbi_load_16(path.c_str(), &w, &h, &channels, 1);
    if (!data) {
        throw std::runtime_error("Nu pot incarca relieful " + path + " (" + stbi_failure_reason() + ")");
    }
    Heightfield field(w, h, cell);
    for (int i = 0; i < w * h; ++i) {
        field.heights[static_cast<std::size_t>(i)] = static_cast<float>(data[i]) * verticalScale;
    }
    stbi_image_free(data);
    field.UpdateRange();
    return field;
}

Heightfield Heightfield::FromNoise(int w, int d, float cell, float amplitude, float frequency, int octaves,
                                   std::uint32_t seed)
{
    Heightfield field(w, d, cell);
    const PerlinNoise noise(seed);
    for (int z = 0; z < d; ++z) {
        for (int x = 0; x < w; ++x) {
            const double n = noise.Fbm(x * frequency, z * frequency, octaves, 0.5);
            field.At(x, z) = static_cast<float>(n) * amplitude;
        }
    }
    field.UpdateRange();
    return field;
}

void Heightfield::UpdateRange()
{
    if (heights.empty()) {
        return;
    }
    const auto [lo, hi] = std::minmax_element(heights.begin(), heights.end());
    minHeight = *lo;
    maxHeight = *hi;
}

bool Heightfield::Contains(float x, float z) const
{
    return std::abs(x) <= SizeX() * 0.5f && std::abs(z) <= SizeZ() * 0.5f;
}

float Heightfield::HeightAt(float x, float z) const
{
    if (heights.empty()) {
        return 0.0f;
    }
    const float gx = glm::clamp((x + SizeX() * 0.5f) / cellSize, 0.0f, static_cast<float>(width - 1));
    const float gz = glm::clamp((z + SizeZ() * 0.5f) / cellSize, 0.0f, static_cast<float>(depth - 1));
    const int x0 = std::min(static_cast<int>(gx), width - 2);
    const int z0 = std::min(static_cast<int>(gz), depth - 2);
    const float fx = gx - static_cast<float>(x0);
    const float fz = gz - static_cast<float>(z0);
    const float a = glm::mix(At(x0, z0), At(x0 + 1, z0), fx);
    const float b = glm::mix(At(x0, z0 + 1), At(x0 + 1, z0 + 1), fx);
    return glm::mix(a, b, fz);
}

glm::vec3 Heightfield::NormalAt(float x, float z) const
{
    const float e = cellSize;
    const float hl = HeightAt(x - e, z), hr = HeightAt(x + e, z);
    const float hd = HeightAt(x, z - e), hu = HeightAt(x, z + e);
    return glm::normalize(glm::vec3(hl - hr, 2.0f * e, hd - hu));
}

std::optional<float> Heightfield::Raycast(const glm::vec3& origin, const glm::vec3& direction, float maxDistance) const
{
    const glm::vec3 d = glm::normalize(direction);
    const float step = cellSize * 0.5f;
    float previous = 0.0f;
    for (float t = 0.0f; t <= maxDistance; t += step) {
        const glm::vec3 p = origin + d * t;
        if (p.y <= HeightAt(p.x, p.z)) {
            // Bisectie intre ultimul punct deasupra si primul sub teren.
            float lo = previous, hi = t;
            for (int i = 0; i < 16; ++i) {
                const float mid = 0.5f * (lo + hi);
                const glm::vec3 q = origin + d * mid;
                (q.y <= HeightAt(q.x, q.z) ? hi : lo) = mid;
            }
            return hi;
        }
        previous = t;
    }
    return std::nullopt;
}

MeshData Heightfield::BuildMesh(int step) const
{
    step = std::max(step, 1);
    const int cols = (width - 1) / step + 1;
    const int rows = (depth - 1) / step + 1;
    MeshData data;
    data.vertices.reserve(static_cast<std::size_t>(cols) * rows);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const int gx = c * step, gz = r * step;
            const float x = static_cast<float>(gx) * cellSize - SizeX() * 0.5f;
            const float z = static_cast<float>(gz) * cellSize - SizeZ() * 0.5f;
            Vertex v;
            v.position = {x, At(gx, gz), z};
            v.normal = NormalAt(x, z);
            v.texCoords = {static_cast<float>(gx) / static_cast<float>(width - 1),
                           1.0f - static_cast<float>(gz) / static_cast<float>(depth - 1)};
            data.vertices.push_back(v);
        }
    }
    for (int r = 0; r + 1 < rows; ++r) {
        for (int c = 0; c + 1 < cols; ++c) {
            const auto i = static_cast<std::uint32_t>(r * cols + c);
            const auto cols32 = static_cast<std::uint32_t>(cols);
            data.indices.insert(data.indices.end(), {i, i + cols32, i + 1, i + 1, i + cols32, i + cols32 + 1});
        }
    }
    return data;
}

void Heightfield::Flatten(const glm::vec2& center, const glm::vec2& halfSize, float height, float blend)
{
    for (int z = 0; z < depth; ++z) {
        for (int x = 0; x < width; ++x) {
            const glm::vec2 p(static_cast<float>(x) * cellSize - SizeX() * 0.5f,
                              static_cast<float>(z) * cellSize - SizeZ() * 0.5f);
            const glm::vec2 q = glm::abs(p - center) - halfSize;
            const float outside = glm::length(glm::max(q, glm::vec2(0.0f)));
            const float w = 1.0f - glm::smoothstep(0.0f, std::max(blend, 1e-3f), outside);
            At(x, z) = glm::mix(At(x, z), height, w);
        }
    }
    UpdateRange();
}

} // namespace webgl3d::proiect
