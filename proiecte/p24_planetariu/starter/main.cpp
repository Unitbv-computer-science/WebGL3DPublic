// Proiect 24 - Planetariu si Sistemul Solar la scara (cod de baza)
//
// Sistemul Solar la scara reala (1 unitate = 1000 km), pentru orice data intre 1800 si 2050.
// Gata: elementele orbitale (JPL) si orientarile (IAU) ale corpurilor, Luna (Meeus), datele si ora (zile iuliene),
// catalogul de stele (Yale BSC5) si constelatiile, desenarea relativa la camera si adancimea logaritmica, camera care
// urmareste un corp (cu tranzitie), orbitele, inelele lui Saturn, Soarele, cerul din Brasov (atmosfera, nori, muntii
// din SRTM), cautarea eclipselor, interfata, etichetele si sunetul.
// De facut: ecuatia lui Kepler si pozitia pe orbita (cerinta 1, Ephemeris.cpp), orientarea si rotatia corpurilor si
// Luna (cerinta 2, Ephemeris.cpp si UpdateBodies), stelele (cerinta 3, LoadStars), lumina Soarelui pe planete si
// noaptea Pamantului (cerinta 4, shaders/planet.frag), umbrele (cerintele comune, ShadowPass).
// Parametri URL: corp=0..9, data=2026-08-12T17:30 (UT), viteza=0..8, scara=1..200, brasov=1, az=, alt=, ui=0,
// eclipsa=1 / 2, constelatii=0, log=0.

#include <proiect/Common.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "Ephemeris.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

#ifdef __EMSCRIPTEN__
EM_JS(int, JsQueryInt, (const char* key, int fallback), {
    var v = null;
    try { v = new URLSearchParams(window.location.search).get(UTF8ToString(key)); } catch (e) {}
    var n = parseInt(v, 10);
    return isNaN(n) ? fallback : n;
});
// Data din adresa (?data=2026-08-12T17:30, UT) sau ora calculatorului, ca zi iuliana.
EM_JS(double, JsStartJulian, (), {
    var t = Date.now();
    try {
        var v = new URLSearchParams(window.location.search).get('data');
        if (v) {
            var p = Date.parse(v.length <= 10 ? v + 'T00:00:00Z' : v + 'Z');
            if (!isNaN(p)) t = p;
        }
    } catch (e) {}
    return t / 86400000.0 + 2440587.5;
});
#else
int JsQueryInt(const char*, int fallback) { return fallback; }
double JsStartJulian() { return sky::kJ2000; }
#endif

