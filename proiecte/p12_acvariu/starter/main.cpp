// Proiect 12 - Acvariu viu (cod de pornire)
//
// Scena porneste deja: camera (podea, pereti), dulapul cu acvariul (ramele negre, capacul cu banda de LED-uri),
// fundalul lipit pe spatele acvariului, nisipul (un Heightfield, mai inalt in spate), plantele (benzi verticale,
// deocamdata nemiscate) si 26 de pesti din patru specii, construiti din cod (BuildFish), deocamdata
// nemiscati. Camera: WASD + click dreapta. Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

// Interiorul acvariului (metri): 2 m x 0.8 m, fundul la 0.82 m (pe dulap), apa pana la 1.65 m.
constexpr float kHalfX = 1.0f, kHalfZ = 0.4f;
constexpr float kBottom = 0.82f, kTop = 1.72f, kWater = 1.65f;
const glm::vec3 kUp(0.0f, 1.0f, 0.0f);
// Zona in care inoata pestii (departe de sticla, de nisip si de suprafata).
const glm::vec3 kSwimMin(-0.92f, 0.98f, -0.32f), kSwimMax(0.92f, 1.6f, 0.32f);

// Cum arata o specie: proportiile (fata de lungime) si culoarea in functie de pozitia pe corp.
struct FishLook {
    float height = 0.3f, width = 0.15f;
    float dorsal = 0.3f, ventral = 0.0f, tail = 0.5f; // marimea inotatoarelor
    std::function<glm::vec4(float s, float y)> color;  // s: 0 coada .. 1 bot; y: -1 burta .. 1 spate
    int rings = 16, segments = 12;
};

struct Species {
    const char* name;
    float length;   // metri
    float speed;    // m/s, viteza de croaziera
    int count;
    FishLook look;
};

glm::vec4 Mix(glm::vec3 a, glm::vec3 b, float t) { return glm::vec4(glm::mix(a, b, glm::clamp(t, 0.0f, 1.0f)), 1.0f); }

std::vector<Species> MakeSpecies()
{
    std::vector<Species> s;
    // Guppy: corp argintiu-masliniu, coada mare si colorata.
    s.push_back({"guppy", 0.045f, 0.12f, 8, {0.27f, 0.15f, 0.25f, 0.0f, 0.75f, [](float, float y) { return Mix({0.92f, 0.9f, 0.82f}, {0.55f, 0.58f, 0.45f}, y * 0.5f + 0.5f); }}});
    // Caras auriu: portocaliu, burta mai deschisa.
    s.push_back({"caras auriu", 0.11f, 0.08f, 5, {0.4f, 0.22f, 0.25f, 0.12f, 0.55f, [](float s, float y) {
                     glm::vec4 c = Mix({1.0f, 0.78f, 0.45f}, {1.0f, 0.42f, 0.05f}, y * 0.6f + 0.6f);
                     if (s > 0.9f) c *= glm::vec4(1.0f, 0.9f, 0.8f, 1.0f);
                     return c;
                 }}});
    // Scalar: inalt si turtit, argintiu cu dungi verticale negre, inotatoare foarte lungi.
    s.push_back({"scalar", 0.09f, 0.06f, 5, {0.72f, 0.1f, 0.95f, 0.9f, 0.5f, [](float s, float y) {
                     const float stripe = std::fabs(s - 0.32f) < 0.045f || std::fabs(s - 0.62f) < 0.05f || std::fabs(s - 0.86f) < 0.03f ? 1.0f : 0.0f;
                     glm::vec4 c = Mix({0.95f, 0.95f, 0.9f}, {0.75f, 0.76f, 0.7f}, y * 0.5f + 0.5f);
                     return glm::mix(c, glm::vec4(0.08f, 0.08f, 0.08f, 1.0f), stripe * 0.9f);
                 }}});
    // Barbus sumatran: galben-auriu cu patru dungi negre, inotatoare rosii.
    s.push_back({"barbus sumatran", 0.05f, 0.14f, 8, {0.45f, 0.15f, 0.3f, 0.15f, 0.45f, [](float s, float y) {
                     const float stripe = std::fabs(s - 0.2f) < 0.04f || std::fabs(s - 0.45f) < 0.05f || std::fabs(s - 0.7f) < 0.05f || std::fabs(s - 0.9f) < 0.03f ? 1.0f : 0.0f;
                     glm::vec4 c = Mix({0.98f, 0.9f, 0.65f}, {0.9f, 0.7f, 0.25f}, y * 0.5f + 0.5f);
                     return glm::mix(c, glm::vec4(0.06f, 0.06f, 0.05f, 1.0f), stripe);
                 }}});
    return s;
}

