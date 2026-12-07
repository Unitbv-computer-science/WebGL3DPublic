// Proiect 26 - Generator de planete (cod de pornire)
//
// Porneste cu o planeta simpla: o sfera obtinuta dintr-un cub (6 fete x 4 x 4 bucati de 16 x 16 celule),
// cu continente din zgomot Perlin 3D (fBm), colorata doar dupa inaltime, cu oceanul ca o sfera
// transparenta si stelele in fundal. Planeta se roteste cu mouse-ul (click + mouse, sau WASD), rotita
// apropie camera. Zgomotul (Noise3: Perlin, Fbm, Ridged) si trecerea cub -> sfera sunt gata.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <random>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kRadius = 2000.0f;  // raza planetei (nivelul marii), in metri
constexpr int kCells = 16;          // celulele unei bucati de teren, pe latura
constexpr int kVerts = kCells + 1;
constexpr int kLevel = 2;           // deocamdata: un singur nivel de detaliu (4 x 4 bucati pe fata)
const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }


// ---------------------------------------------------------------------------------------------
// Zgomot Perlin 3D ("improved noise") cu permutarea amestecata dupa seed: acelasi seed, acelasi zgomot.

class Noise3 {
public:
    explicit Noise3(std::uint32_t seed = 1)
    {
        std::array<int, 256> p{};
        std::iota(p.begin(), p.end(), 0);
        std::mt19937 g(seed);
        for (int i = 255; i > 0; --i) std::swap(p[static_cast<std::size_t>(i)], p[g() % static_cast<std::uint32_t>(i + 1)]);
        for (int i = 0; i < 512; ++i) perm[static_cast<std::size_t>(i)] = p[static_cast<std::size_t>(i & 255)];
    }

    float Perlin(glm::vec3 q) const
    {
        const glm::vec3 f = glm::floor(q);
        const int X = static_cast<int>(f.x) & 255, Y = static_cast<int>(f.y) & 255, Z = static_cast<int>(f.z) & 255;
        q -= f;
        const glm::vec3 u = q * q * q * (q * (q * 6.0f - 15.0f) + 10.0f);
        auto P = [&](int i) { return perm[static_cast<std::size_t>(i)]; };
        const int A = P(X) + Y, AA = P(A) + Z, AB = P(A + 1) + Z, B = P(X + 1) + Y, BA = P(B) + Z, BB = P(B + 1) + Z;
        auto grad = [](int h, float x, float y, float z) {
            h &= 15;
            const float a = h < 8 ? x : y, b = h < 4 ? y : (h == 12 || h == 14 ? x : z);
            return ((h & 1) ? -a : a) + ((h & 2) ? -b : b);
        };
        const float x = q.x, y = q.y, z = q.z;
        return glm::mix(glm::mix(glm::mix(grad(P(AA), x, y, z), grad(P(BA), x - 1, y, z), u.x), glm::mix(grad(P(AB), x, y - 1, z), grad(P(BB), x - 1, y - 1, z), u.x), u.y),
                        glm::mix(glm::mix(grad(P(AA + 1), x, y, z - 1), grad(P(BA + 1), x - 1, y, z - 1), u.x), glm::mix(grad(P(AB + 1), x, y - 1, z - 1), grad(P(BB + 1), x - 1, y - 1, z - 1), u.x), u.y),
                        u.z);
    }

    // Suma de octave (fractal Brownian motion), aproximativ in [-1, 1].
    float Fbm(glm::vec3 q, int octaves) const
    {
        float sum = 0.0f, amp = 0.5f;
        for (int i = 0; i < octaves; ++i) {
            sum += amp * Perlin(q);
            q = q * 2.03f + glm::vec3(17.1f, 3.7f, 9.2f);
            amp *= 0.5f;
        }
        return sum * 1.6f;
    }

    // "Ridged": 1 - |zgomot|, la patrat: creste ascutite si vai intre ele (lanturi muntoase), in [0, 1].
    float Ridged(glm::vec3 q, int octaves) const
    {
        float sum = 0.0f, amp = 0.5f, weight = 1.0f, norm = 0.0f;
        for (int i = 0; i < octaves; ++i) {
            float r = 1.0f - std::abs(Perlin(q));
            r *= r * weight;
            weight = glm::clamp(r * 1.6f, 0.0f, 1.0f);
            sum += amp * r;
            norm += amp;
            q = q * 2.1f + glm::vec3(5.3f, 11.9f, 2.4f);
            amp *= 0.5f;
        }
        return sum / norm;
    }

private:
    std::array<int, 512> perm{};
};


// Cubul: fata f are normala n si axele a, b (a x b = n); (u, v) in [-1, 1].
struct Face {
    glm::vec3 n, a, b;
};
const Face kFaces[6] = {{{1, 0, 0}, {0, 0, -1}, {0, 1, 0}}, {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}}, {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}},
                        {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}}, {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}}, {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}}};