namespace {

// Elementele orbitale J2000 si variatiile pe secol (Standish, JPL, tabelul 1, 1800-2050).
const std::array<sky::OrbitElements, 8> kElements = {{
    {0.38709927, 0.20563593, 7.00497902, 252.25032350, 77.45779628, 48.33076593,
     0.00000037, 0.00001906, -0.00594749, 149472.67411175, 0.16047689, -0.12534081},
    {0.72333566, 0.00677672, 3.39467605, 181.97909950, 131.60246718, 76.67984255,
     0.00000390, -0.00004107, -0.00078890, 58517.81538729, 0.00268329, -0.27769418},
    {1.00000261, 0.01671123, -0.00001531, 100.46457166, 102.93768193, 0.0,
     0.00000562, -0.00004392, -0.01294668, 35999.37244981, 0.32327364, 0.0},
    {1.52371034, 0.09339410, 1.84969142, -4.55343205, -23.94362959, 49.55953891,
     0.00001847, 0.00007882, -0.00813131, 19140.30268499, 0.44441088, -0.29257343},
    {5.20288700, 0.04838624, 1.30439695, 34.39644051, 14.72847983, 100.47390909,
     -0.00011607, -0.00013253, -0.00183714, 3034.74612775, 0.21252668, 0.20469106},
    {9.53667594, 0.05386179, 2.48599187, 49.95424423, 92.59887831, 113.66242448,
     -0.00125060, -0.00050991, 0.00193609, 1222.49362201, -0.41897216, -0.28867794},
    {19.18916464, 0.04725744, 0.77263783, 313.23810451, 170.95427630, 74.01692503,
     -0.00196176, -0.00004397, -0.00242939, 428.48202785, 0.40805281, 0.04240589},
    {30.06992276, 0.00859048, 1.77004347, -55.12002969, 44.96476227, 131.78422574,
     0.00026291, 0.00005105, 0.00035372, 218.45945325, -0.32241464, -0.00508664},
}};

struct BodyInfo {
    const char* name;
    const char* texture;
    double radiusKm;
    double poleRa, poleDec, w0, wDot; // IAU: polul (grade) si W = w0 + wDot * zile de la J2000
    int orbit;                        // indicele in kElements; -1 Soarele, -2 Luna
    glm::vec3 color;                  // eticheta, orbita, punctul de departe
    glm::vec3 atmosphere;
};

constexpr int kSun = 0, kEarth = 3, kMoon = 4, kSaturn = 7;
const std::array<BodyInfo, 10> kBodies = {{
    {"Soarele", nullptr, 695700.0, 286.13, 63.87, 84.176, 14.1844, -1, {1.0f, 0.85f, 0.45f}, {}},
    {"Mercur", "mercur.jpg", 2439.7, 281.0103, 61.4155, 329.5988, 6.1385108, 0, {0.75f, 0.7f, 0.65f}, {}},
    {"Venus", "venus.jpg", 6051.8, 272.76, 67.16, 160.20, -1.4813688, 1, {0.95f, 0.85f, 0.6f}, {0.5f, 0.42f, 0.25f}},
    {"Pamantul", "pamant.jpg", 6371.0, 0.0, 90.0, 190.147, 360.9856235, 2, {0.45f, 0.65f, 1.0f}, {0.25f, 0.5f, 1.0f}},
    {"Luna", "luna.jpg", 1737.4, 0.0, 90.0, 0.0, 0.0, -2, {0.8f, 0.8f, 0.8f}, {}},
    {"Marte", "marte.jpg", 3389.5, 317.269, 54.432, 176.049863, 350.891982443297, 3, {1.0f, 0.5f, 0.3f}, {0.45f, 0.22f, 0.1f}},
    {"Jupiter", "jupiter.jpg", 69911.0, 268.056595, 64.495303, 284.95, 870.536, 4, {0.9f, 0.75f, 0.6f}, {0.25f, 0.2f, 0.15f}},
    {"Saturn", "saturn.jpg", 58232.0, 40.589, 83.537, 38.90, 810.7939024, 5, {0.95f, 0.85f, 0.6f}, {0.25f, 0.22f, 0.15f}},
    {"Uranus", "uranus.jpg", 25362.0, 257.311, -15.175, 203.81, -501.1600928, 6, {0.6f, 0.85f, 0.9f}, {0.15f, 0.3f, 0.35f}},
    {"Neptun", "neptun.jpg", 24622.0, 299.36, 43.46, 249.978, 541.1397757, 7, {0.45f, 0.6f, 1.0f}, {0.12f, 0.2f, 0.45f}},
}};

struct Rate {
    const char* name;
    double daysPerSecond;
};
const std::array<Rate, 9> kRates = {{{"pauza", 0.0},
                                     {"timp real", 1.0 / 86400.0},
                                     {"1 minut / s", 1.0 / 1440.0},
                                     {"1 ora / s", 1.0 / 24.0},
                                     {"1 zi / s", 1.0},
                                     {"1 saptamana / s", 7.0},
                                     {"1 luna / s", 30.0},
                                     {"1 an / s", 365.25},
                                     {"10 ani / s", 3652.5}}};

constexpr double kRingInner = 66.9, kRingOuter = 140.3; // unitati (1000 km)
constexpr double kBrasovLat = 45.6427, kBrasovLon = 25.5887, kBrasovAltitude = 0.000584;

// Culoarea aproximativa a unei stele dupa temperatura (corp negru, potrivire simpla).
glm::vec3 StarColor(float kelvin)
{
    const float t = glm::clamp(kelvin, 2500.0f, 30000.0f) / 100.0f;
    float r = t <= 66.0f ? 1.0f : glm::clamp(1.2929f * std::pow(t - 60.0f, -0.1332f), 0.0f, 1.0f);
    float g = t <= 66.0f ? glm::clamp(0.3901f * std::log(t) - 0.6318f, 0.0f, 1.0f) : glm::clamp(1.1299f * std::pow(t - 60.0f, -0.0755f), 0.0f, 1.0f);
    float b = t >= 66.0f ? 1.0f : (t <= 19.0f ? 0.0f : glm::clamp(0.5432f * std::log(t - 10.0f) - 1.1962f, 0.0f, 1.0f));
    return glm::mix(glm::vec3(1.0f), glm::vec3(r, g, b), 0.75f); // ochiul vede culorile stelelor destul de palide
}

// Sfera unitate cu harta echirectangulara: u = (longitudinea + 180) / 360, v = (latitudinea + 90) / 180.
// Sistemul mesh-ului: Y = polul nord, X = meridianul zero, longitudinea estica spre -Z.
MeshData UvSphere(int slices, int stacks)
{
    MeshData d;
    for (int j = 0; j <= stacks; ++j) {
        const float v = static_cast<float>(j) / stacks;
        const float lat = glm::radians(-90.0f + 180.0f * v);
        for (int i = 0; i <= slices; ++i) {
            const float u = static_cast<float>(i) / slices;
            const float lon = glm::radians(-180.0f + 360.0f * u);
            Vertex vx;
            vx.normal = {std::cos(lat) * std::cos(lon), std::sin(lat), -std::cos(lat) * std::sin(lon)};
            vx.position = vx.normal;
            vx.texCoords = {u, v};
            d.vertices.push_back(vx);
        }
    }
    for (int j = 0; j < stacks; ++j)
        for (int i = 0; i < slices; ++i) {
            const auto a = static_cast<std::uint32_t>(j * (slices + 1) + i), b = a + static_cast<std::uint32_t>(slices + 1);
            d.indices.insert(d.indices.end(), {a, a + 1, b + 1, a, b + 1, b});
        }
    return d;
}

// Inelul (coroana circulara) in planul XZ, cu u = 0 la interior si 1 la exterior.
MeshData Annulus(float inner, float outer, int segments)
{
    MeshData d;
    for (int i = 0; i <= segments; ++i) {
        const float a = glm::two_pi<float>() * static_cast<float>(i) / segments;
        for (int k = 0; k < 2; ++k) {
            Vertex vx;
            const float r = k == 0 ? inner : outer;
            vx.position = {std::cos(a) * r, 0.0f, std::sin(a) * r};
            vx.normal = {0.0f, 1.0f, 0.0f};
            vx.texCoords = {static_cast<float>(k), 0.5f};
            d.vertices.push_back(vx);
        }
    }
    for (int i = 0; i < segments; ++i) {
        const auto a = static_cast<std::uint32_t>(2 * i);
        d.indices.insert(d.indices.end(), {a, a + 1, a + 3, a, a + 3, a + 2});
    }
    return d;
}

MeshData LineMesh(const std::vector<glm::vec3>& points)
{
    MeshData d;
    for (const glm::vec3& p : points) {
        Vertex v;
        v.position = p;
        d.vertices.push_back(v);
    }
    for (std::uint32_t i = 0; i < d.vertices.size(); ++i) d.indices.push_back(i);
    return d;
}

double AngleBetween(const glm::dvec3& a, const glm::dvec3& b)
{
    return std::acos(glm::clamp(glm::dot(glm::normalize(a), glm::normalize(b)), -1.0, 1.0));
}

} // namespace

class PlanetariumApp : public Application {
public:
    PlanetariumApp() : Application({.title = "Proiect 24 - Planetariu si Sistemul Solar la scara"}) {}

private:
    struct Body {
        glm::dvec3 position{0.0};  // in scena, fata de Soare (unitati)
        glm::dmat3 frame{1.0};
        double radius = 1.0;       // raza desenata (cu marirea)
        gl::Texture2D texture;
    };

    struct Constellation {
        std::string abbr, name;
        glm::vec3 center{0.0f};
    };

    // ---------------------------------------------------------------------------------------------
    // Initializare