// Pestele "strunjit": inele eliptice de-a lungul axei x (coada la -0.5, botul la +0.5), plus coada,
// inotatoarea dorsala si cea ventrala (triunghiuri plate, vazute din ambele parti) si ochii.
MeshData BuildFish(const FishLook& look, const glm::vec4& finColor)
{
    MeshData md;
    const float x0 = -0.33f, x1 = 0.5f;
    auto thickness = [](float s) { return std::pow(std::sin(glm::pi<float>() * (0.05f + 0.95f * std::pow(s, 0.85f))), 0.65f); };
    for (int i = 0; i <= look.rings; ++i) {
        const float s = static_cast<float>(i) / static_cast<float>(look.rings);
        const float x = glm::mix(x0, x1, s);
        const float f = thickness(s);
        const float h = 0.5f * look.height * f, w = 0.5f * look.width * f;
        for (int j = 0; j <= look.segments; ++j) {
            const float a = glm::two_pi<float>() * static_cast<float>(j) / static_cast<float>(look.segments);
            Vertex v;
            v.position = {x, std::cos(a) * h, std::sin(a) * w};
            v.normal = glm::normalize(glm::vec3(0.0f, std::cos(a) * w, std::sin(a) * h) + glm::vec3(0.0001f));
            v.texCoords = {s, static_cast<float>(j) / static_cast<float>(look.segments)};
            v.color = look.color(s, std::cos(a));
            md.vertices.push_back(v);
        }
    }
    const auto ring = static_cast<std::uint32_t>(look.segments + 1);
    for (int i = 0; i < look.rings; ++i) {
        for (int j = 0; j < look.segments; ++j) {
            const std::uint32_t a = static_cast<std::uint32_t>(i) * ring + static_cast<std::uint32_t>(j), b = a + ring;
            md.indices.insert(md.indices.end(), {a, a + 1, b, a + 1, b + 1, b});
        }
    }
    md.ComputeNormals();
    auto fin = [&](std::vector<glm::vec3> pts) { // poligon convex in planul xy
        const auto base = static_cast<std::uint32_t>(md.vertices.size());
        for (const auto& p : pts) {
            Vertex v;
            v.position = p;
            v.normal = {0.0f, 0.0f, 1.0f};
            v.color = finColor;
            md.vertices.push_back(v);
        }
        for (std::uint32_t k = 1; k + 1 < pts.size(); ++k) md.indices.insert(md.indices.end(), {base, base + k, base + k + 1});
    };
    const float hp = 0.5f * look.height * thickness(0.0f);
    const float T = look.tail * look.height + 0.08f;
    fin({{x0 + 0.03f, hp * 0.6f, 0.0f}, {-0.52f, T * 0.6f, 0.0f}, {-0.44f, 0.0f, 0.0f}, {-0.52f, -T * 0.6f, 0.0f}, {x0 + 0.03f, -hp * 0.6f, 0.0f}});
    const float hMid = 0.5f * look.height * thickness(0.45f);
    fin({{0.08f, hMid * 0.9f, 0.0f}, {-0.12f - 0.15f * look.dorsal, hMid + look.dorsal * look.height, 0.0f}, {-0.2f, hMid * 0.6f, 0.0f}});
    if (look.ventral > 0.0f) fin({{0.02f, -hMid * 0.9f, 0.0f}, {-0.2f, -hMid * 0.6f, 0.0f}, {-0.05f - 0.2f * look.ventral, -hMid - look.ventral * look.height, 0.0f}});
    // ochii: doua cutii mici negre cu un punct alb (stralucirea vine din specular)
    for (float side : {-1.0f, 1.0f}) {
        const float ex = 0.36f, ey = 0.5f * look.height * thickness(0.83f) * 0.35f;
        const float ez = 0.5f * look.width * thickness(0.83f) * 0.8f;
        shapes::Add(md, geometry::Sphere(0.03f, 8, 6), glm::translate(glm::mat4(1.0f), {ex, ey, side * ez}), {0.03f, 0.03f, 0.03f, 1.0f});
    }
    return md;
}