// Punctul cubului -> sfera, cu celule aproape egale (nu doar normalize, care le strange spre centrul fetei).
glm::vec3 CubeToSphere(int face, float u, float v)
{
    const glm::vec3 p = kFaces[face].n + kFaces[face].a * u + kFaces[face].b * v;
    const glm::vec3 q = p * p;
    return glm::normalize(glm::vec3(p.x * std::sqrt(1.0f - q.y * 0.5f - q.z * 0.5f + q.y * q.z / 3.0f), p.y * std::sqrt(1.0f - q.z * 0.5f - q.x * 0.5f + q.z * q.x / 3.0f),
                                    p.z * std::sqrt(1.0f - q.x * 0.5f - q.y * 0.5f + q.x * q.y / 3.0f)));
}


struct Surface {
    float height = 0.0f; // fata de nivelul marii (m)
    glm::vec3 color{0.0f};
};

class Planet {
public:
    void Generate(std::uint32_t s)
    {
        seed = s;
        noise = Noise3(seed);
        // TODO (cerinta 1): parametrii planetei din seed (cat ocean, cat de inalti sunt muntii, cat de calda
        // e...), cu un generator propriu (std::mt19937(seed)); acelasi seed = aceeasi planeta.
    }

    Surface Sample(const glm::vec3& dir) const
    {
        Surface s;
        // TODO (cerinta 1): relieful: continente si oceane (deja), munti (Ridged, doar pe uscat si doar in
        // unele regiuni), vai, dealuri si zone plane, detaliul fin pentru mers (cativa metri).
        const float continent = noise.Fbm(dir * 1.3f, 5);
        s.height = continent < 0.0f ? continent * 320.0f : continent * 45.0f;
        // TODO (cerinta 2): biomurile (ocean, campie, padure, desert, jungla, tundra) din temperatura
        // (latitudine, altitudine, zgomot) si umiditate (zgomot); culoarea dupa biom.
        s.color = s.height < 0.0f ? glm::vec3(0.6f, 0.56f, 0.45f) : glm::mix(glm::vec3(0.35f, 0.55f, 0.25f), glm::vec3(0.55f, 0.5f, 0.42f), glm::clamp(s.height / 40.0f, 0.0f, 1.0f));
        return s;
    }

    std::uint32_t seed = 1;

private:
    Noise3 noise;
};

} // namespace

class PlanetApp : public Application {
public:
    PlanetApp() : Application({.title = "Proiect 26 - Generator de planete"}) {}

private:
    void GeneratePlanet(std::uint32_t seed)
    {
        const double t0 = Now();
        planet.Generate(seed);
        chunks.clear();
        for (int f = 0; f < 6; ++f) {
            for (int y = 0; y < (1 << kLevel); ++y) {
                for (int x = 0; x < (1 << kLevel); ++x) chunks.emplace_back(BuildChunk(f, kLevel, x, y));
            }
        }
        generationTime = Now() - t0;
        // TODO (cerinta 4): nivelul de detaliu dupa distanta: fiecare fata e un quadtree; o bucata se imparte
        // in 4 cand camera e aproape (fata de marimea ei). Bucatile se genereaza la cerere (cateva pe cadru,
        // cele mai apropiate intai), se pastreaza intr-un cache (cele nefolosite de mult se sterg) si
        // refolosesc mesh-urile dintr-un pool (Mesh::UpdateVertices). Ascundeti crapaturile dintre niveluri
        // (de exemplu cu "fuste" pe margini). Vegetatia (assets/*.obj, instantiata) doar langa camera.
    }

