#include "webgl3d/renderer/GeometryGenerator.h"

#include <glm/gtc/constants.hpp>

namespace webgl3d::geometry {

MeshData Box(float width, float height, float depth)
{
    const glm::vec3 h(width * 0.5f, height * 0.5f, depth * 0.5f);

    struct Face {
        glm::vec3 normal;
        glm::vec3 right; // directia lui u pe fata
        glm::vec3 up;    // directia lui v pe fata
    };
    const Face faces[6] = {
        {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}},   // fata
        {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}}, // spate
        {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}},  // dreapta
        {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}},  // stanga
        {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}},  // sus
        {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}},  // jos
    };

    MeshData data;
    for (const Face& f : faces) {
        const auto base = static_cast<std::uint32_t>(data.vertices.size());
        const glm::vec2 corners[4] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        for (const glm::vec2& c : corners) {
            Vertex v;
            v.position = (f.normal + f.right * c.x + f.up * c.y) * h;
            v.normal = f.normal;
            v.texCoords = (c + 1.0f) * 0.5f;
            v.tangent = f.right;
            data.vertices.push_back(v);
        }
        data.indices.insert(data.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
    return data;
}

MeshData Sphere(float radius, unsigned int slices, unsigned int stacks)
{
    MeshData data;
    for (unsigned int i = 0; i <= stacks; ++i) {
        const float phi = glm::pi<float>() * static_cast<float>(i) / static_cast<float>(stacks);
        for (unsigned int j = 0; j <= slices; ++j) {
            const float theta = glm::two_pi<float>() * static_cast<float>(j) / static_cast<float>(slices);
            Vertex v;
            v.normal = glm::vec3(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
            v.position = v.normal * radius;
            v.texCoords = glm::vec2(static_cast<float>(j) / slices, 1.0f - static_cast<float>(i) / stacks);
            v.tangent = glm::normalize(glm::vec3(-std::sin(theta), 0.0f, std::cos(theta)));
            data.vertices.push_back(v);
        }
    }
    const unsigned int ring = slices + 1;
    for (unsigned int i = 0; i < stacks; ++i) {
        for (unsigned int j = 0; j < slices; ++j) {
            const std::uint32_t a = i * ring + j;
            const std::uint32_t b = a + ring;
            // Ordine anti-orar privita din exterior.
            data.indices.insert(data.indices.end(), {a, a + 1, b, b, a + 1, b + 1});
        }
    }
    return data;
}

MeshData Grid(float width, float depth, unsigned int columns, unsigned int rows)
{
    MeshData data;
    const float halfW = width * 0.5f;
    const float halfD = depth * 0.5f;
    const float dx = width / static_cast<float>(columns);
    const float dz = depth / static_cast<float>(rows);

    for (unsigned int i = 0; i <= rows; ++i) {
        for (unsigned int j = 0; j <= columns; ++j) {
            Vertex v;
            v.position = glm::vec3(-halfW + j * dx, 0.0f, -halfD + i * dz);
            v.normal = glm::vec3(0.0f, 1.0f, 0.0f);
            v.texCoords = glm::vec2(static_cast<float>(j) / columns, static_cast<float>(i) / rows);
            v.tangent = glm::vec3(1.0f, 0.0f, 0.0f);
            data.vertices.push_back(v);
        }
    }
    const unsigned int stride = columns + 1;
    for (unsigned int i = 0; i < rows; ++i) {
        for (unsigned int j = 0; j < columns; ++j) {
            const std::uint32_t a = i * stride + j;
            const std::uint32_t b = a + stride;
            data.indices.insert(data.indices.end(), {a, b, a + 1, a + 1, b, b + 1});
        }
    }
    return data;
}

MeshData Quad()
{
    MeshData data;
    const glm::vec2 corners[4] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (const glm::vec2& c : corners) {
        Vertex v;
        v.position = glm::vec3(c, 0.0f);
        v.normal = glm::vec3(0.0f, 0.0f, 1.0f);
        v.texCoords = (c + 1.0f) * 0.5f;
        data.vertices.push_back(v);
    }
    data.indices = {0, 1, 2, 0, 2, 3};
    return data;
}

MeshData SkyboxCube()
{
    MeshData data = Box(2.0f, 2.0f, 2.0f);
    // Inversam ordinea triunghiurilor ca fetele sa fie vazute din interior.
    for (std::size_t i = 0; i + 2 < data.indices.size(); i += 3) {
        std::swap(data.indices[i + 1], data.indices[i + 2]);
    }
    return data;
}

} // namespace webgl3d::geometry
