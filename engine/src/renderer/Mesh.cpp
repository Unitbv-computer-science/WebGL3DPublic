#include "webgl3d/renderer/Mesh.h"

#include <GLES3/gl3.h>

#include <cstddef>

namespace webgl3d {

void MeshData::ComputeNormals()
{
    for (Vertex& v : vertices) {
        v.normal = glm::vec3(0.0f);
    }
    for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
        Vertex& a = vertices[indices[i]];
        Vertex& b = vertices[indices[i + 1]];
        Vertex& c = vertices[indices[i + 2]];
        // Produsul vectorial nenormalizat: triunghiurile mari conteaza mai mult.
        const glm::vec3 n = glm::cross(b.position - a.position, c.position - a.position);
        a.normal += n;
        b.normal += n;
        c.normal += n;
    }
    for (Vertex& v : vertices) {
        const float len = glm::length(v.normal);
        v.normal = len > 0.0f ? v.normal / len : glm::vec3(0.0f, 1.0f, 0.0f);
    }
}

void MeshData::ComputeTangents()
{
    std::vector<glm::vec3> accum(vertices.size(), glm::vec3(0.0f));
    for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
        const Vertex& a = vertices[indices[i]];
        const Vertex& b = vertices[indices[i + 1]];
        const Vertex& c = vertices[indices[i + 2]];
        const glm::vec3 e1 = b.position - a.position;
        const glm::vec3 e2 = c.position - a.position;
        const glm::vec2 d1 = b.texCoords - a.texCoords;
        const glm::vec2 d2 = c.texCoords - a.texCoords;
        const float det = d1.x * d2.y - d2.x * d1.y;
        if (glm::abs(det) < 1e-8f) {
            continue;
        }
        const glm::vec3 t = (e1 * d2.y - e2 * d1.y) / det;
        accum[indices[i]] += t;
        accum[indices[i + 1]] += t;
        accum[indices[i + 2]] += t;
    }
    for (std::size_t i = 0; i < vertices.size(); ++i) {
        const glm::vec3& n = vertices[i].normal;
        glm::vec3 t = accum[i] - n * glm::dot(n, accum[i]); // Gram-Schmidt
        vertices[i].tangent = glm::length(t) > 0.0f ? glm::normalize(t) : glm::vec3(1.0f, 0.0f, 0.0f);
    }
}

Mesh::Mesh(const MeshData& data, unsigned int primitiveType)
    : vbo(GL_ARRAY_BUFFER),
      ebo(GL_ELEMENT_ARRAY_BUFFER),
      indexCount(data.indices.size()),
      vertexCount(data.vertices.size()),
      primitive(primitiveType)
{
    vao.Bind();
    vbo.SetData(std::span<const Vertex>(data.vertices), GL_STATIC_DRAW);
    if (!data.indices.empty()) {
        ebo.SetData(std::span<const std::uint32_t>(data.indices), GL_STATIC_DRAW);
    }

    vao.SetAttribute(0, 3, sizeof(Vertex), offsetof(Vertex, position));
    vao.SetAttribute(1, 3, sizeof(Vertex), offsetof(Vertex, normal));
    vao.SetAttribute(2, 2, sizeof(Vertex), offsetof(Vertex, texCoords));
    vao.SetAttribute(3, 3, sizeof(Vertex), offsetof(Vertex, tangent));
    vao.SetAttribute(4, 4, sizeof(Vertex), offsetof(Vertex, color));
    gl::VertexArray::Unbind();
}

void Mesh::Draw() const
{
    vao.Bind();
    if (indexCount > 0) {
        glDrawElements(primitive, static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT, nullptr);
    } else {
        glDrawArrays(primitive, 0, static_cast<GLsizei>(vertexCount));
    }
}

void Mesh::DrawInstanced(int instanceCount) const
{
    vao.Bind();
    if (indexCount > 0) {
        glDrawElementsInstanced(primitive, static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT, nullptr, instanceCount);
    } else {
        glDrawArraysInstanced(primitive, 0, static_cast<GLsizei>(vertexCount), instanceCount);
    }
}

void Mesh::UpdateVertices(const std::vector<Vertex>& vertices)
{
    vbo.SetSubData(vertices.data(), vertices.size() * sizeof(Vertex));
}

} // namespace webgl3d