    // O bucata de teren: grila (kVerts x kVerts) pe fata 'face', nivelul 'level' (2^level x 2^level bucati).
    Mesh BuildChunk(int face, int level, int x, int y)
    {
        const float span = 2.0f / static_cast<float>(1 << level);
        const float u0 = -1.0f + span * static_cast<float>(x), v0 = -1.0f + span * static_cast<float>(y), step = span / kCells;
        MeshData data;
        for (int j = 0; j < kVerts; ++j) {
            for (int i = 0; i < kVerts; ++i) {
                const float u = u0 + step * static_cast<float>(i), v = v0 + step * static_cast<float>(j);
                const glm::vec3 dir = CubeToSphere(face, u, v);
                const Surface s = planet.Sample(dir);
                Vertex vx;
                vx.position = dir * (kRadius + s.height);
                vx.texCoords = glm::vec2(u, v) * 150.0f; // textura de detaliu se repeta
                vx.color = glm::vec4(s.color, 1.0f);
                data.vertices.push_back(vx);
            }
        }
        for (int j = 0; j < kCells; ++j) {
            for (int i = 0; i < kCells; ++i) {
                const auto k = static_cast<std::uint32_t>(j * kVerts + i);
                data.indices.insert(data.indices.end(), {k, k + 1, k + kVerts + 1, k, k + kVerts + 1, k + kVerts});
            }
        }
        data.ComputeNormals();
        return Mesh(data);
    }

    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(26, 256);
        detailTexture = LoadTexture(Asset("detaliu.png"));
        waterMesh.emplace(geometry::Sphere(kRadius, 128, 64));
        camera.fovDegrees = 50.0f;
        orbit = glm::angleAxis(glm::radians(25.0f), glm::vec3(1, 0, 0));
        glEnable(GL_DEPTH_TEST);
        GeneratePlanet(seed);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        // rotirea planetei: click + mouse sau WASD; rotita / Q E apropie si departeaza camera
        glm::vec2 rot(0.0f);
        if (!in.GuiWantsMouse() && in.IsMouseDown(GLFW_MOUSE_BUTTON_LEFT)) rot = in.MouseDelta() * 0.005f;
        if (!in.GuiWantsKeyboard()) {
            if (in.IsKeyDown(GLFW_KEY_A)) rot.x -= dt * 0.8f;
            if (in.IsKeyDown(GLFW_KEY_D)) rot.x += dt * 0.8f;
            if (in.IsKeyDown(GLFW_KEY_W)) rot.y -= dt * 0.8f;
            if (in.IsKeyDown(GLFW_KEY_S)) rot.y += dt * 0.8f;
            if (in.IsKeyDown(GLFW_KEY_Q)) distance *= 1.0f + dt;
            if (in.IsKeyDown(GLFW_KEY_E)) distance *= 1.0f - dt;
            if (in.WasKeyPressed(GLFW_KEY_N)) GeneratePlanet(++seed);
            // TODO (cerinta 3): L aterizeaza in punctul din centrul imaginii (coborare animata) si apoi se merge
            // pe planeta: gravitatia spre centru, solul = kRadius + inaltimea locului, camera cu "sus" = verticala
            // locului (de exemplu rotiti toata lumea cu un quaternion, ca verticala locului sa fie +Y); L din
            // nou decoleaza inapoi in orbita.
        }
        if (!in.GuiWantsMouse()) distance *= 1.0f - in.ScrollDelta().y * 0.08f;
        distance = glm::clamp(distance, kRadius + 400.0f, kRadius * 6.0f);
        orbit = glm::normalize(glm::angleAxis(rot.x, kUp) * glm::angleAxis(rot.y, glm::vec3(1, 0, 0)) * orbit);
        camera.SetPosition({0.0f, 0.0f, distance});
        camera.LookAt({0.0f, 0.0f, 0.0f});
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        // Lumea (planeta) e rotita cu 'orbit' in fata camerei: view = camera * rotatia.
        const glm::mat4 rot = glm::mat4_cast(orbit);
        camera.nearPlane = std::max(1.0f, (distance - kRadius) * 0.3f);
        camera.farPlane = distance + kRadius * 1.2f;
        const glm::mat4 projection = camera.ProjectionMatrix(AspectRatio());
        Environment env = DayNight(12.0f, 0.0f);
        env.sunDirection = glm::normalize(glm::vec3(0.8f, 0.35f, 0.5f));
        env.ambient = glm::vec3(0.06f);
        env.dayFactor = 0.0f; // din spatiu: cer negru cu stele
        env.skyTop = env.skyHorizon = glm::vec3(0.01f, 0.01f, 0.03f);
        frame->SetCamera(camera.ViewMatrix() * rot, projection, glm::inverse(orbit) * camera.Position());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights(LightSet{});
        frame->Upload();

        glViewport(0, 0, Width(), Height());
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        for (const auto& c : chunks) lit.Draw(c, glm::mat4(1.0f), Material{.texture = &detailTexture, .shininess = 8.0f, .specular = 0.03f, .vertexColor = true});
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        lit.Draw(*waterMesh, glm::mat4(1.0f), Material{.color = {0.05f, 0.2f, 0.35f, 0.85f}, .shininess = 120.0f, .specular = 0.8f});
        glDisable(GL_BLEND);

        // cerul (stelele) in cadrul camerei
        frame->SetCamera(camera.ViewMatrix(), projection, camera.Position());
        frame->Upload();
        sky.Draw(env, t, 0.0f);
    }

    void OnGui() override
    {
        char line[160];
        std::snprintf(line, sizeof line, "seed %u   generata in %.2f s   bucati %d   altitudine %.0f m", planet.seed, generationTime, static_cast<int>(chunks.size()), distance - kRadius);
        Hud("Proiect 26 - Generator de planete", {"click + mouse / WASD: roteste planeta   rotita / Q E: zoom   N: planeta urmatoare", line});
        // TODO (cerinta 5): panoul: butonul "Planeta noua", seed-ul (si generarea dintr-un seed scris),
        // informatii despre planeta (nume, cel mai inalt varf, procentul fiecarui biom...), timpul de generare.
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    gl::Texture2D detailTexture;
    std::optional<Mesh> waterMesh;
    std::vector<Mesh> chunks;
    Planet planet;
    std::uint32_t seed = 2026;
    double generationTime = 0.0;
    glm::quat orbit{1, 0, 0, 0};
    float distance = kRadius * 3.0f;
    Camera camera;
};

int main()
{
    static PlanetApp app;
    return app.Run();
}
