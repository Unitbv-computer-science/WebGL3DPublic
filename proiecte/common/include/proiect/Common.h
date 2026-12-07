#pragma once

// Biblioteca comuna a proiectelor (webgl3d::proiect). Contine doar lucruri facute deja la laborator,
// adunate intr-un singur loc, ca proiectul sa porneasca de la o scena care merge:
//   - LoadShader: shadere cu #include "fisier.glsl" (GLSL ES nu are #include)
//   - FrameUniforms: blocul uniform "Frame" (camera, soare, ceata, lumini punctuale si spot) - lab10
//   - LitRenderer: desenarea unui Mesh cu Phong + material (culoare, textura, emisie)      - lab09, lab10
//   - InstanceBuffer: matrici (si culori) pe instanta pentru DrawInstanced                  - lab07
//   - Sky + DayNight: skybox (cubemap generat procedural) cu ciclu zi-noapte               - lab08
//   - Heightfield: teren din relief SRTM (PNG pe 16 biti) sau din zgomot, cu HeightAt()
//   - CameraRig: camera libera, din spatele obiectului (third-person) sau din cabina
//   - Spline: curba Catmull-Rom parcursa cu viteza constanta (drumuri, cai ferate)
//   - LoadObj, forme (cilindru, con, tor) si texturi generate din cod
//   - Hud: FPS, comenzi si mesaje, cu ImGui
//   - Audio (Audio.h): sunete din fisiere, cu Web Audio (ambianta, efecte, sunet 3D)