struct Fish {
    int species = 0;
    glm::vec3 position{0.0f}, velocity{0.1f, 0.0f, 0.0f};
    float phase = 0.0f, yaw = 0.0f;
    float size = 1.0f;
};

struct Rock {
    glm::vec3 center;
    float radius;
};

} // namespace

class AquariumApp : public Application {
public:
    AquariumApp() : Application({.title = "Proiect 12 - Acvariu viu"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        fishShader = LoadShader(paths::Lab("shaders/fish.vert"), CommonShader("lit.frag"));
        plantShader = LoadShader(paths::Lab("shaders/plant.vert"), CommonShader("lit.frag"));
        for (const auto* s : {&fishShader, &plantShader}) BindUniformBlock(*s, "Frame", kFrameBinding);

        sandTexture = LoadTexture(Asset("nisip.png"));
        posterTexture = LoadTexture(Asset("fundal.png"));
        woodTexture = LoadTexture(Asset("lemn.png"));
        wallTexture = LoadTexture(Asset("perete.png"));
        white = MakeTexture(1, 1, std::vector<std::uint8_t>{255, 255, 255, 255});
        cube.emplace(geometry::Box(1.0f, 1.0f, 1.0f));
        quad.emplace(geometry::Quad());

        BuildRoom();
        BuildSand();
        // TODO (cerinta 3): pietrele. Sfere deformate cu zgomot (PerlinNoise), turtite si rotite, asezate pe
        // nisip (SandHeight); retineti centrul si raza fiecareia in 'rocks' (pestii trebuie sa le ocoleasca).
        BuildPlants();
        BuildFishes();
        // TODO (cerinta 4): bulele de aer, de la o piatra de aer din coltul din spate-dreapta (x = 0.82,
        // z = -0.3): urca si se leagana putin, cresc spre suprafata si dispar acolo. De exemplu cateva sute de
        // sfere mici (instancing, InstanceBuffer), desenate transparent dupa obiectele opace.

        camera.nearPlane = 0.01f;
        camera.farPlane = 40.0f;
        camera.fovDegrees = 55.0f;
        camera.SetPosition({0.55f, 1.42f, 2.05f});
        camera.LookAt({0.05f, 1.2f, 0.0f});
        controller.moveSpeed = 0.8f;
    }

    // Camera: podeaua, peretele din spate si cel din stanga, dulapul, capacul cu lampa.
    void BuildRoom()
    {
        MeshData floor = geometry::Grid(8.0f, 6.0f, 1, 1);
        for (auto& v : floor.vertices) v.texCoords = glm::vec2(v.position.x, v.position.z) * 0.8f;
        floorMesh.emplace(shapes::Transformed(floor, glm::translate(glm::mat4(1.0f), {0.0f, 0.0f, 1.5f})));
        MeshData walls;
        MeshData back = geometry::Grid(8.0f, 3.0f, 1, 1);
        for (auto& v : back.vertices) v.texCoords = glm::vec2(v.position.x, v.position.z) * 1.5f;
        shapes::Append(walls, shapes::Transformed(back, glm::rotate(glm::translate(glm::mat4(1.0f), {0.0f, 1.5f, -1.5f}), glm::half_pi<float>(), {1, 0, 0})));
        MeshData side = geometry::Grid(6.0f, 3.0f, 1, 1);
        for (auto& v : side.vertices) v.texCoords = glm::vec2(v.position.x, v.position.z) * 1.5f;
        shapes::Append(walls, shapes::Transformed(side, glm::rotate(glm::rotate(glm::translate(glm::mat4(1.0f), {-3.2f, 1.5f, 1.5f}), -glm::half_pi<float>(), {0, 0, 1}), glm::half_pi<float>(), {0, 1, 0})));
        wallMesh.emplace(walls);

        MeshData stand;
        shapes::Append(stand, shapes::Transformed(geometry::Box(2.12f, 0.8f, 0.92f), glm::translate(glm::mat4(1.0f), {0.0f, 0.4f, 0.0f})));
        // usile dulapului: doua panouri putin iesite, cu manere
        for (float s : {-0.5f, 0.5f}) {
            shapes::Append(stand, shapes::Transformed(geometry::Box(0.98f, 0.66f, 0.02f), glm::translate(glm::mat4(1.0f), {s * 1.02f, 0.4f, 0.47f})));
        }
        // capacul acvariului
        shapes::Append(stand, shapes::Transformed(geometry::Box(2.12f, 0.08f, 0.92f), glm::translate(glm::mat4(1.0f), {0.0f, kTop + 0.06f, 0.0f})));
        standMesh.emplace(stand);
        MeshData handles;
        for (float s : {-0.08f, 0.08f}) shapes::Add(handles, geometry::Box(0.02f, 0.12f, 0.03f), glm::translate(glm::mat4(1.0f), {s, 0.45f, 0.49f}), {0.7f, 0.7f, 0.68f, 1.0f});
        // ramele negre ale acvariului: muchiile verticale si cele de sus si de jos
        for (float x : {-kHalfX, kHalfX}) {
            for (float z : {-kHalfZ, kHalfZ}) shapes::Add(handles, geometry::Box(0.02f, kTop - kBottom + 0.02f, 0.02f), glm::translate(glm::mat4(1.0f), {x, (kTop + kBottom) * 0.5f, z}), {0.05f, 0.05f, 0.05f, 1.0f});
        }
        for (float y : {kBottom - 0.01f, kTop}) {
            for (float z : {-kHalfZ, kHalfZ}) shapes::Add(handles, geometry::Box(2.0f * kHalfX + 0.02f, 0.025f, 0.02f), glm::translate(glm::mat4(1.0f), {0.0f, y, z}), {0.05f, 0.05f, 0.05f, 1.0f});
            for (float x : {-kHalfX, kHalfX}) shapes::Add(handles, geometry::Box(0.02f, 0.025f, 2.0f * kHalfZ), glm::translate(glm::mat4(1.0f), {x, y, 0.0f}), {0.05f, 0.05f, 0.05f, 1.0f});
        }
        trimMesh.emplace(handles);
        // banda de LED-uri sub capac (emisie)
        lampMesh.emplace(shapes::Transformed(geometry::Box(1.8f, 0.01f, 0.08f), glm::translate(glm::mat4(1.0f), {0.0f, kTop + 0.015f, 0.0f})));
    }

    float SandHeight(float x, float z) const { return kBottom + sand.HeightAt(x, z); }

    void BuildSand()
    {
        // nisipul: 2 m x 0.8 m, la fiecare 2.5 cm; 4 cm in fata, 12 cm in spate, cu mici dune
        sand = Heightfield(81, 33, 0.025f);
        PerlinNoise noise(12);
        for (int z = 0; z < sand.Depth(); ++z) {
            for (int x = 0; x < sand.Width(); ++x) {
                const float wx = -kHalfX + static_cast<float>(x) * 0.025f, wz = -kHalfZ + static_cast<float>(z) * 0.025f;
                const float back = glm::smoothstep(0.35f, -0.4f, wz);
                sand.At(x, z) = 0.04f + 0.08f * back + 0.012f * static_cast<float>(noise.Fbm(wx * 3.0f, wz * 3.0f, 3)) + 0.003f * std::sin(wx * 60.0f + wz * 20.0f);
            }
        }
        sand.UpdateRange();
        MeshData md = sand.BuildMesh(1);
        for (auto& v : md.vertices) v.texCoords = glm::vec2(v.position.x, v.position.z) * 5.0f;
        sandMesh.emplace(shapes::Transformed(md, glm::translate(glm::mat4(1.0f), {0.0f, kBottom, 0.0f})));
    }


    // aTangent = radacina: le foloseste plant.vert pentru unduire.
    static void AddLeaf(MeshData& md, glm::vec3 root, glm::vec3 out, float length, float width, float lean, glm::vec3 color, int segments = 8)
    {
        const auto base = static_cast<std::uint32_t>(md.vertices.size());
        const glm::vec3 side = glm::normalize(glm::cross(out, kUp) + glm::vec3(1e-4f));
        glm::vec3 prev = root;
        for (int i = 0; i <= segments; ++i) {
            const float h = static_cast<float>(i) / static_cast<float>(segments);
            const glm::vec3 c = root + kUp * (length * h * (1.0f - 0.3f * lean * h)) + out * (length * lean * h * h);
            const float w = width * (lean > 0.3f ? std::sin(glm::pi<float>() * std::min(h * 1.1f, 1.0f)) : 1.0f - 0.6f * h);
            const glm::vec3 dir = i == 0 ? kUp : glm::normalize(c - prev);
            const glm::vec3 normal = glm::normalize(glm::cross(side, dir));
            prev = c;
            for (int k = 0; k < 2; ++k) {
                Vertex v;
                v.position = c + side * (k == 0 ? -0.5f : 0.5f) * w;
                v.normal = normal;
                v.texCoords = {static_cast<float>(k), h};
                v.tangent = root;
                v.color = glm::vec4(color * (0.55f + 0.45f * h), 1.0f);
                md.vertices.push_back(v);
            }
        }
        for (int i = 0; i < segments; ++i) {
            const std::uint32_t a = base + static_cast<std::uint32_t>(2 * i);
            md.indices.insert(md.indices.end(), {a, a + 1, a + 2, a + 1, a + 3, a + 2});
        }
    }

    void BuildPlants()
    {
        MeshData md;
        std::uint32_t seed = 99;
        auto rnd = [&](float a, float b) { return glm::mix(a, b, Random01(seed)); };
        // Vallisneria: tufe de frunze lungi si subtiri, in spate
        for (int c = 0; c < 9; ++c) {
            const glm::vec2 center(rnd(-0.95f, 0.95f), rnd(-0.36f, -0.26f));
            if (std::fabs(center.x - 0.82f) < 0.08f) continue; // langa piatra de aer
            for (int i = 0; i < 9; ++i) {
                const glm::vec2 xz = center + glm::vec2(rnd(-0.04f, 0.04f), rnd(-0.03f, 0.03f));
                const float a = rnd(0.0f, glm::two_pi<float>());
                const glm::vec3 root(xz.x, SandHeight(xz.x, xz.y) - 0.01f, xz.y);
                AddLeaf(md, root, {std::cos(a), 0.0f, std::sin(a)}, rnd(0.45f, 0.72f), rnd(0.01f, 0.016f), rnd(0.0f, 0.15f),
                        glm::mix(glm::vec3(0.25f, 0.55f, 0.18f), glm::vec3(0.4f, 0.65f, 0.25f), Random01(seed)), 10);
            }
        }
        // Echinodorus ("sabia amazoniana"): rozete de frunze late, arcuite spre exterior
        for (const glm::vec2 c : {glm::vec2(-0.18f, -0.18f), glm::vec2(0.58f, -0.12f), glm::vec2(-0.86f, -0.05f)}) {
            const glm::vec3 root(c.x, SandHeight(c.x, c.y) - 0.005f, c.y);
            for (int i = 0; i < 14; ++i) {
                const float a = static_cast<float>(i) * 2.4f;
                AddLeaf(md, root, {std::cos(a), 0.0f, std::sin(a)}, rnd(0.2f, 0.36f), rnd(0.04f, 0.06f), rnd(0.35f, 0.8f), {0.2f, 0.5f, 0.15f}, 8);
            }
        }
        // iarba scurta in fata
        for (int i = 0; i < 160; ++i) {
            const glm::vec2 xz(rnd(-0.95f, 0.95f), rnd(0.02f, 0.36f));
            bool nearRock = false;
            for (const auto& r : rocks) nearRock |= glm::length(glm::vec2(r.center.x, r.center.z) - xz) < r.radius;
            if (nearRock) continue;
            const float a = rnd(0.0f, glm::two_pi<float>());
            AddLeaf(md, {xz.x, SandHeight(xz.x, xz.y) - 0.005f, xz.y}, {std::cos(a), 0.0f, std::sin(a)}, rnd(0.03f, 0.07f), 0.006f, rnd(0.1f, 0.5f), {0.3f, 0.62f, 0.2f}, 3);
        }
        plantMesh.emplace(md);
    }


    void BuildFishes()
    {
        species = MakeSpecies();
        const glm::vec4 fins[] = {{1.0f, 0.4f, 0.2f, 1.0f}, {1.0f, 0.55f, 0.2f, 1.0f}, {0.8f, 0.8f, 0.75f, 1.0f}, {0.95f, 0.2f, 0.1f, 1.0f}};
        std::uint32_t seed = 31;
        for (std::size_t s = 0; s < species.size(); ++s) {
            fishMeshes.emplace_back(BuildFish(species[s].look, fins[s]));
            for (int i = 0; i < species[s].count; ++i) {
                Fish f;
                f.species = static_cast<int>(s);
                f.position = kSwimMin + (kSwimMax - kSwimMin) * glm::vec3(Random01(seed), Random01(seed), Random01(seed));
                f.yaw = Random01(seed) * glm::two_pi<float>();
                f.size = species[s].length * glm::mix(0.85f, 1.15f, Random01(seed));
                fishes.push_back(f);
            }
        }
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        controller.Update(GetInput(), dt);
        // TODO (cerinta 5): pestii inoata. Fiecare peste are o tinta (un punct ales la intamplare in zona
        // kSwimMin..kSwimMax, schimbat din cand in cand); viteza se roteste lin spre tinta, cu viteza speciei
        // (species[f.species].speed); pestii se feresc unii de altii, de pietre si de sticla. Orientarea:
        // yaw = atan2(-v.z, v.x) (axa x a pestelui = inainte). Faza undei din fish.vert (f.phase) creste
        // mai repede cand pestele inoata mai repede.
    }

    glm::mat4 FishMatrix(const Fish& f) const
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), f.position);
        m = glm::rotate(m, f.yaw, kUp);
        return glm::scale(m, glm::vec3(f.size));
    }

    void SetLitUniforms(const gl::Shader& s, bool vertexColor, float shininess, float specular) const
    {
        s.Set("uColor", glm::vec4(1.0f));
        s.Set("uTexture", 0);
        s.Set("uEmissive", glm::vec3(0.0f));
        s.Set("uShininess", shininess);
        s.Set("uSpecular", specular);
        s.Set("uVertexColor", vertexColor);
        s.Set("uUnlit", false);
        s.Set("uFog", false);
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        Environment env;
        env.sunDirection = glm::normalize(glm::vec3(0.3f, 1.0f, 0.6f));
        env.sunColor = glm::vec3(0.06f, 0.06f, 0.07f);
        env.ambient = glm::vec3(0.12f, 0.13f, 0.15f);
        LightSet lights;
        lights.points.push_back({{-2.4f, 2.3f, 1.6f}, 7.0f, {1.0f, 0.8f, 0.6f}, 0.7f});
        for (float x : {-0.5f, 0.5f}) {
            SpotLight s;
            s.position = {x, kTop + 0.01f, 0.0f};
            s.innerDegrees = 45.0f;
            s.outerDegrees = 80.0f;
            s.range = 2.2f;
            s.color = {0.85f, 0.95f, 1.0f};
            s.intensity = 1.3f;
            lights.spots.push_back(s);
        }
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights(lights);
        frame->Upload();
        gl::Framebuffer::BindDefault(Width(), Height());
        glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        lit.Draw(*floorMesh, glm::mat4(1.0f), Material{.color = {0.55f, 0.45f, 0.38f, 1.0f}, .texture = &woodTexture, .shininess = 30.0f, .specular = 0.15f, .fog = false});
        lit.Draw(*wallMesh, glm::mat4(1.0f), Material{.color = {0.8f, 0.82f, 0.85f, 1.0f}, .texture = &wallTexture, .specular = 0.02f, .fog = false});
        lit.Draw(*standMesh, glm::mat4(1.0f), Material{.texture = &woodTexture, .shininess = 40.0f, .specular = 0.2f, .fog = false});
        lit.Draw(*trimMesh, glm::mat4(1.0f), Material{.shininess = 64.0f, .specular = 0.4f, .vertexColor = true, .fog = false});
        lit.Draw(*lampMesh, glm::mat4(1.0f), Material{.color = {0.0f, 0.0f, 0.0f, 1.0f}, .emissive = glm::vec3(2.5f, 2.7f, 2.8f), .fog = false});
        const glm::mat4 poster = glm::scale(glm::translate(glm::mat4(1.0f), {0.0f, (kTop + kBottom) * 0.5f, -kHalfZ - 0.012f}), {kHalfX, (kTop - kBottom) * 0.5f, 1.0f});
        lit.Draw(*quad, poster, Material{.color = {0.75f, 0.75f, 0.75f, 1.0f}, .texture = &posterTexture, .specular = 0.0f, .fog = false});
        lit.Draw(*sandMesh, glm::mat4(1.0f), Material{.color = {0.8f, 0.78f, 0.72f, 1.0f}, .texture = &sandTexture, .shininess = 8.0f, .specular = 0.05f, .fog = false});

        // TODO (cerinta 2): plantele se unduiesc in curentul apei: completati plant.vert (baza fixa,
        // varful se misca cel mai mult, faze diferite de la o frunza la alta).
        plantShader.Use();
        plantShader.Set("uModel", glm::mat4(1.0f));
        SetLitUniforms(plantShader, true, 24.0f, 0.2f);
        white.Bind(0);
        plantMesh->Draw();

        fishShader.Use();
        white.Bind(0);
        for (const auto& f : fishes) {
            fishShader.Set("uModel", FishMatrix(f));
            fishShader.Set("uPhase", f.phase);
            SetLitUniforms(fishShader, true, 48.0f, 0.45f);
            fishMeshes[static_cast<std::size_t>(f.species)].Draw();
        }

        // TODO (cerinta 1): peretii de sticla ai acvariului (fata, spate, laterale) si suprafata apei:
        // transparente (GL_BLEND, alfa mic, luciu puternic), desenate ultimele, fara scriere in adancime.
    }

    void OnGui() override
    {
        Hud("Proiect 12 - Acvariu viu", {"WASD + click dreapta: camera"});
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    gl::Shader fishShader, plantShader;
    gl::Texture2D sandTexture, posterTexture, woodTexture, wallTexture, white;
    std::optional<Mesh> floorMesh, wallMesh, standMesh, trimMesh, lampMesh, sandMesh, plantMesh, cube, quad;
    std::vector<Mesh> fishMeshes;
    Heightfield sand;
    std::vector<Rock> rocks;
    std::vector<Species> species;
    std::vector<Fish> fishes;
    Camera camera;
    CameraController controller{camera};
};

int main()
{
    static AquariumApp app;
    return app.Run();
}
