#include "proiect/Common.h"

#include <GLES3/gl3.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace webgl3d::proiect {

// ---------------------------------------------------------------------------------------------
// Camere

void CameraRig::CycleMode()
{
    mode = mode == Mode::Free ? Mode::Follow : (mode == Mode::Follow ? Mode::Cockpit : Mode::Free);
    firstFollow = true;
}

const char* CameraRig::ModeName() const
{
    switch (mode) {
    case Mode::Free: return "libera (WASD + click dreapta)";
    case Mode::Follow: return "din spate (click dreapta = orbita)";
    default: return "din cabina";
    }
}

void CameraRig::Update(const Input& input, float dt, const glm::mat4& target)
{
    if (input.WasKeyPressed(GLFW_KEY_C) && !input.GuiWantsKeyboard()) {
        CycleMode();
    }
    const glm::vec3 pos = glm::vec3(target[3]);
    const glm::vec3 forward = glm::normalize(-glm::vec3(target[2]));
    const glm::vec3 up = glm::normalize(glm::vec3(target[1]));

    switch (mode) {
    case Mode::Free:
        if (!input.GuiWantsMouse()) {
            controller.Update(input, dt);
        }
        break;
    case Mode::Follow: {
        if (input.IsMouseDown(GLFW_MOUSE_BUTTON_RIGHT) && !input.GuiWantsMouse()) {
            orbitYaw -= input.MouseDelta().x * 0.3f;
            orbitPitch = glm::clamp(orbitPitch - input.MouseDelta().y * 0.3f, -60.0f, 60.0f);
        } else {
            orbitYaw *= std::exp(-dt * 2.0f);
            orbitPitch *= std::exp(-dt * 2.0f);
        }
        distance = glm::clamp(distance - input.ScrollDelta().y * distance * 0.1f, 2.0f, 400.0f);
        // Directia "inainte" proiectata pe orizontala, rotita cu unghiurile de orbita.
        glm::vec3 flat = glm::vec3(forward.x, 0.0f, forward.z);
        if (glm::length(flat) < 1e-3f) flat = glm::vec3(0.0f, 0.0f, -1.0f);
        flat = glm::normalize(flat);
        const glm::mat4 orbit = glm::rotate(glm::mat4(1.0f), glm::radians(orbitYaw), glm::vec3(0, 1, 0));
        glm::vec3 back = -glm::vec3(orbit * glm::vec4(flat, 0.0f));
        const glm::vec3 side = glm::normalize(glm::cross(back, glm::vec3(0, 1, 0)));
        back = glm::vec3(glm::rotate(glm::mat4(1.0f), glm::radians(orbitPitch), side) * glm::vec4(back, 0.0f));
        glm::vec3 desired = pos + back * distance + glm::vec3(0.0f, height, 0.0f);
        if (ground) {
            desired.y = std::max(desired.y, ground(desired.x, desired.z) + clearance);
        }
        if (firstFollow) {
            followPosition = desired;
            firstFollow = false;
        }
        followPosition = glm::mix(followPosition, desired, 1.0f - std::exp(-smoothing * dt));
        camera->SetPosition(followPosition);
        camera->LookAt(pos + glm::vec3(0.0f, height * 0.3f, 0.0f));
        break;
    }
    case Mode::Cockpit: {
        const glm::vec3 eye = glm::vec3(target * glm::vec4(cockpitOffset, 1.0f));
        const glm::vec3 look = glm::normalize(glm::vec3(target * glm::vec4(cockpitLook, 0.0f)));
        camera->SetPosition(eye);
        camera->LookAt(eye + look);
        (void)up;
        break;
    }
    }

    if (ground && mode == Mode::Free) {
        glm::vec3 p = camera->Position();
        const float minY = ground(p.x, p.z) + clearance;
        if (p.y < minY) {
            p.y = minY;
            camera->SetPosition(p);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Spline

Spline::Spline(std::vector<glm::vec3> pts, bool isClosed) : points(std::move(pts)), closed(isClosed)
{
    const int segments = static_cast<int>(closed ? points.size() : points.size() - 1);
    table.push_back(0.0f);
    glm::vec3 prev = Evaluate(0.0f);
    for (int i = 1; i <= segments * kSamplesPerSegment; ++i) {
        const glm::vec3 p = Evaluate(static_cast<float>(i) / kSamplesPerSegment);
        table.push_back(table.back() + glm::length(p - prev));
        prev = p;
    }
    length = table.back();
}

glm::vec3 Spline::Evaluate(float t) const
{
    const int n = static_cast<int>(points.size());
    const int segments = closed ? n : n - 1;
    t = glm::clamp(t, 0.0f, static_cast<float>(segments));
    int i = std::min(static_cast<int>(t), segments - 1);
    const float u = t - static_cast<float>(i);
    auto P = [&](int k) {
        if (closed) return points[static_cast<std::size_t>(((k % n) + n) % n)];
        return points[static_cast<std::size_t>(glm::clamp(k, 0, n - 1))];
    };
    const glm::vec3 p0 = P(i - 1), p1 = P(i), p2 = P(i + 1), p3 = P(i + 2);
    const float u2 = u * u, u3 = u2 * u;
    return 0.5f * ((2.0f * p1) + (-p0 + p2) * u + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * u2 +
                   (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * u3);
}

glm::vec3 Spline::PositionAt(float distance) const
{
    if (table.size() < 2) {
        return points.empty() ? glm::vec3(0.0f) : points.front();
    }
    if (closed) {
        distance = std::fmod(std::fmod(distance, length) + length, length);
    } else {
        distance = glm::clamp(distance, 0.0f, length);
    }
    const auto it = std::upper_bound(table.begin(), table.end(), distance);
    const std::size_t k = std::clamp<std::size_t>(static_cast<std::size_t>(it - table.begin()), 1, table.size() - 1);
    const float a = table[k - 1], b = table[k];
    const float f = b > a ? (distance - a) / (b - a) : 0.0f;
    return Evaluate((static_cast<float>(k - 1) + f) / kSamplesPerSegment);
}

glm::vec3 Spline::TangentAt(float distance) const
{
    const glm::vec3 a = PositionAt(distance - 0.5f), b = PositionAt(distance + 0.5f);
    const glm::vec3 d = b - a;
    return glm::length(d) > 1e-5f ? glm::normalize(d) : glm::vec3(0.0f, 0.0f, -1.0f);
}

MeshData Spline::BuildRibbon(float width, float step, float uvLength, float yOffset) const
{
    MeshData data;
    const int count = std::max(2, static_cast<int>(length / step) + 1);
    for (int i = 0; i <= count; ++i) {
        const float d = length * static_cast<float>(i) / static_cast<float>(count);
        const glm::vec3 p = PositionAt(d) + glm::vec3(0.0f, yOffset, 0.0f);
        const glm::vec3 t = TangentAt(d);
        const glm::vec3 side = glm::normalize(glm::cross(t, glm::vec3(0.0f, 1.0f, 0.0f))) * (width * 0.5f);
        Vertex l, r;
        l.position = p - side;
        r.position = p + side;
        l.texCoords = {0.0f, d / uvLength};
        r.texCoords = {1.0f, d / uvLength};
        data.vertices.push_back(l);
        data.vertices.push_back(r);
    }
    for (int i = 0; i < count; ++i) {
        const auto a = static_cast<std::uint32_t>(2 * i);
        data.indices.insert(data.indices.end(), {a, a + 1, a + 2, a + 1, a + 3, a + 2});
    }
    data.ComputeNormals();
    return data;
}

// ---------------------------------------------------------------------------------------------
// OBJ

MeshData LoadObj(const std::string& path)
{
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Nu pot deschide " + path);
    }
    std::vector<glm::vec3> positions, normals;
    std::vector<glm::vec2> texCoords;
    MeshData data;
    std::unordered_map<std::string, std::uint32_t> cache;
    auto index = [](const std::string& s, std::size_t n) {
        if (s.empty()) return -1;
        const int i = std::stoi(s);
        return i > 0 ? i - 1 : static_cast<int>(n) + i;
    };
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream in(line);
        std::string cmd;
        in >> cmd;
        if (cmd == "v") {
            glm::vec3 p;
            in >> p.x >> p.y >> p.z;
            positions.push_back(p);
        } else if (cmd == "vt") {
            glm::vec2 t;
            in >> t.x >> t.y;
            texCoords.push_back(t);
        } else if (cmd == "vn") {
            glm::vec3 n;
            in >> n.x >> n.y >> n.z;
            normals.push_back(n);
        } else if (cmd == "f") {
            std::vector<std::uint32_t> polygon;
            std::string token;
            while (in >> token) {
                if (auto it = cache.find(token); it != cache.end()) {
                    polygon.push_back(it->second);
                    continue;
                }
                std::string parts[3];
                std::size_t part = 0;
                for (char ch : token) {
                    if (ch == '/') ++part;
                    else if (part < 3) parts[part] += ch;
                }
                Vertex v;
                v.position = positions.at(static_cast<std::size_t>(index(parts[0], positions.size())));
                if (int t = index(parts[1], texCoords.size()); t >= 0) v.texCoords = texCoords.at(static_cast<std::size_t>(t));
                if (int n = index(parts[2], normals.size()); n >= 0) v.normal = normals.at(static_cast<std::size_t>(n));
                const auto id = static_cast<std::uint32_t>(data.vertices.size());
                data.vertices.push_back(v);
                cache.emplace(token, id);
                polygon.push_back(id);
            }
            for (std::size_t k = 1; k + 1 < polygon.size(); ++k) {
                data.indices.insert(data.indices.end(), {polygon[0], polygon[k], polygon[k + 1]});
            }
        }
    }
    if (normals.empty()) {
        data.ComputeNormals();
    }
    return data;
}

// ---------------------------------------------------------------------------------------------
// Forme

namespace shapes {

MeshData Cylinder(float radius, float height, unsigned int segments, bool caps)
{
    MeshData d;
    for (unsigned int i = 0; i <= segments; ++i) {
        const float a = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
        const glm::vec3 n(std::cos(a), 0.0f, -std::sin(a));
        for (int k = 0; k < 2; ++k) {
            Vertex v;
            v.position = n * radius + glm::vec3(0.0f, k * height, 0.0f);
            v.normal = n;
            v.texCoords = {static_cast<float>(i) / static_cast<float>(segments), static_cast<float>(k)};
            d.vertices.push_back(v);
        }
    }
    for (unsigned int i = 0; i < segments; ++i) {
        const std::uint32_t a = 2 * i;
        d.indices.insert(d.indices.end(), {a, a + 2, a + 1, a + 1, a + 2, a + 3});
    }
    if (caps) {
        for (int k = 0; k < 2; ++k) {
            const auto center = static_cast<std::uint32_t>(d.vertices.size());
            Vertex c;
            c.position = {0.0f, k * height, 0.0f};
            c.normal = {0.0f, k ? 1.0f : -1.0f, 0.0f};
            c.texCoords = {0.5f, 0.5f};
            d.vertices.push_back(c);
            for (unsigned int i = 0; i <= segments; ++i) {
                const float a = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
                Vertex v = c;
                v.position = {std::cos(a) * radius, k * height, -std::sin(a) * radius};
                v.texCoords = {0.5f + 0.5f * std::cos(a), 0.5f + 0.5f * std::sin(a)};
                d.vertices.push_back(v);
            }
            for (unsigned int i = 0; i < segments; ++i) {
                const std::uint32_t a = center + 1 + i;
                if (k) d.indices.insert(d.indices.end(), {center, a, a + 1});
                else d.indices.insert(d.indices.end(), {center, a + 1, a});
            }
        }
    }
    return d;
}

MeshData Cone(float radius, float height, unsigned int segments)
{
    MeshData d;
    const float slope = radius / height;
    for (unsigned int i = 0; i <= segments; ++i) {
        const float a = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
        const glm::vec3 dir(std::cos(a), 0.0f, -std::sin(a));
        const glm::vec3 n = glm::normalize(glm::vec3(dir.x, slope, dir.z));
        Vertex base, tip;
        base.position = dir * radius;
        base.normal = n;
        base.texCoords = {static_cast<float>(i) / static_cast<float>(segments), 0.0f};
        tip.position = {0.0f, height, 0.0f};
        tip.normal = n;
        tip.texCoords = {static_cast<float>(i) / static_cast<float>(segments), 1.0f};
        d.vertices.push_back(base);
        d.vertices.push_back(tip);
    }
    for (unsigned int i = 0; i < segments; ++i) {
        const std::uint32_t a = 2 * i;
        d.indices.insert(d.indices.end(), {a, a + 2, a + 1});
    }
    const auto center = static_cast<std::uint32_t>(d.vertices.size());
    Vertex c;
    c.normal = {0.0f, -1.0f, 0.0f};
    d.vertices.push_back(c);
    for (unsigned int i = 0; i <= segments; ++i) {
        const float a = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
        Vertex v = c;
        v.position = {std::cos(a) * radius, 0.0f, -std::sin(a) * radius};
        d.vertices.push_back(v);
    }
    for (unsigned int i = 0; i < segments; ++i) {
        d.indices.insert(d.indices.end(), {center, center + 2 + i, center + 1 + i});
    }
    return d;
}

MeshData Torus(float R, float r, unsigned int majorSegments, unsigned int minorSegments)
{
    MeshData d;
    for (unsigned int i = 0; i <= majorSegments; ++i) {
        const float a = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(majorSegments);
        const glm::vec3 center(std::cos(a) * R, 0.0f, std::sin(a) * R);
        for (unsigned int j = 0; j <= minorSegments; ++j) {
            const float b = glm::two_pi<float>() * static_cast<float>(j) / static_cast<float>(minorSegments);
            const glm::vec3 n = glm::vec3(std::cos(a) * std::cos(b), std::sin(b), std::sin(a) * std::cos(b));
            Vertex v;
            v.position = center + n * r;
            v.normal = n;
            v.texCoords = {static_cast<float>(i) / static_cast<float>(majorSegments),
                           static_cast<float>(j) / static_cast<float>(minorSegments)};
            d.vertices.push_back(v);
        }
    }
    const std::uint32_t ring = minorSegments + 1;
    for (unsigned int i = 0; i < majorSegments; ++i) {
        for (unsigned int j = 0; j < minorSegments; ++j) {
            const std::uint32_t a = i * ring + j, b = a + ring;
            d.indices.insert(d.indices.end(), {a, a + 1, b, a + 1, b + 1, b});
        }
    }
    return d;
}

MeshData Transformed(MeshData data, const glm::mat4& m)
{
    const glm::mat3 n = Transform::NormalMatrix(m);
    for (auto& v : data.vertices) {
        v.position = glm::vec3(m * glm::vec4(v.position, 1.0f));
        v.normal = glm::normalize(n * v.normal);
        v.tangent = glm::normalize(glm::mat3(m) * v.tangent);
    }
    // O oglindire (determinant negativ) inverseaza ordinea varfurilor.
    if (glm::determinant(glm::mat3(m)) < 0.0f) {
        for (std::size_t i = 0; i + 2 < data.indices.size(); i += 3) {
            std::swap(data.indices[i + 1], data.indices[i + 2]);
        }
    }
    return data;
}

MeshData Colored(MeshData data, const glm::vec4& color)
{
    for (auto& v : data.vertices) {
        v.color = color;
    }
    return data;
}

void Append(MeshData& dst, const MeshData& src)
{
    const auto base = static_cast<std::uint32_t>(dst.vertices.size());
    dst.vertices.insert(dst.vertices.end(), src.vertices.begin(), src.vertices.end());
    for (auto i : src.indices) {
        dst.indices.push_back(base + i);
    }
}

void Add(MeshData& dst, const MeshData& src, const glm::mat4& matrix, const glm::vec4& color)
{
    Append(dst, Colored(Transformed(src, matrix), color));
}

} // namespace shapes

// ---------------------------------------------------------------------------------------------
// Texturi

gl::Texture2D MakeTexture(int width, int height, const std::vector<std::uint8_t>& rgba, bool mipmaps, unsigned int wrap)
{
    gl::Texture2D texture(width, height, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
    texture.Bind(0);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    if (mipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
        texture.SetFilter(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
    } else {
        texture.SetFilter(GL_LINEAR, GL_LINEAR);
    }
    texture.SetWrap(wrap, wrap);
    return texture;
}

gl::Texture2D MakeTexture(int width, int height, const std::function<glm::vec4(float, float)>& f, bool mipmaps)
{
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * height * 4);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const glm::vec4 c = glm::clamp(f((static_cast<float>(x) + 0.5f) / static_cast<float>(width),
                                             (static_cast<float>(y) + 0.5f) / static_cast<float>(height)),
                                           0.0f, 1.0f);
            const std::size_t i = (static_cast<std::size_t>(y) * width + x) * 4;
            for (int k = 0; k < 4; ++k) {
                pixels[i + k] = static_cast<std::uint8_t>(c[k] * 255.0f + 0.5f);
            }
        }
    }
    return MakeTexture(width, height, pixels, mipmaps);
}

gl::Texture2D LoadTexture(const std::string& path, bool mipmaps)
{
    gl::TextureOptions options;
    options.mipmaps = mipmaps;
    if (!mipmaps) {
        options.minFilter = GL_LINEAR;
    }
    return gl::Texture2D(path, options);
}

// ---------------------------------------------------------------------------------------------
// HUD

void Hud(const char* title, const std::vector<std::string>& lines)
{
#if WEBGL3D_WITH_IMGUI
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.45f);
    ImGui::Begin("##hud", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
    ImGui::TextUnformatted(title);
    ImGui::Text("%.0f FPS (%.1f ms)", ImGui::GetIO().Framerate, 1000.0f / std::max(ImGui::GetIO().Framerate, 1.0f));
    ImGui::Separator();
    for (const auto& line : lines) {
        ImGui::TextUnformatted(line.c_str());
    }
    ImGui::End();
#else
    (void)title;
    (void)lines;
#endif
}

void HudBanner(const std::string& text, const glm::vec4& color)
{
#if WEBGL3D_WITH_IMGUI
    const ImVec2 size = ImGui::GetIO().DisplaySize;
    ImDrawList* draw = ImGui::GetForegroundDrawList();
    const float scale = 2.0f;
    const ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
    const ImVec2 pos((size.x - textSize.x * scale) * 0.5f, size.y * 0.25f);
    draw->AddRectFilled(ImVec2(pos.x - 16, pos.y - 10), ImVec2(pos.x + textSize.x * scale + 16, pos.y + textSize.y * scale + 10),
                        IM_COL32(0, 0, 0, 140), 8.0f);
    draw->AddText(ImGui::GetFont(), ImGui::GetFontSize() * scale, pos,
                  ImGui::ColorConvertFloat4ToU32(ImVec4(color.r, color.g, color.b, color.a)), text.c_str());
#else
    (void)text;
    (void)color;
#endif
}

// ---------------------------------------------------------------------------------------------
// Utilitare

float Hash(float x)
{
    const float s = std::sin(x * 12.9898f + 78.233f) * 43758.5453f;
    return s - std::floor(s);
}

float Random01(std::uint32_t& state)
{
    state = state * 1664525u + 1013904223u;
    return static_cast<float>(state >> 8) / static_cast<float>(1u << 24);
}

glm::vec3 RandomInBox(std::uint32_t& state, const glm::vec3& halfSize)
{
    return glm::vec3(Random01(state) * 2.0f - 1.0f, Random01(state) * 2.0f - 1.0f, Random01(state) * 2.0f - 1.0f) *
           halfSize;
}

void ScreenRay(const Camera& camera, float aspect, glm::vec2 mouse, glm::vec2 windowSize, glm::vec3& origin,
               glm::vec3& direction)
{
    const glm::vec2 ndc(mouse.x / windowSize.x * 2.0f - 1.0f, 1.0f - mouse.y / windowSize.y * 2.0f);
    const glm::mat4 inv = glm::inverse(camera.ProjectionMatrix(aspect) * camera.ViewMatrix());
    glm::vec4 a = inv * glm::vec4(ndc, -1.0f, 1.0f);
    glm::vec4 b = inv * glm::vec4(ndc, 1.0f, 1.0f);
    a /= a.w;
    b /= b.w;
    origin = glm::vec3(a);
    direction = glm::normalize(glm::vec3(b - a));
}

} // namespace webgl3d::proiect