#include <webgl3d/webgl3d.h>

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace webgl3d::proiect {

// ---------------------------------------------------------------------------------------------
// Cai catre fisiere

// Fisier din folderul assets/ al proiectului (comun pentru starter si solution).
inline std::string Asset(const std::string& relative) { return "/proiect/assets/" + relative; }
// Shader din biblioteca comuna (proiecte/common/shaders).
inline std::string CommonShader(const std::string& name) { return "/common/shaders/" + name; }

// ---------------------------------------------------------------------------------------------
// Shadere cu #include

// Citeste cele doua fisiere, inlocuieste liniile #include "x.glsl" cu fisierul x.glsl (cautat langa
// shader, apoi in /common/shaders si /extra/shaders) si adauga #define-urile date dupa #version.
gl::Shader LoadShader(const std::string& vertexPath, const std::string& fragmentPath,
                      const std::vector<std::string>& defines = {});

// Leaga blocul uniform 'name' al programului la binding point-ul dat (GLSL ES 3.00 nu are binding=).
void BindUniformBlock(const gl::Shader& shader, const char* name, unsigned int binding);

// ---------------------------------------------------------------------------------------------
// Lumini si mediu

struct PointLight {
    glm::vec3 position{0.0f};
    float radius = 10.0f; // dincolo de aceasta distanta lumina nu mai conteaza
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
};

struct SpotLight {
    glm::vec3 position{0.0f};
    float range = 40.0f;
    glm::vec3 direction{0.0f, -1.0f, 0.0f};
    float innerDegrees = 12.0f;
    float outerDegrees = 22.0f;
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
};

// Lumina "de fundal" a scenei: soarele (sau luna), lumina ambientala si ceata.
struct Environment {
    glm::vec3 sunDirection{0.3f, 0.8f, 0.4f}; // directia SPRE soare (normalizata)
    glm::vec3 sunColor{1.0f, 0.95f, 0.85f};
    glm::vec3 ambient{0.25f, 0.28f, 0.32f};
    glm::vec3 fogColor{0.62f, 0.72f, 0.85f};
    float fogDensity = 0.0f;   // ceata exponentiala: factor = exp(-(d * density)^2)
    float dayFactor = 1.0f;    // 1 = zi, 0 = noapte (pentru cer, stele, luminile oraselor)
    glm::vec3 skyTop{0.25f, 0.45f, 0.85f};
    glm::vec3 skyHorizon{0.70f, 0.80f, 0.92f};
};

// Mediul pentru o ora din zi (0..24). Soarele rasare la 6, apune la 18; noaptea "soarele" e luna.
Environment DayNight(float hours, float fogDensity = 0.0f);

struct LightSet {
    std::vector<PointLight> points; // primele kMaxPointLights sunt trimise la GPU
    std::vector<SpotLight> spots;   // primele kMaxSpotLights
    void Clear() { points.clear(); spots.clear(); }
};

constexpr int kMaxPointLights = 32;
constexpr int kMaxSpotLights = 8;
constexpr unsigned int kFrameBinding = 0;
constexpr int kShadowTextureUnit = 7;

// Blocul uniform "Frame" (vezi shaders/frame.glsl). Se actualizeaza o data pe cadru si e folosit
// de toate programele care includ frame.glsl.
class FrameUniforms {
public:
    FrameUniforms();
    ~FrameUniforms();
    FrameUniforms(const FrameUniforms&) = delete;
    FrameUniforms& operator=(const FrameUniforms&) = delete;

    void SetCamera(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& position);
    void SetCamera(const Camera& camera, float aspect)
    {
        SetCamera(camera.ViewMatrix(), camera.ProjectionMatrix(aspect), camera.Position());
    }
    void SetEnvironment(const Environment& env) { environment = env; }
    void SetLights(const LightSet& set) { lights = set; }
    void SetTime(float t) { time = t; }
    // Planul de taiere: se pastreaza doar punctele cu dot(plane, (p, 1)) >= 0. (0,0,0,0) = dezactivat.
    void SetClipPlane(const glm::vec4& plane) { clipPlane = plane; }
    // Umbre (le calculeaza ShadowMap din proiect_extra); matricea duce din lume in [0,1]^3.
    void SetShadow(bool enabled, const glm::mat4& lightMatrix = glm::mat4(1.0f), float bias = 0.002f);

    // Copiaza datele in UBO-ul legat la kFrameBinding. Apelati dupa ce ati setat tot.
    void Upload();

    const glm::mat4& View() const { return view; }
    const glm::mat4& Projection() const { return projection; }
    const glm::vec3& CameraPosition() const { return cameraPosition; }
    const Environment& Env() const { return environment; }

private:
    unsigned int ubo = 0;
    glm::mat4 view{1.0f}, projection{1.0f}, shadowMatrix{1.0f};
    glm::vec3 cameraPosition{0.0f};
    Environment environment;
    LightSet lights;
    glm::vec4 clipPlane{0.0f};
    float time = 0.0f;
    bool shadowEnabled = false;
    float shadowBias = 0.002f;
};

// ---------------------------------------------------------------------------------------------
// Materiale si desenare

struct Material {
    glm::vec4 color{1.0f};                    // culoarea de baza (alpha < 1 => transparent)
    const gl::Texture2D* texture = nullptr;   // inmultita cu color
    glm::vec2 uvScale{1.0f};
    glm::vec3 emissive{0.0f};                 // lumina proprie (geamuri noaptea, lasere, lava)
    float shininess = 32.0f;
    float specular = 0.25f;
    bool vertexColor = false;                 // foloseste si culoarea din varfuri (aColor)
    bool unlit = false;                       // fara iluminare (marcaje, HUD 3D)
    bool fog = true;
};

// Matrici de model (si culori) pe instanta, legate la locatiile 5..8 (mat4) si 9 (vec4) ale unui VAO.
class InstanceBuffer {
public:
    InstanceBuffer();
    ~InstanceBuffer();
    InstanceBuffer(const InstanceBuffer&) = delete;
    InstanceBuffer& operator=(const InstanceBuffer&) = delete;

    // Leaga buffer-ele la VAO-ul mesh-ului (o singura data per mesh).
    void Attach(const Mesh& mesh) const;
    void Set(const std::vector<glm::mat4>& models, const std::vector<glm::vec4>& colors = {});
    int Count() const { return count; }

private:
    unsigned int modelBuffer = 0;
    unsigned int colorBuffer = 0;
    int count = 0;
};

// Desenare cu programul comun lit.vert/lit.frag: Phong cu soare + lumini punctuale/spot din Frame,
// ceata, umbre (daca sunt activate in Frame), textura si emisie.
class LitRenderer {
public:
    void Init();
    void Draw(const Mesh& mesh, const glm::mat4& model, const Material& material) const;
    void DrawInstanced(const Mesh& mesh, const InstanceBuffer& instances, const Material& material,
                       const glm::mat4& model = glm::mat4(1.0f)) const;
    const gl::Shader& Program() const { return shader; }

private:
    void Apply(const glm::mat4& model, const Material& material, bool instanced) const;
    gl::Shader shader;
    gl::Texture2D white;
};

// ---------------------------------------------------------------------------------------------
// Cer

// Skybox: un cubemap generat la pornire (R = stele, G = nori) amestecat in shader cu un gradient
// care depinde de pozitia soarelui. cloudCover = 0 (senin) .. 1 (innorat).
class Sky {
public:
    void Init(std::uint32_t seed = 7, int faceSize = 256);
    // Deseneaza cerul ultimul (adancimea 1.0, depth test LEQUAL), cu FrameUniforms deja incarcat.
    void Draw(const Environment& env, float time, float cloudCover = 0.45f) const;
    unsigned int Cubemap() const { return cubemap; }

private:
    gl::Shader shader;
    std::optional<Mesh> cube;
    unsigned int cubemap = 0;
};

// ---------------------------------------------------------------------------------------------
// Teren

// Grila de inaltimi: heights[z * width + x], in metri; celula are cellSize metri.
// Terenul e centrat in origine: x in [-W/2, W/2], z in [-D/2, D/2]; z creste spre sud.
class Heightfield {
public:
    Heightfield() = default;
    Heightfield(int width, int depth, float cellSize);

    // PNG gri pe 16 biti, valoarea pixelului = inaltimea in metri (vezi tools/srtm_crop.py).
    // Randul 0 al imaginii este nordul. verticalScale exagereaza relieful.
    static Heightfield FromPng16(const std::string& path, float cellSize, float verticalScale = 1.0f);
    // Teren procedural cu zgomot Perlin (fBm).
    static Heightfield FromNoise(int width, int depth, float cellSize, float amplitude, float frequency,
                                 int octaves, std::uint32_t seed);

    float HeightAt(float x, float z) const;    // interpolare biliniara; in afara terenului: marginea
    glm::vec3 NormalAt(float x, float z) const;
    bool Contains(float x, float z) const;
    // Intersectia unei raze cu terenul (pas cu pas, apoi bisectie). Intoarce distanta pe raza.
    std::optional<float> Raycast(const glm::vec3& origin, const glm::vec3& direction, float maxDistance) const;

    // Mesh cu un varf la fiecare 'step' celule; texCoords in [0,1] pe tot terenul.
    MeshData BuildMesh(int step = 1) const;

    int Width() const { return width; }
    int Depth() const { return depth; }
    float CellSize() const { return cellSize; }
    float SizeX() const { return static_cast<float>(width - 1) * cellSize; }
    float SizeZ() const { return static_cast<float>(depth - 1) * cellSize; }
    float MinHeight() const { return minHeight; }
    float MaxHeight() const { return maxHeight; }
    float& At(int x, int z) { return heights[static_cast<std::size_t>(z) * width + x]; }
    float At(int x, int z) const { return heights[static_cast<std::size_t>(z) * width + x]; }
    // Aplatizeaza un dreptunghi (pista, oras) la inaltimea data, cu tranzitie lina pe 'blend' metri.
    void Flatten(const glm::vec2& center, const glm::vec2& halfSize, float height, float blend);
    void UpdateRange();

private:
    int width = 0, depth = 0;
    float cellSize = 1.0f;
    float minHeight = 0.0f, maxHeight = 0.0f;
    std::vector<float> heights;
};

// ---------------------------------------------------------------------------------------------
// Camere

// Trei moduri de camera:
//   Free   - CameraController din engine (WASD, click dreapta + mouse)
//   Follow - in spatele obiectului urmarit, la 'distance' si 'height' (third-person)
//   Cockpit - in obiect, la offset-ul dat in coordonatele obiectului
// Tasta C schimba modul (CycleMode).
class CameraRig {
public:
    enum class Mode { Free, Follow, Cockpit };

    explicit CameraRig(Camera& camera) : controller(camera), camera(&camera) {}

    // target = matricea de model a obiectului urmarit (axa -Z locala = inainte, +Y = sus).
    void Update(const Input& input, float dt, const glm::mat4& target);
    void CycleMode();
    // Camera Follow sare direct in pozitie (dupa o teleportare a obiectului).
    void Snap() { firstFollow = true; }
    const char* ModeName() const;

    Mode mode = Mode::Follow;
    float distance = 12.0f;
    float height = 3.5f;
    float smoothing = 6.0f;                // cat de repede ajunge camera Follow in pozitie
    glm::vec3 cockpitOffset{0.0f, 1.0f, 0.0f};
    glm::vec3 cockpitLook{0.0f, 0.0f, -1.0f}; // directia privirii in cabina (local)
    CameraController controller;
    // Daca e setata, camera nu coboara sub aceasta functie (de exemplu terenul) + 'clearance'.
    std::function<float(float, float)> ground;
    float clearance = 1.5f;

private:
    Camera* camera;
    glm::vec3 followPosition{0.0f};
    bool firstFollow = true;
    float orbitYaw = 0.0f;   // click dreapta + mouse in modul Follow roteste in jurul obiectului
    float orbitPitch = 0.0f;
};

// ---------------------------------------------------------------------------------------------
// Curbe

// Catmull-Rom prin punctele de control; parcursa dupa lungimea arcului (viteza constanta).
class Spline {
public:
    Spline() = default;
    Spline(std::vector<glm::vec3> points, bool closed);

    float Length() const { return length; }
    glm::vec3 PositionAt(float distance) const;   // distanta de la inceput, in metri
    glm::vec3 TangentAt(float distance) const;
    // Mesh-ul unei benzi de latime 'width' de-a lungul curbei (drum, sina, pista), cu texCoords
    // u = 0..1 pe latime si v = distanta / uvLength.
    MeshData BuildRibbon(float width, float step, float uvLength, float yOffset = 0.0f) const;
    const std::vector<glm::vec3>& Points() const { return points; }
    bool Closed() const { return closed; }

private:
    glm::vec3 Evaluate(float t) const; // t in [0, segmente]
    std::vector<glm::vec3> points;
    std::vector<float> table; // lungimea cumulata la fiecare esantion
    bool closed = false;
    float length = 0.0f;
    static constexpr int kSamplesPerSegment = 32;
};

// ---------------------------------------------------------------------------------------------
// Modele si texturi

// Parser OBJ (v, vt, vn, f cu poligoane convexe); calculeaza normalele daca lipsesc.
MeshData LoadObj(const std::string& path);

namespace shapes {
MeshData Cylinder(float radius, float height, unsigned int segments = 24, bool caps = true); // axa OY, baza la y=0
MeshData Cone(float radius, float height, unsigned int segments = 24);                        // varful la y=height
MeshData Torus(float majorRadius, float minorRadius, unsigned int majorSegments = 32, unsigned int minorSegments = 16);
// Copie transformata (pozitii, normale, tangente).
MeshData Transformed(MeshData data, const glm::mat4& matrix);
// Pune culoarea in toate varfurile (pentru Material::vertexColor).
MeshData Colored(MeshData data, const glm::vec4& color);
// Adauga 'src' la 'dst' (un singur mesh pentru mai multe piese = un singur draw call).
void Append(MeshData& dst, const MeshData& src);
// Adauga src transformat si colorat.
void Add(MeshData& dst, const MeshData& src, const glm::mat4& matrix, const glm::vec4& color);
} // namespace shapes

// Textura RGBA8 din pixeli (randul 0 = jos).
gl::Texture2D MakeTexture(int width, int height, const std::vector<std::uint8_t>& rgba, bool mipmaps = true,
                          unsigned int wrap = 0x2901 /* GL_REPEAT */);
// Textura generata dintr-o functie f(u, v) -> culoare RGBA in [0,1].
gl::Texture2D MakeTexture(int width, int height, const std::function<glm::vec4(float, float)>& f, bool mipmaps = true);
// Textura dintr-un fisier din assets/ (sRGB = false; culorile din shadere sunt in spatiul liniar aproximativ).
gl::Texture2D LoadTexture(const std::string& path, bool mipmaps = true);

// ---------------------------------------------------------------------------------------------
// HUD

// Fereastra mica din coltul stanga-sus: titlu, FPS si comenzile. Returneaza false fara ImGui.
void Hud(const char* title, const std::vector<std::string>& lines);
// Mesaj mare in mijlocul ecranului (de exemplu "Aterizare reusita").
void HudBanner(const std::string& text, const glm::vec4& color = {1.0f, 1.0f, 1.0f, 1.0f});

// ---------------------------------------------------------------------------------------------
// Valuri Gerstner (aceleasi ca in shaders/waves.glsl)

struct Wave {
    glm::vec2 direction{1.0f, 0.0f};
    float amplitude = 0.5f;
    float wavelength = 20.0f;
    float steepness = 0.5f;
    float speed = 1.5f; // viteza fazei, in metri pe secunda
};

struct WaveSet {
    std::array<Wave, 4> waves;
    static WaveSet Calm();
    static WaveSet Ocean();
    // Trimite valurile la shader (uniformele uWaveA, uWaveB, uWaveTime din waves.glsl).
    void Apply(const gl::Shader& shader, float time) const;
    // Deplasarea suprafetei in punctul (x, z) la momentul t. Pentru inaltimea exacta deasupra
    // unui punct ar trebui inversata deplasarea orizontala; pentru obiecte plutitoare ajunge asa.
    glm::vec3 Offset(glm::vec2 xz, float time, glm::vec3* normal = nullptr) const;
    float HeightAt(glm::vec2 xz, float time) const { return Offset(xz, time).y; }
};

// ---------------------------------------------------------------------------------------------
// Utilitare

float Hash(float x);                        // [0, 1)
glm::vec3 RandomInBox(std::uint32_t& state, const glm::vec3& halfSize);
float Random01(std::uint32_t& state);
// Raza care trece prin pixelul (x, y) al ferestrei (pentru click in scena).
void ScreenRay(const Camera& camera, float aspect, glm::vec2 mouse, glm::vec2 windowSize, glm::vec3& origin,
               glm::vec3& direction);

} // namespace webgl3d::proiect

#include "proiect/Audio.h"