    void OnInit() override
    {
        frame.emplace();
        glGenVertexArrays(1, &emptyVao);
        auto load = [](const char* v, const char* f) {
            gl::Shader s = LoadShader(paths::Lab(std::string("shaders/") + v), paths::Lab(std::string("shaders/") + f));
            BindUniformBlock(s, "Frame", kFrameBinding);
            return s;
        };
        planetShader = load("planet.vert", "planet.frag");
        sunShader = load("planet.vert", "sun.frag");
        ringShader = load("planet.vert", "rings.frag");
        glowShader = load("glow.vert", "glow.frag");
        lineShader = load("lines.vert", "lines.frag");
        starShader = load("stars.vert", "stars.frag");
        groundShader = load("planet.vert", "ground.frag");
        atmoShader = LoadShader(paths::Lab("shaders/quad.vert"), paths::Lab("shaders/atmo.frag"));

        sphere.emplace(UvSphere(96, 48));
        ringMesh.emplace(Annulus(static_cast<float>(kRingInner), static_cast<float>(kRingOuter), 160));
        quad.emplace(geometry::Quad());
        pointQuad.emplace(geometry::Quad()); // al doilea VAO: instantele se leaga de VAO-ul mesh-ului
        horizonMesh.emplace(LoadObj(Asset("orizont.obj")));
        MeshData ground = geometry::Quad();
        for (Vertex& v : ground.vertices) {
            v.position = glm::vec3(v.position.x * 2000.0f, -30.0f, v.position.y * 2000.0f);
            v.texCoords = {0.5f, 0.0f};
        }
        groundMesh.emplace(ground);
        for (std::size_t i = 0; i < kBodies.size(); ++i)
            if (kBodies[i].texture) bodies[i].texture = LoadTexture(Asset(kBodies[i].texture));
        nightTex = LoadTexture(Asset("noapte.jpg"));
        cloudTex = LoadTexture(Asset("nori.png"));
        ringTex = LoadTexture(Asset("inele.png"), false);
        horizonTex = LoadTexture(Asset("orizont.png"));
        white = MakeTexture(1, 1, std::vector<std::uint8_t>{255, 255, 255, 255});

        LoadStars();
        starInstances.Attach(*quad);
        pointInstances.Attach(*pointQuad);

        audio.Init();
        sounds.space = audio.Load(Asset("sunete/spatiu.wav"));
        sounds.night = audio.Load(Asset("sunete/noapte.wav"));
        sounds.fly = audio.Load(Asset("sunete/zbor.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        sounds.eclipse = audio.Load(Asset("sunete/eclipsa.wav"));
        sounds.warp = audio.Load(Asset("sunete/timp.wav"));
        voices.space = audio.Play(sounds.space, 0.5f, 1.0f, true);
        voices.night = audio.Play(sounds.night, 0.0f, 1.0f, true);

        jd = JsStartJulian();
        rateIndex = std::clamp(JsQueryInt("viteza", 3), 0, static_cast<int>(kRates.size()) - 1);
        planetScale = static_cast<float>(std::clamp(JsQueryInt("scara", 1), 1, 200));
        focus = previousFocus = std::clamp(JsQueryInt("corp", kEarth), 0, 9);
        brasov = JsQueryInt("brasov", 0) != 0;
        showGui = JsQueryInt("ui", 1) != 0;
        showConstellations = JsQueryInt("constelatii", 1) != 0;
        logDepth = JsQueryInt("log", 1) != 0;
        viewAzimuth = static_cast<double>(JsQueryInt("az", 180));
        viewAltitude = static_cast<double>(JsQueryInt("alt", 25));
        UpdateBodies();
        distance = previousDistance = DefaultDistance(focus);
        LookFromSunSide(focus);
        if (const int e = JsQueryInt("eclipsa", 0); e != 0) JumpToEclipse(e == 1); // 1 de Soare, 2 de Luna
    }

    void LoadStars()
    {
        std::ifstream file(Asset("stele.txt"));
        std::string line;
        std::vector<glm::mat4> models;
        std::vector<glm::vec4> colors;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream in(line);
            double ra, dec;
            float mag, kelvin;
            in >> ra >> dec >> mag >> kelvin;
            const glm::vec3 dir = glm::vec3(sky::RaDecToScene(ra, dec));
            starDirs.push_back(dir);
            // TODO (cerinta 3): cate o instanta pentru fiecare stea (vezi shaders/stars.vert):
            //  - coloana 3 a matricei: directia stelei (dir); elementul [0][0]: marimea in pixeli (2 pentru cele mai
            //    slabe, pana la ~9 pentru Sirius; de exemplu 2 + max(0, 4,6 - mag) * 1,25)
            //  - culoarea: StarColor(kelvin); alpha = stralucirea: o stea cu magnitudinea mai mica cu 5 e de 100 de ori
            //    mai stralucitoare, deci 10^(-0,4 (mag - m0)), limitata (de exemplu la 0,1 .. 2,5)
            (void)mag;
            (void)StarColor(kelvin);
        }
        starInstances.Set(models, colors);

        std::ifstream names(Asset("nume_stele.txt"));
        while (std::getline(names, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream in(line);
            int index;
            in >> index;
            std::string name;
            std::getline(in, name);
            if (index >= 0 && index < static_cast<int>(starDirs.size())) starNames.push_back({index, name.substr(1)});
        }

        std::ifstream cons(Asset("constelatii.txt"));
        std::vector<glm::vec3> segments;
        while (std::getline(cons, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream in(line);
            Constellation c;
            in >> c.abbr >> c.name;
            std::replace(c.name.begin(), c.name.end(), '_', ' ');
            std::string pair;
            glm::vec3 sum(0.0f);
            while (in >> pair) {
                const auto dash = pair.find('-');
                const int a = std::stoi(pair.substr(0, dash)), b = std::stoi(pair.substr(dash + 1));
                segments.push_back(starDirs[static_cast<std::size_t>(a)]);
                segments.push_back(starDirs[static_cast<std::size_t>(b)]);
                sum += starDirs[static_cast<std::size_t>(a)] + starDirs[static_cast<std::size_t>(b)];
            }
            c.center = glm::normalize(sum);
            constellations.push_back(c);
        }
        constellationLines.emplace(LineMesh(segments), GL_LINES);
    }

    // ---------------------------------------------------------------------------------------------
    // Pozitiile corpurilor la data jd

    double MoonDistanceScale() const
    {
        // Cu planetele marite, si Luna se departeaza (altfel ar fi in interiorul Pamantului)
        const double earth = kBodies[kEarth].radiusKm / 1000.0 * planetScale;
        return std::max(1.0, earth * 2.2 / 384.4 + 0.2 * (planetScale - 1.0) / 384.4 * 1.737);
    }

    void UpdateBodies()
    {
        const double d = jd - sky::kJ2000;
        for (std::size_t i = 0; i < kBodies.size(); ++i) {
            const BodyInfo& info = kBodies[i];
            Body& b = bodies[i];
            const double scale = i == kSun ? std::min<double>(planetScale, 10.0) : planetScale;
            b.radius = info.radiusKm / 1000.0 * scale;
            if (info.orbit >= 0) {
                b.position = sky::EclipticToScene(sky::HeliocentricEcliptic(kElements[static_cast<std::size_t>(info.orbit)], jd)) * sky::kAu;
            } else if (info.orbit == -1) {
                b.position = glm::dvec3(0.0);
            }
            if (static_cast<int>(i) != kMoon) b.frame = sky::BodyFrame(info.poleRa, info.poleDec, info.w0 + info.wDot * d);
        }
        // TODO (cerinta 2): Luna se misca in jurul Pamantului: pozitia ei = pozitia Pamantului + pozitia geocentrica
        // (sky::MoonGeocentricEcliptic, trecuta in scena, inmultita cu MoonDistanceScale()). Rotatia e sincrona: aceeasi
        // fata (meridianul zero, X-ul mesh-ului) mereu spre Pamant; Y aproximativ spre polul eclipticii (ortogonalizat).
        Body& moon = bodies[kMoon];
        moon.position = bodies[kEarth].position + glm::dvec3(384.4 * MoonDistanceScale(), 0.0, 0.0);
        moon.frame = glm::dmat3(1.0);
    }

    double DefaultDistance(int i) const
    {
        if (i == kSun) return bodies[kSun].radius * 6.0;
        if (i == kSaturn) return bodies[i].radius * 7.0;
        return bodies[i].radius * 4.5;
    }

    // ---------------------------------------------------------------------------------------------
    // Actualizare

    void OnUpdate(float dt) override
    {
        const Input& in = GetInput();
        if (in.WasKeyPressed(GLFW_KEY_H)) showGui = !showGui;
        if (in.WasKeyPressed(GLFW_KEY_C)) showConstellations = !showConstellations;
        if (in.WasKeyPressed(GLFW_KEY_L)) showLabels = !showLabels;
        if (in.WasKeyPressed(GLFW_KEY_O)) showOrbits = !showOrbits;
        if (in.WasKeyPressed(GLFW_KEY_B)) SetBrasov(!brasov);
        if (in.WasKeyPressed(GLFW_KEY_M)) audio.SetMuted(!audio.Muted());
        if (in.WasKeyPressed(GLFW_KEY_SPACE)) SetRate(rateIndex == 0 ? 3 : 0);
        if (in.WasKeyPressed(GLFW_KEY_EQUAL) || in.WasKeyPressed(GLFW_KEY_KP_ADD)) SetRate(std::min(rateIndex + 1, 8));
        if (in.WasKeyPressed(GLFW_KEY_MINUS) || in.WasKeyPressed(GLFW_KEY_KP_SUBTRACT)) SetRate(std::max(rateIndex - 1, 0));
        if (in.WasKeyPressed(GLFW_KEY_R)) reverse = !reverse;
        if (in.WasKeyPressed(GLFW_KEY_N)) jd = JsStartJulian();
        for (int k = 0; k <= 9; ++k)
            if (in.WasKeyPressed(GLFW_KEY_0 + k)) Focus(k);

        jd += kRates[static_cast<std::size_t>(rateIndex)].daysPerSecond * dt * (reverse ? -1.0 : 1.0);
        jd = glm::clamp(jd, sky::JulianDate(1800, 1, 1, 0.0), sky::JulianDate(2050, 1, 1, 0.0));
        time += dt;
        UpdateBodies();
        if (std::abs(jd - orbitsJd) > 3650.0 || orbitsScale != planetScale) BuildOrbits();

        const bool mouse = !in.GuiWantsMouse();
        if (brasov) {
            if (mouse && in.IsMouseDown(GLFW_MOUSE_BUTTON_RIGHT)) {
                viewAzimuth -= in.MouseDelta().x * 0.15 * fovDegrees / 60.0;
                viewAltitude = glm::clamp(viewAltitude + in.MouseDelta().y * 0.15 * fovDegrees / 60.0, -10.0, 89.0);
            }
            if (mouse && in.ScrollDelta().y != 0.0f) fovDegrees = glm::clamp(fovDegrees * std::pow(0.9f, in.ScrollDelta().y), 5.0f, 100.0f);
        } else {
            if (mouse && in.IsMouseDown(GLFW_MOUSE_BUTTON_RIGHT)) {
                yaw -= in.MouseDelta().x * 0.005;
                pitch = glm::clamp(pitch + in.MouseDelta().y * 0.005, -1.5, 1.5);
            }
            if (mouse && in.ScrollDelta().y != 0.0f) distance *= std::pow(0.88, static_cast<double>(in.ScrollDelta().y));
            distance = glm::clamp(distance, bodies[static_cast<std::size_t>(focus)].radius * 1.15, sky::kAu * 80.0);
            transition = std::min(transition + dt / 2.5f, 1.0f);
        }
        audio.SetVolume(voices.space, brasov ? 0.0f : 0.5f);
        audio.SetVolume(voices.night, brasov ? 0.6f * (1.0f - DayFactor()) : 0.0f);
    }

    void SetRate(int index)
    {
        if (index != rateIndex) audio.Play(sounds.warp, 0.4f, 0.7f + 0.08f * static_cast<float>(index));
        rateIndex = index;
    }

    void Focus(int index)
    {
        if (index == focus && transition >= 1.0f) return;
        const glm::dvec3 current = CameraTarget();
        const double currentDistance = CurrentDistance();
        previousFocus = focus;
        previousTarget = current - bodies[static_cast<std::size_t>(previousFocus)].position; // fata de vechiul corp
        previousDistance = currentDistance;
        focus = index;
        distance = DefaultDistance(index);
        LookFromSunSide(index);
        transition = 0.0f;
        audio.Play(sounds.fly, 0.5f);
        if (brasov) SetBrasov(false);
    }

    void SetBrasov(bool on)
    {
        brasov = on;
        audio.Play(sounds.click, 0.5f);
    }

    // Camera spre corpul urmarit dinspre partea luminata (Soarele in spate, putin intr-o parte).
    void LookFromSunSide(int index)
    {
        if (index == kSun) {
            yaw = 0.8;
            pitch = 0.3;
            return;
        }
        const glm::dvec3 toSun = glm::normalize(bodies[kSun].position - bodies[static_cast<std::size_t>(index)].position);
        yaw = std::atan2(toSun.x, toSun.z) + 0.75;
        pitch = 0.25;
    }

    double Smooth() const
    {
        const double t = transition;
        return t * t * (3.0 - 2.0 * t);
    }
    glm::dvec3 CameraTarget() const
    {
        const glm::dvec3 from = bodies[static_cast<std::size_t>(previousFocus)].position + previousTarget * (1.0 - Smooth());
        return glm::mix(from, bodies[static_cast<std::size_t>(focus)].position, Smooth());
    }
    double CurrentDistance() const { return std::exp(glm::mix(std::log(previousDistance), std::log(distance), Smooth())); }

    // ---------------------------------------------------------------------------------------------
    // Orbitele: o perioada orbitala esantionata (elementele se schimba putin intr-o perioada)

    void BuildOrbits()
    {
        orbitsJd = jd;
        orbitsScale = planetScale;
        orbits.clear();
        for (std::size_t i = 0; i < kBodies.size(); ++i) {
            const int o = kBodies[i].orbit;
            std::vector<glm::vec3> points;
            if (o >= 0) {
                const sky::OrbitElements& el = kElements[static_cast<std::size_t>(o)];
                const double period = 36525.0 * 360.0 / el.dL;
                for (int k = 0; k <= 720; ++k)
                    points.push_back(glm::vec3(sky::EclipticToScene(sky::HeliocentricEcliptic(el, jd + period * (k / 720.0 - 0.5))) * sky::kAu));
            } else if (o == -2) { // Luna: fata de Pamant
                for (int k = 0; k <= 360; ++k)
                    points.push_back(glm::vec3(sky::EclipticToScene(sky::MoonGeocentricEcliptic(jd + 27.32 * k / 360.0)) * MoonDistanceScale()));
            }
            if (points.empty()) {
                orbits.emplace_back();
                continue;
            }
            orbits.emplace_back(std::in_place, LineMesh(points), GL_LINE_STRIP);
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Cautarea eclipselor (cu acelasi model): Luna in fata Soarelui (vazuta din centrul Pamantului) sau in umbra
    // Pamantului. Pas de 20 de minute, apoi minimul cu pas de un minut.

    double Separation(double t, bool solar) const
    {
        const glm::dvec3 earth = sky::EclipticToScene(sky::HeliocentricEcliptic(kElements[2], t)) * sky::kAu;
        const glm::dvec3 moon = sky::EclipticToScene(sky::MoonGeocentricEcliptic(t));
        return solar ? AngleBetween(moon, -earth) : AngleBetween(moon, earth);
    }

    void JumpToEclipse(bool solar)
    {
        const double limit = glm::radians(solar ? 0.55 : 0.95);
        for (double t = jd + 0.05; t < jd + 3.0 * 365.25; t += 1.0 / 72.0) {
            if (Separation(t, solar) > limit) continue;
            double best = t, bestValue = 10.0;
            for (double u = t - 0.1; u < t + 0.2; u += 1.0 / 1440.0) {
                const double v = Separation(u, solar);
                if (v < bestValue) {
                    bestValue = v;
                    best = u;
                }
            }
            jd = best;
            rateIndex = 1;
            UpdateBodies();
            const int target = solar ? kEarth : kMoon;
            Focus(target);
            transition = 1.0f;
            // camera: dinspre Soare, putin intr-o parte (fata luminata, pe care cade umbra)
            const glm::dvec3 toSun = glm::normalize(bodies[kSun].position - bodies[target].position);
            const glm::dvec3 side = glm::normalize(glm::cross(toSun, glm::dvec3(0.0, 1.0, 0.0)));
            const glm::dvec3 dir = glm::normalize(toSun + side * 0.35 + glm::dvec3(0.0, 0.15, 0.0));
            yaw = std::atan2(dir.x, dir.z);
            pitch = std::asin(dir.y);
            distance = bodies[target].radius * (solar ? 3.2 : 5.0);
            eclipseMessage = std::string(solar ? "Eclipsa de Soare: " : "Eclipsa de Luna: ") + sky::FormatDate(jd);
            audio.Play(sounds.eclipse, 0.6f);
            return;
        }
        eclipseMessage = "Nicio eclipsa in urmatorii 3 ani (in acest model)";
    }

    // ---------------------------------------------------------------------------------------------
    // Desenare

    float DayFactor() const
    {
        if (!brasov) return 0.0f;
        const glm::vec3 sunLocal = glm::vec3(glm::transpose(localFrame) * glm::normalize(bodies[kSun].position - observer));
        return glm::smoothstep(-0.16f, 0.10f, sunLocal.y);
    }

    glm::mat4 ModelOf(int i, const glm::dvec3& eye, double radius) const
    {
        const Body& b = bodies[static_cast<std::size_t>(i)];
        glm::mat4 m(glm::mat3(b.frame * radius));
        m[3] = glm::vec4(glm::vec3(b.position - eye), 1.0f);
        return m;
    }

    void SetCommon(const gl::Shader& s) const
    {
        s.Use();
        s.Set("uLogDepth", logDepthCoef);
        s.Set("uExposure", 1.0f);
    }

    // Harta de umbre a sistemului urmarit (planeta, Luna, inelele), in coordonatele relative la camera.
    void ShadowPass(int center, const glm::dvec3& eye)
    {
        // TODO (cerintele comune): umbrele, cu o harta de adancime randata din directia Soarelui. Unde se vad: inelele
        // lui Saturn pe planeta si planeta pe inele (cand focus e Saturn). Harta acopera doar sistemul urmarit (centrul
        // = planeta, raza = raza exterioara a inelelor, kRingOuter * planetScale), in coordonatele relative la camera
        // (centrul - eye). In harta se deseneaza planeta (sfera) si inelele (cu alpha: fragmentele transparente dintre
        // inele trebuie aruncate cu discard). Apoi frame->SetShadow(true, matricea luminii...); planet.frag si
        // rings.frag folosesc deja ShadowFactor. Ca extindere: eclipsele (umbra Lunii pe Pamant si a Pamantului pe Luna).
        (void)center;
        (void)eye;
        frame->SetShadow(false);
    }

    static Environment EnvironmentFor(const glm::vec3& sunDir)
    {
        Environment env;
        env.sunDirection = sunDir;
        env.ambient = glm::vec3(0.0f);
        return env;
    }

    void DrawBody(int i, const glm::dvec3& eye)
    {
        const Body& b = bodies[static_cast<std::size_t>(i)];
        const glm::mat4 model = ModelOf(i, eye, b.radius);
        const glm::vec3 sunRel = glm::vec3(bodies[kSun].position - eye);
        if (i == kSun) {
            SetCommon(sunShader);
            sunShader.Set("uModel", model);
            sunShader.Set("uTime", time);
            sphere->Draw();
            return;
        }
        SetCommon(planetShader);
        planetShader.Set("uModel", model);
        planetShader.Set("uSunPos", sunRel);
        planetShader.Set("uKind", i == kEarth ? 1 : (i == kMoon ? 2 : 0));
        planetShader.Set("uAtmosphere", kBodies[static_cast<std::size_t>(i)].atmosphere);
        planetShader.Set("uCloudShift", static_cast<float>(std::fmod((jd - sky::kJ2000) * 0.02, 1.0)));
        b.texture.Bind(0);
        nightTex.Bind(1);
        cloudTex.Bind(2);
        planetShader.Set("uDay", 0);
        planetShader.Set("uNight", 1);
        planetShader.Set("uClouds", 2);
        planetShader.Set("uShadowMap", kShadowTextureUnit);
        sphere->Draw();
    }

    void DrawRings(const glm::dvec3& eye)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        SetCommon(ringShader);
        ringShader.Set("uModel", ModelOf(kSaturn, eye, planetScale));
        ringShader.Set("uSunPos", glm::vec3(bodies[kSun].position - eye));
        ringShader.Set("uShadowMap", kShadowTextureUnit);
        ringTex.Bind(0);
        ringShader.Set("uRings", 0);
        ringMesh->Draw();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void DrawGlow(const glm::dvec3& eye, float size)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDepthMask(GL_FALSE);
        glowShader.Use();
        glowShader.Set("uLogDepth", logDepthCoef);
        glowShader.Set("uCenter", glm::vec3(bodies[kSun].position - eye));
        glowShader.Set("uSize", size);
        glowShader.Set("uColor", glm::vec3(1.0f, 0.78f, 0.45f));
        quad->Draw();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void DrawStars(float fade, float sizeScale)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDepthMask(GL_FALSE);
        starShader.Use();
        starShader.Set("uViewport", glm::vec2(Width(), Height()));
        starShader.Set("uFade", fade);
        starShader.Set("uSizeScale", sizeScale);
        quad->DrawInstanced(starInstances.Count());
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // Planetele prea mici pe ecran (sub ~2 pixeli): puncte colorate, ca stelele.
    void DrawPlanetPoints(const glm::dvec3& eye, const glm::mat4& proj, bool all)
    {
        std::vector<glm::mat4> models;
        std::vector<glm::vec4> colors;
        const double pixel = 2.0 * std::tan(glm::radians(static_cast<double>(fovDegrees)) * 0.5) / Height();
        for (std::size_t i = 1; i < kBodies.size(); ++i) {
            const glm::dvec3 rel = bodies[i].position - eye;
            const double dist = glm::length(rel);
            if (!all && bodies[i].radius / dist > pixel * 2.0) continue;
            if (brasov && static_cast<int>(i) == kEarth) continue;
            if (brasov && static_cast<int>(i) == kMoon) continue;
            glm::mat4 m(1.0f);
            m[3] = glm::vec4(glm::vec3(rel / dist), 1.0f);
            m[0][0] = 3.5f;
            models.push_back(m);
            colors.push_back(glm::vec4(kBodies[i].color, 0.9f));
        }
        (void)proj;
        if (models.empty()) return;
        pointInstances.Set(models, colors);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDepthMask(GL_FALSE);
        starShader.Use();
        starShader.Set("uViewport", glm::vec2(Width(), Height()));
        starShader.Set("uFade", 1.0f);
        starShader.Set("uSizeScale", 1.0f);
        pointQuad->DrawInstanced(pointInstances.Count());
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void DrawConstellations(float alpha)
    {
        if (!showConstellations) return;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        lineShader.Use();
        lineShader.Set("uSky", true);
        lineShader.Set("uLogDepth", logDepthCoef);
        lineShader.Set("uModel", glm::mat4(1.0f));
        lineShader.Set("uColor", glm::vec4(0.35f, 0.55f, 0.95f, 0.45f * alpha));
        constellationLines->Draw();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void DrawOrbits(const glm::dvec3& eye)
    {
        if (!showOrbits) return;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        lineShader.Use();
        lineShader.Set("uSky", false);
        lineShader.Set("uLogDepth", logDepthCoef);
        for (std::size_t i = 0; i < orbits.size(); ++i) {
            if (!orbits[i]) continue;
            const glm::dvec3 origin = static_cast<int>(i) == kMoon ? bodies[kEarth].position : glm::dvec3(0.0);
            glm::mat4 m(1.0f);
            m[3] = glm::vec4(glm::vec3(origin - eye), 1.0f);
            lineShader.Set("uModel", m);
            const float a = static_cast<int>(i) == focus ? 0.7f : 0.35f;
            lineShader.Set("uColor", glm::vec4(kBodies[i].color * 0.8f, a));
            orbits[i]->Draw();
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void OnRender() override
    {
        if (brasov) {
            RenderBrasov();
            return;
        }
        // camera: orbita in jurul corpului urmarit; scena e desenata relativ la pozitia camerei
        const glm::dvec3 target = CameraTarget();
        const double dist = CurrentDistance();
        const glm::dvec3 dir(std::cos(pitch) * std::sin(yaw), std::sin(pitch), std::cos(pitch) * std::cos(yaw));
        eye = target + dir * dist;
        double nearest = 1e12;
        for (const Body& b : bodies) nearest = std::min(nearest, glm::length(b.position - eye) - b.radius);
        const float nearPlane = logDepth ? 1e-3f : static_cast<float>(glm::clamp(nearest * 0.3, 1e-3, 1e6));
        const float farPlane = 4.0e7f;
        logDepthCoef = logDepth ? 2.0f / std::log2(farPlane + 1.0f) : 0.0f;
        view = glm::lookAt(glm::vec3(0.0f), glm::vec3(-dir), glm::vec3(0.0f, 1.0f, 0.0f));
        projection = glm::perspective(glm::radians(fovDegrees), AspectRatio(), nearPlane, farPlane);

        frame->SetCamera(view, projection, glm::vec3(0.0f));
        ShadowPass(focus, eye);
        frame->SetCamera(view, projection, glm::vec3(0.0f));
        frame->Upload();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_CULL_FACE);
        glDisable(GL_DEPTH_TEST); // cerul: primul, fara adancime (corpurile se deseneaza peste el)
        DrawStars(1.0f, 1.0f);
        DrawConstellations(1.0f);
        glEnable(GL_DEPTH_TEST);
        for (int i = 0; i < static_cast<int>(kBodies.size()); ++i) DrawBody(i, eye);
        DrawOrbits(eye);
        DrawRings(eye);
        DrawGlow(eye, static_cast<float>(bodies[kSun].radius * 7.0));
        DrawPlanetPoints(eye, projection, false);
    }

    // ---------------------------------------------------------------------------------------------
    // Vederea din Brasov

    void UpdateObserver()
    {
        const double lat = glm::radians(kBrasovLat), lon = glm::radians(kBrasovLon);
        const glm::dvec3 up(std::cos(lat) * std::cos(lon), std::sin(lat), -std::cos(lat) * std::sin(lon));
        const glm::dvec3 east(-std::sin(lon), 0.0, -std::cos(lon));
        const glm::dvec3 north(-std::sin(lat) * std::cos(lon), std::cos(lat), std::sin(lat) * std::sin(lon));
        const Body& earth = bodies[kEarth];
        const double r = kBodies[kEarth].radiusKm / 1000.0 + kBrasovAltitude;
        observer = earth.position + earth.frame * (up * r);
        // sistemul local: x = est, y = sus, z = sud (dreapta: est x sus = sud)
        localFrame = glm::dmat3(earth.frame * east, earth.frame * up, -(earth.frame * north));
    }

    void RenderBrasov()
    {
        // la scara reala, ca Soarele si Luna sa aiba marimea aparenta corecta (~0,5 grade)
        const float savedScale = planetScale;
        if (planetScale != 1.0f) {
            planetScale = 1.0f;
            UpdateBodies();
        }
        UpdateObserver();
        eye = observer;
        const double az = glm::radians(viewAzimuth), alt = glm::radians(viewAltitude);
        const glm::dvec3 lookLocal(std::sin(az) * std::cos(alt), std::sin(alt), -std::cos(az) * std::cos(alt));
        const glm::vec3 look = glm::vec3(localFrame * lookLocal);
        const glm::vec3 up = glm::vec3(localFrame[1]);
        view = glm::lookAt(glm::vec3(0.0f), look, up);
        projection = glm::perspective(glm::radians(fovDegrees), AspectRatio(), 1e-6f, 1e8f);
        logDepthCoef = 0.0f;
        const glm::mat3 toLocal = glm::transpose(glm::mat3(localFrame));
        const glm::vec3 sunLocal = toLocal * glm::vec3(glm::normalize(bodies[kSun].position - observer));
        const glm::vec3 moonLocal = toLocal * glm::vec3(glm::normalize(bodies[kMoon].position - observer));
        const float day = glm::smoothstep(-0.16f, 0.10f, sunLocal.y);
        const glm::dvec3 moonToSun = glm::normalize(bodies[kSun].position - bodies[kMoon].position);
        const float phase = static_cast<float>(0.5 * (1.0 + glm::dot(moonToSun, glm::normalize(observer - bodies[kMoon].position))));

        frame->SetCamera(view, projection, glm::vec3(0.0f));
        frame->SetShadow(false); // eclipsa de Luna: calculata in planet.frag
        frame->SetCamera(view, projection, glm::vec3(0.0f));
        frame->Upload();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST); // fara adancime: corpurile se deseneaza de la cel mai departat la cel mai apropiat
        glDisable(GL_CULL_FACE);
        const glm::mat4 invViewProj = glm::inverse(projection * view);
        atmoShader.Use();
        atmoShader.Set("uInvViewProj", invViewProj);
        atmoShader.Set("uLocal", toLocal);
        atmoShader.Set("uSunDir", sunLocal);
        atmoShader.Set("uMoonDir", moonLocal);
        atmoShader.Set("uMoonLight", phase);
        atmoShader.Set("uCloudCover", cloudCover);
        atmoShader.Set("uTime", static_cast<float>((jd - sky::kJ2000) * 86400.0 * 0.01));
        atmoShader.Set("uMode", 0);
        glBindVertexArray(emptyVao);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        const float starFade = glm::clamp(1.0f - day * 1.1f, 0.0f, 1.0f);
        DrawStars(starFade, 1.0f + 0.4f * (60.0f / fovDegrees - 1.0f) * 0.2f);
        DrawConstellations(starFade);
        DrawPlanetPoints(eye, projection, true);
        DrawBody(kSun, eye);
        DrawGlow(eye, static_cast<float>(bodies[kSun].radius * 5.0));
        DrawBody(kMoon, eye);

        // norii, peste cer si corpuri
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        atmoShader.Use();
        atmoShader.Set("uMode", 1);
        glBindVertexArray(emptyVao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glDisable(GL_BLEND);

        // muntii si pamantul (in metri, in sistemul local)
        glm::mat4 local(glm::mat3(localFrame) * 1e-6f);
        local[3] = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        local = local * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -2.0f, 0.0f));
        groundShader.Use();
        groundShader.Set("uModel", local);
        const glm::vec3 skyLight = glm::mix(glm::vec3(0.05f, 0.06f, 0.08f) + glm::vec3(0.12f) * phase * glm::clamp(moonLocal.y * 3.0f, 0.0f, 1.0f),
                                            glm::vec3(0.9f, 0.9f, 0.85f), day);
        groundShader.Set("uLight", skyLight);
        groundShader.Set("uHaze", glm::mix(glm::vec3(0.02f, 0.025f, 0.035f), glm::vec3(0.55f, 0.65f, 0.8f), day));
        horizonTex.Bind(0);
        groundShader.Set("uTexture", 0);
        groundMesh->Draw();
        horizonMesh->Draw();
        glEnable(GL_DEPTH_TEST);

        if (savedScale != 1.0f) {
            planetScale = savedScale;
            UpdateBodies();
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Interfata: etichetele (proiectate pe ecran) si fereastra de control

    bool Project(const glm::vec3& rel, ImVec2& out, bool direction = false) const
    {
        const glm::vec4 clip = projection * view * glm::vec4(rel, direction ? 0.0f : 1.0f) + (direction ? glm::vec4(0, 0, 0, 0) : glm::vec4(0.0f));
        glm::vec4 c = clip;
        if (direction) c = projection * glm::vec4(glm::mat3(view) * rel, 1.0f);
        if (c.w <= 0.0f) return false;
        const glm::vec2 ndc = glm::vec2(c) / c.w;
        if (std::abs(ndc.x) > 1.1f || std::abs(ndc.y) > 1.1f) return false;
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        out = ImVec2((ndc.x * 0.5f + 0.5f) * display.x, (0.5f - ndc.y * 0.5f) * display.y);
        return true;
    }

    void Labels()
    {
        if (!showLabels) return;
        ImDrawList* draw = ImGui::GetBackgroundDrawList();
        ImVec2 p;
        for (std::size_t i = 0; i < kBodies.size(); ++i) {
            if (brasov && static_cast<int>(i) == kEarth) continue;
            const glm::vec3 rel = glm::vec3(bodies[i].position - eye);
            const bool dir = brasov;
            if (!Project(dir ? glm::normalize(rel) : rel, p, dir)) continue;
            if (brasov && (glm::transpose(glm::mat3(localFrame)) * glm::normalize(rel)).y < -0.02f) continue; // sub orizont
            const glm::vec3 c = kBodies[i].color;
            draw->AddText(ImVec2(p.x + 8, p.y - 7), ImGui::ColorConvertFloat4ToU32(ImVec4(c.r, c.g, c.b, 0.9f)), kBodies[i].name);
        }
        if (showConstellations) {
            for (const Constellation& c : constellations) {
                if (!Project(c.center, p, true)) continue;
                if (brasov && (glm::transpose(glm::mat3(localFrame)) * c.center).y < 0.0f) continue;
                draw->AddText(p, IM_COL32(110, 150, 230, 170), c.name.c_str());
            }
        }
        if (brasov) {
            const char* cardinal[] = {"N", "E", "S", "V"};
            for (int k = 0; k < 4; ++k) {
                const double a = glm::radians(90.0 * k);
                const glm::vec3 d = glm::vec3(localFrame * glm::dvec3(std::sin(a), 0.02, -std::cos(a)));
                if (Project(d, p, true)) draw->AddText(ImGui::GetFont(), 22.0f, ImVec2(p.x - 6, p.y - 30), IM_COL32(240, 200, 120, 220), cardinal[k]);
            }
            for (const auto& [index, name] : starNames) {
                const glm::vec3 d = starDirs[static_cast<std::size_t>(index)];
                if ((glm::transpose(glm::mat3(localFrame)) * d).y < 0.02f || DayFactor() > 0.5f) continue;
                if (Project(d, p, true)) draw->AddText(ImVec2(p.x + 5, p.y + 2), IM_COL32(200, 200, 210, 140), name.c_str());
            }
        }
    }

    void OnGui() override
    {
        Labels();
        if (!eclipseMessage.empty()) HudBanner(eclipseMessage, {1.0f, 0.85f, 0.5f, 1.0f});
        if (!showGui) return;
        Hud("Planetariu - Sistemul Solar la scara",
            {"0-9 corpul urmarit   click dreapta + mouse rotire   rotita zoom",
             "spatiu pauza   + / - viteza   R inapoi   N acum   B vederea din Brasov",
             "C constelatii   L etichete   O orbite   H interfata   M sunet"});
        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 340.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(330.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Planetariu");
        ImGui::Text("%s", sky::FormatDate(jd).c_str());
        if (ImGui::SliderInt("Viteza", &rateIndex, 0, static_cast<int>(kRates.size()) - 1, kRates[static_cast<std::size_t>(rateIndex)].name)) audio.Play(sounds.click, 0.4f);
        ImGui::Checkbox("Inapoi in timp", &reverse);
        ImGui::SameLine();
        if (ImGui::Button("Acum")) jd = JsStartJulian();
        if (ImGui::Button("Urmatoarea eclipsa de Soare")) JumpToEclipse(true);
        if (ImGui::Button("Urmatoarea eclipsa de Luna")) JumpToEclipse(false);
        ImGui::Separator();
        ImGui::TextUnformatted("Corpul urmarit");
        for (int i = 0; i < static_cast<int>(kBodies.size()); ++i) {
            if (i % 4 != 0) ImGui::SameLine();
            if (ImGui::RadioButton(kBodies[static_cast<std::size_t>(i)].name, focus == i && !brasov)) Focus(i);
        }
        bool b = brasov;
        if (ImGui::Checkbox("Cerul din Brasov (Piata Sfatului)", &b)) SetBrasov(b);
        if (brasov) {
            float az = static_cast<float>(viewAzimuth), alt = static_cast<float>(viewAltitude);
            if (ImGui::SliderFloat("Azimut", &az, 0.0f, 360.0f, "%.0f")) viewAzimuth = az;
            if (ImGui::SliderFloat("Inaltime", &alt, -10.0f, 89.0f, "%.0f")) viewAltitude = alt;
            ImGui::SliderFloat("Nori", &cloudCover, 0.0f, 1.0f);
        }
        ImGui::SliderFloat("Marirea planetelor", &planetScale, 1.0f, 200.0f, "x%.0f", ImGuiSliderFlags_Logarithmic);
        ImGui::SliderFloat("Campul vizual", &fovDegrees, 5.0f, 100.0f, "%.0f grade");
        ImGui::Checkbox("Constelatii", &showConstellations);
        ImGui::SameLine();
        ImGui::Checkbox("Etichete", &showLabels);
        ImGui::SameLine();
        ImGui::Checkbox("Orbite", &showOrbits);
        ImGui::Checkbox("Adancime logaritmica", &logDepth);
        const Body& f = bodies[static_cast<std::size_t>(focus)];
        ImGui::Text("Distanta de la Soare: %.3f UA", glm::length(f.position) / sky::kAu);
        ImGui::Text("Distanta camerei: %.0f km", CurrentDistance() * 1000.0);
        audio.Gui();
        ImGui::End();
    }

    // ---------------------------------------------------------------------------------------------
    // Stare

    std::optional<FrameUniforms> frame;
    Audio audio;
    gl::Shader planetShader, sunShader, ringShader, glowShader, lineShader, starShader, groundShader, atmoShader;
    std::optional<Mesh> sphere, ringMesh, quad, pointQuad, horizonMesh, groundMesh, constellationLines;
    std::vector<std::optional<Mesh>> orbits;
    gl::Texture2D nightTex, cloudTex, ringTex, horizonTex, white;
    InstanceBuffer starInstances, pointInstances;
    unsigned int emptyVao = 0;

    std::array<Body, 10> bodies;
    std::vector<glm::vec3> starDirs;
    std::vector<std::pair<int, std::string>> starNames;
    std::vector<Constellation> constellations;

    double jd = sky::kJ2000;
    double orbitsJd = -1e9;
    float orbitsScale = -1.0f;
    int rateIndex = 3;
    bool reverse = false;
    float planetScale = 1.0f;
    float time = 0.0f;

    int focus = kEarth, previousFocus = kEarth;
    glm::dvec3 previousTarget{0.0};
    double distance = 100.0, previousDistance = 100.0;
    double yaw = 0.8, pitch = 0.3;
    float transition = 1.0f;
    float fovDegrees = 50.0f;
    glm::dvec3 eye{0.0};
    glm::mat4 view{1.0f}, projection{1.0f};
    bool logDepth = true;
    float logDepthCoef = 0.0f;

    bool brasov = false;
    glm::dvec3 observer{0.0};
    glm::dmat3 localFrame{1.0};
    double viewAzimuth = 180.0, viewAltitude = 25.0;
    float cloudCover = 0.3f;

    bool showGui = true, showConstellations = true, showLabels = true, showOrbits = true;
    std::string eclipseMessage;

    struct {
        int space = -1, night = -1, fly = -1, click = -1, eclipse = -1, warp = -1;
    } sounds;
    struct {
        int space = -1, night = -1;
    } voices;
};

int main()
{
    static PlanetariumApp app;
    return app.Run();
}
