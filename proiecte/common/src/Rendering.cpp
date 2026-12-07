#include "proiect/Common.h"

#include <GLES3/gl3.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

namespace webgl3d::proiect {

namespace {

bool FileExists(const std::string& path)
{
    std::ifstream f(path);
    return f.good();
}

std::string FindInclude(const std::string& name, const std::string& fromDir)
{
    for (const std::string& dir : {fromDir, std::string("/common/shaders"), std::string("/extra/shaders")}) {
        const std::string candidate = dir + "/" + name;
        if (FileExists(candidate)) {
            return candidate;
        }
    }
    throw std::runtime_error("Nu gasesc fisierul inclus: " + name);
}

std::string Expand(const std::string& path, std::set<std::string>& seen)
{
    if (!seen.insert(path).second) {
        return ""; // fiecare fisier se include o singura data
    }
    const std::string source = paths::ReadTextFile(path);
    const std::string dir = std::filesystem::path(path).parent_path().string();
    std::istringstream in(source);
    std::ostringstream out;
    std::string line;
    while (std::getline(in, line)) {
        const auto pos = line.find("#include");
        if (pos != std::string::npos && line.find_first_not_of(" \t") == pos) {
            const auto a = line.find('"');
            const auto b = line.find('"', a + 1);
            out << Expand(FindInclude(line.substr(a + 1, b - a - 1), dir), seen) << "\n";
        } else {
            out << line << "\n";
        }
    }
    return out.str();
}

// #version trebuie sa fie prima linie: definitiile se pun imediat dupa ea.
std::string WithDefines(const std::string& source, const std::vector<std::string>& defines)
{
    const auto end = source.find('\n');
    std::string result = source.substr(0, end + 1);
    for (const auto& d : defines) {
        result += "#define " + d + "\n";
    }
    return result + source.substr(end + 1);
}

std::string WriteTemp(const std::string& original, const std::string& text)
{
    static int counter = 0;
    std::filesystem::create_directories("/tmp/shaders");
    const std::string path = "/tmp/shaders/" + std::to_string(counter++) + "_" +
                             std::filesystem::path(original).filename().string();
    std::ofstream(path) << text;
    return path;
}

} // namespace

gl::Shader LoadShader(const std::string& vertexPath, const std::string& fragmentPath,
                      const std::vector<std::string>& defines)
{
    std::vector<std::string> vs = defines, fs = defines;
    vs.push_back("VERTEX");
    fs.push_back("FRAGMENT");
    std::set<std::string> seenV, seenF;
    const std::string v = WriteTemp(vertexPath, WithDefines(Expand(vertexPath, seenV), vs));
    const std::string f = WriteTemp(fragmentPath, WithDefines(Expand(fragmentPath, seenF), fs));
    gl::Shader shader(v, f);
    BindUniformBlock(shader, "Frame", kFrameBinding);
    // Harta de umbre (frame.glsl) sta mereu pe unitatea kShadowTextureUnit; altfel ar citi unitatea 0.
    const GLint shadowMap = glGetUniformLocation(shader.Id(), "uShadowMap");
    if (shadowMap >= 0) {
        glUseProgram(shader.Id());
        glUniform1i(shadowMap, kShadowTextureUnit);
        glUseProgram(0);
    }
    return shader;
}

void BindUniformBlock(const gl::Shader& shader, const char* name, unsigned int binding)
{
    const GLuint index = glGetUniformBlockIndex(shader.Id(), name);
    if (index != GL_INVALID_INDEX) {
        glUniformBlockBinding(shader.Id(), index, binding);
    }
}

// ---------------------------------------------------------------------------------------------

namespace {

// Aceeasi asezare in memorie ca blocul Frame din frame.glsl (std140: totul pe vec4).
struct FrameBlock {
    glm::mat4 view;
    glm::mat4 projection;
    glm::mat4 shadowMatrix;
    glm::vec4 cameraPosition;
    glm::vec4 sunDirection;
    glm::vec4 sunColor;
    glm::vec4 ambient;
    glm::vec4 fogColor;
    glm::vec4 clipPlane;
    glm::ivec4 lightCounts;
    glm::vec4 pointPosRadius[kMaxPointLights];
    glm::vec4 pointColor[kMaxPointLights];
    glm::vec4 spotPosRange[kMaxSpotLights];
    glm::vec4 spotDirOuter[kMaxSpotLights];
    glm::vec4 spotColorInner[kMaxSpotLights];
};
static_assert(sizeof(FrameBlock) == 1712);

} // namespace

FrameUniforms::FrameUniforms()
{
    glGenBuffers(1, &ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(FrameBlock), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

FrameUniforms::~FrameUniforms()
{
    glDeleteBuffers(1, &ubo);
}

void FrameUniforms::SetCamera(const glm::mat4& v, const glm::mat4& p, const glm::vec3& position)
{
    view = v;
    projection = p;
    cameraPosition = position;
}

void FrameUniforms::SetShadow(bool enabled, const glm::mat4& lightMatrix, float bias)
{
    shadowEnabled = enabled;
    shadowMatrix = lightMatrix;
    shadowBias = bias;
}

void FrameUniforms::Upload()
{
    FrameBlock b{};
    b.view = view;
    b.projection = projection;
    b.shadowMatrix = shadowMatrix;
    b.cameraPosition = glm::vec4(cameraPosition, time);
    b.sunDirection = glm::vec4(glm::normalize(environment.sunDirection), environment.dayFactor);
    b.sunColor = glm::vec4(environment.sunColor, shadowEnabled ? 1.0f : 0.0f);
    b.ambient = glm::vec4(environment.ambient, shadowBias);
    b.fogColor = glm::vec4(environment.fogColor, environment.fogDensity);
    b.clipPlane = clipPlane;
    const int points = std::min<int>(static_cast<int>(lights.points.size()), kMaxPointLights);
    const int spots = std::min<int>(static_cast<int>(lights.spots.size()), kMaxSpotLights);
    b.lightCounts = {points, spots, 0, 0};
    for (int i = 0; i < points; ++i) {
        const auto& l = lights.points[i];
        b.pointPosRadius[i] = glm::vec4(l.position, l.radius);
        b.pointColor[i] = glm::vec4(l.color * l.intensity, 0.0f);
    }
    for (int i = 0; i < spots; ++i) {
        const auto& l = lights.spots[i];
        b.spotPosRange[i] = glm::vec4(l.position, l.range);
        b.spotDirOuter[i] = glm::vec4(glm::normalize(l.direction), std::cos(glm::radians(l.outerDegrees)));
        b.spotColorInner[i] = glm::vec4(l.color * l.intensity, std::cos(glm::radians(l.innerDegrees)));
    }
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(b), &b);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    glBindBufferBase(GL_UNIFORM_BUFFER, kFrameBinding, ubo);
}

Environment DayNight(float hours, float fogDensity)
{
    Environment e;
    hours = std::fmod(std::fmod(hours, 24.0f) + 24.0f, 24.0f);
    // Unghiul soarelui: 6:00 rasare (est = +X), 12:00 sus, 18:00 apune (vest = -X).
    const float angle = (hours - 6.0f) / 12.0f * glm::pi<float>();
    const glm::vec3 sun = glm::normalize(glm::vec3(std::cos(angle), std::sin(angle), 0.35f));
    const float elevation = sun.y;
    const float day = glm::smoothstep(-0.12f, 0.18f, elevation);
    const float dusk = glm::clamp(1.0f - std::abs(elevation) * 4.0f, 0.0f, 1.0f); // apus / rasarit

    e.dayFactor = day;
    if (elevation > -0.05f) {
        e.sunDirection = sun;
        e.sunColor = glm::mix(glm::vec3(1.0f, 0.55f, 0.3f), glm::vec3(1.0f, 0.96f, 0.88f), glm::smoothstep(0.0f, 0.35f, elevation)) *
                     glm::smoothstep(-0.05f, 0.08f, elevation) * 1.1f;
    } else {
        // Noaptea lumina principala este luna, de partea opusa soarelui.
        e.sunDirection = glm::normalize(glm::vec3(-sun.x, -sun.y, 0.25f));
        e.sunColor = glm::vec3(0.18f, 0.22f, 0.35f);
    }
    e.ambient = glm::mix(glm::vec3(0.035f, 0.04f, 0.07f), glm::vec3(0.30f, 0.32f, 0.36f), day);
    e.skyTop = glm::mix(glm::vec3(0.01f, 0.015f, 0.04f), glm::vec3(0.22f, 0.42f, 0.82f), day);
    e.skyHorizon = glm::mix(glm::vec3(0.03f, 0.04f, 0.08f), glm::vec3(0.68f, 0.78f, 0.92f), day);
    e.skyHorizon = glm::mix(e.skyHorizon, glm::vec3(0.95f, 0.55f, 0.35f), dusk * 0.6f);
    e.fogColor = e.skyHorizon;
    e.fogDensity = fogDensity;
    return e;
}

// ---------------------------------------------------------------------------------------------

InstanceBuffer::InstanceBuffer()
{
    glGenBuffers(1, &modelBuffer);
    glGenBuffers(1, &colorBuffer);
}

InstanceBuffer::~InstanceBuffer()
{
    glDeleteBuffers(1, &modelBuffer);
    glDeleteBuffers(1, &colorBuffer);
}

void InstanceBuffer::Attach(const Mesh& mesh) const
{
    mesh.Vao().Bind();
    glBindBuffer(GL_ARRAY_BUFFER, modelBuffer);
    for (int i = 0; i < 4; ++i) {
        glEnableVertexAttribArray(5 + i);
        glVertexAttribPointer(5 + i, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4),
                              reinterpret_cast<const void*>(sizeof(glm::vec4) * i));
        glVertexAttribDivisor(5 + i, 1);
    }
    glBindBuffer(GL_ARRAY_BUFFER, colorBuffer);
    glEnableVertexAttribArray(9);
    glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, sizeof(glm::vec4), nullptr);
    glVertexAttribDivisor(9, 1);
    gl::VertexArray::Unbind();
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void InstanceBuffer::Set(const std::vector<glm::mat4>& models, const std::vector<glm::vec4>& colors)
{
    count = static_cast<int>(models.size());
    glBindBuffer(GL_ARRAY_BUFFER, modelBuffer);
    glBufferData(GL_ARRAY_BUFFER, models.size() * sizeof(glm::mat4), models.data(), GL_DYNAMIC_DRAW);
    std::vector<glm::vec4> c = colors;
    c.resize(models.size(), glm::vec4(1.0f));
    glBindBuffer(GL_ARRAY_BUFFER, colorBuffer);
    glBufferData(GL_ARRAY_BUFFER, c.size() * sizeof(glm::vec4), c.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// ---------------------------------------------------------------------------------------------

void LitRenderer::Init()
{
    shader = LoadShader(CommonShader("lit.vert"), CommonShader("lit.frag"));
    white = MakeTexture(1, 1, std::vector<std::uint8_t>{255, 255, 255, 255}, false);
    shader.Use();
    shader.Set("uTexture", 0);
    shader.Set("uShadowMap", kShadowTextureUnit);
}

void LitRenderer::Apply(const glm::mat4& model, const Material& m, bool instanced) const
{
    shader.Use();
    shader.Set("uModel", model);
    shader.Set("uInstanced", instanced);
    shader.Set("uColor", m.color);
    shader.Set("uUvScale", m.uvScale);
    shader.Set("uEmissive", m.emissive);
    shader.Set("uShininess", m.shininess);
    shader.Set("uSpecular", m.specular);
    shader.Set("uVertexColor", m.vertexColor);
    shader.Set("uUnlit", m.unlit);
    shader.Set("uFog", m.fog);
    (m.texture ? *m.texture : white).Bind(0);
    // Atributele de instanta lipsa au valoarea implicita (0,0,0,1): o setam la alb.
    if (!instanced) {
        glVertexAttrib4f(9, 1.0f, 1.0f, 1.0f, 1.0f);
    }
    if (!m.vertexColor) {
        glVertexAttrib4f(4, 1.0f, 1.0f, 1.0f, 1.0f);
    }
}

void LitRenderer::Draw(const Mesh& mesh, const glm::mat4& model, const Material& material) const
{
    Apply(model, material, false);
    mesh.Draw();
}

void LitRenderer::DrawInstanced(const Mesh& mesh, const InstanceBuffer& instances, const Material& material,
                                const glm::mat4& model) const
{
    if (instances.Count() == 0) {
        return;
    }
    Apply(model, material, true);
    mesh.DrawInstanced(instances.Count());
}

// ---------------------------------------------------------------------------------------------

namespace {

// Directia care corespunde pixelului (u, v) in [-1, 1] pe fata 'face' a unui cubemap (conventia OpenGL).
glm::vec3 CubeDirection(int face, float u, float v)
{
    switch (face) {
    case 0: return {1.0f, -v, -u};
    case 1: return {-1.0f, -v, u};
    case 2: return {u, 1.0f, v};
    case 3: return {u, -1.0f, -v};
    case 4: return {u, -v, 1.0f};
    default: return {-u, -v, -1.0f};
    }
}

} // namespace

void Sky::Init(std::uint32_t seed, int faceSize)
{
    shader = LoadShader(CommonShader("sky.vert"), CommonShader("sky.frag"));
    cube.emplace(geometry::SkyboxCube());

    // Cubemap-ul procedural: R = stele (puncte rare, de intensitati diferite), G = nori (fBm).
    const PerlinNoise noise(seed);
    glGenTextures(1, &cubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(faceSize) * faceSize * 4);
    for (int face = 0; face < 6; ++face) {
        for (int y = 0; y < faceSize; ++y) {
            for (int x = 0; x < faceSize; ++x) {
                const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(faceSize) * 2.0f - 1.0f;
                const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(faceSize) * 2.0f - 1.0f;
                const glm::vec3 d = glm::normalize(CubeDirection(face, u, v));
                // Norii: zgomot pe planul "cerului" (proiectia pe y), ca sa para turtiti spre orizont.
                const glm::vec2 plane = glm::vec2(d.x, d.z) / (std::abs(d.y) + 0.25f);
                const float clouds = static_cast<float>(noise.Fbm(plane.x * 1.6 + 10.0, plane.y * 1.6 - 3.0, 5, 0.55));
                const float h = Hash(static_cast<float>(face * 977 + y * 131 + x * 7 + static_cast<int>(seed)));
                const float star = h > 0.9975f ? (h - 0.9975f) / 0.0025f : 0.0f;
                const std::size_t i = (static_cast<std::size_t>(y) * faceSize + x) * 4;
                pixels[i + 0] = static_cast<std::uint8_t>(std::min(star * 255.0f, 255.0f));
                pixels[i + 1] = static_cast<std::uint8_t>(glm::clamp(clouds * 1.6f - 0.3f, 0.0f, 1.0f) * 255.0f);
                pixels[i + 2] = 0;
                pixels[i + 3] = 255;
            }
        }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGBA8, faceSize, faceSize, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, pixels.data());
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void Sky::Draw(const Environment& env, float /*time*/, float cloudCover) const
{
    shader.Use();
    shader.Set("uSkyMap", 0);
    shader.Set("uSkyTop", env.skyTop);
    shader.Set("uSkyHorizon", env.skyHorizon);
    shader.Set("uCloudCover", cloudCover);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
    GLint depthFunc = GL_LESS;
    glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    cube->Draw();
    glDepthMask(GL_TRUE);
    glDepthFunc(static_cast<GLenum>(depthFunc));
}

// ---------------------------------------------------------------------------------------------

WaveSet WaveSet::Calm()
{
    WaveSet s;
    s.waves = {Wave{{1.0f, 0.2f}, 0.18f, 14.0f, 0.4f, 1.6f}, Wave{{0.3f, 1.0f}, 0.10f, 7.0f, 0.4f, 1.2f},
               Wave{{-0.7f, 0.6f}, 0.06f, 4.0f, 0.3f, 1.0f}, Wave{{0.8f, -0.5f}, 0.04f, 2.5f, 0.3f, 0.8f}};
    return s;
}

WaveSet WaveSet::Ocean()
{
    WaveSet s;
    s.waves = {Wave{{1.0f, 0.15f}, 1.2f, 60.0f, 0.6f, 6.0f}, Wave{{0.6f, 0.8f}, 0.6f, 31.0f, 0.55f, 4.5f},
               Wave{{-0.4f, 1.0f}, 0.3f, 17.0f, 0.5f, 3.2f}, Wave{{0.9f, -0.6f}, 0.15f, 8.0f, 0.4f, 2.2f}};
    return s;
}

void WaveSet::Apply(const gl::Shader& shader, float time) const
{
    shader.Use();
    glm::vec4 a[4];
    glm::vec2 b[4];
    for (int i = 0; i < 4; ++i) {
        a[i] = glm::vec4(waves[i].direction, waves[i].amplitude, waves[i].wavelength);
        b[i] = glm::vec2(waves[i].steepness, waves[i].speed);
    }
    glUniform4fv(shader.UniformLocation("uWaveA[0]"), 4, &a[0].x);
    glUniform2fv(shader.UniformLocation("uWaveB[0]"), 4, &b[0].x);
    shader.Set("uWaveTime", time);
}

glm::vec3 WaveSet::Offset(glm::vec2 xz, float time, glm::vec3* normal) const
{
    glm::vec3 offset(0.0f), tx(1.0f, 0.0f, 0.0f), tz(0.0f, 0.0f, 1.0f);
    const float n = static_cast<float>(waves.size());
    for (const Wave& w : waves) {
        const glm::vec2 d = glm::normalize(w.direction);
        const float k = glm::two_pi<float>() / w.wavelength;
        const float q = w.steepness / (k * w.amplitude * n + 1e-4f);
        const float f = k * glm::dot(d, xz) - w.speed * k * time;
        const float c = std::cos(f), s = std::sin(f);
        const float a = w.amplitude;
        offset += glm::vec3(q * a * d.x * c, a * s, q * a * d.y * c);
        tx += glm::vec3(-q * d.x * d.x * k * a * s, d.x * k * a * c, -q * d.x * d.y * k * a * s);
        tz += glm::vec3(-q * d.x * d.y * k * a * s, d.y * k * a * c, -q * d.y * d.y * k * a * s);
    }
    if (normal) {
        *normal = glm::normalize(glm::cross(tz, tx));
    }
    return offset;
}

} // namespace webgl3d::proiect
