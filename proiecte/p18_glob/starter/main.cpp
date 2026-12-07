// Proiect 18 - Glob interactiv: tari, capitale si relief (cod de baza)
//
// Datele sunt gata (make_assets.py, din Natural Earth si Terrain Tiles): harta fizica (pamant.jpg), normal map-ul
// (normale.png), inaltimile (inaltimi.png), norii, tarile (tari.txt) si capitalele (capitale.txt, cu atlasul
// etichetelor etichete.png). Codul de baza le incarca, deseneaza stelele, soarele, stratul de nori si reperele
// capitalelor, cu un shader propriu pentru glob (shaders/globe.*) si fisa tarii alese din lista.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

constexpr float kEarthRadiusKm = 6371.0f;

// Punctul de pe sfera unitate pentru longitudinea / latitudinea date (grade): longitudinea 0 pe +Z, 90 E pe +X.
glm::vec3 FromLonLat(float lonDeg, float latDeg)
{
    const float lon = glm::radians(lonDeg), lat = glm::radians(latDeg);
    return {std::cos(lat) * std::sin(lon), std::sin(lat), std::cos(lat) * std::cos(lon)};
}

glm::vec2 ToLonLat(const glm::vec3& p)
{
    const glm::vec3 n = glm::normalize(p);
    return {glm::degrees(std::atan2(n.x, n.z)), glm::degrees(std::asin(glm::clamp(n.y, -1.0f, 1.0f)))};
}

float GreatCircleKm(glm::vec2 a, glm::vec2 b)
{
    return std::acos(glm::clamp(glm::dot(FromLonLat(a.x, a.y), FromLonLat(b.x, b.y)), -1.0f, 1.0f)) * kEarthRadiusKm;
}

struct Country {
    int id = 0;
    std::string name, continent, iso, capital;
    double population = 0.0, gdp = 0.0;
    glm::vec2 label{0.0f}; // longitudine, latitudine
};

struct Capital {
    std::string name;
    glm::vec2 lonLat{0.0f};
    int country = 0;
    double population = 0.0;
    int cell = 0;
    float width = 64.0f; // latimea textului in atlas (pixeli din 256)
};

std::string Thousands(double v)
{
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.0f", v);
    std::string s = buf, out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (i > 0 && (s.size() - i) % 3 == 0) out += '.';
        out += s[i];
    }
    return out;
}

} // namespace

class GlobeApp : public Application {
public:
    GlobeApp() : Application({.title = "Proiect 18 - Glob interactiv"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->AddFontDefault();
        ImFontConfig cfg;
        cfg.SizePixels = 22.0f;
        bigFont = io.Fonts->AddFontDefault(&cfg);

        globeShader = LoadShader(paths::Lab("shaders/globe.vert"), paths::Lab("shaders/globe.frag"));
        cloudShader = LoadShader(paths::Lab("shaders/globe.vert"), paths::Lab("shaders/clouds.frag"));
        for (const auto* s : {&globeShader, &cloudShader}) BindUniformBlock(*s, "Frame", kFrameBinding);

        dayTexture = LoadTexture(Asset("pamant.jpg"));
        normalTexture = LoadTexture(Asset("normale.png"));
        cloudTexture = LoadTexture(Asset("nori.png"));
        labelAtlas = LoadTexture(Asset("etichete.png"));
        heights = Heightfield::FromPng16(Asset("inaltimi.png"), 1.0f);         // metri

        LoadCountries();
        LoadCapitals();
        BuildGlobe();
        BuildStars();
        BuildMarkers();
        sunMesh.emplace(geometry::Sphere(1.0f, 24, 12));

        // momentul de acum (UTC): ziua anului si ora
        const std::time_t now = std::time(nullptr);
        const std::tm* utc = std::gmtime(&now);
        dayOfYear = utc->tm_yday + 1;
        utcHours = static_cast<float>(utc->tm_hour) + static_cast<float>(utc->tm_min) / 60.0f;

        camera.nearPlane = 0.002f;
        camera.farPlane = 200.0f;
        camera.fovDegrees = 40.0f;
        // pornim deasupra Romaniei
        yaw = targetYaw = glm::radians(25.0f);
        pitch = targetPitch = glm::radians(38.0f);
        distance = targetDistance = 3.0f;

        audio.Init();
        sounds.ambient = audio.Load(Asset("sunete/ambianta.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        sounds.whoosh = audio.Load(Asset("sunete/zbor.wav"));
        sounds.ping = audio.Load(Asset("sunete/ping.wav"));
        sounds.wind = audio.Load(Asset("sunete/vant.wav"));
        voices.ambient = audio.Play(sounds.ambient, 0.25f, 1.0f, true);
        voices.wind = audio.Play(sounds.wind, 0.0f, 1.0f, true);

        glEnable(GL_DEPTH_TEST);
    }

    // ---------------------------------------------------------------------------------------------
    // Datele: tari.txt si capitale.txt (campuri separate de tab, generate de make_assets.py din Natural Earth)

    static std::vector<std::vector<std::string>> ReadTable(const std::string& path)
    {
        std::vector<std::vector<std::string>> rows;
        std::ifstream file(path);
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::vector<std::string> cells;
            std::stringstream ss(line);
            std::string cell;
            while (std::getline(ss, cell, '\t')) cells.push_back(cell);
            rows.push_back(cells);
        }
        return rows;
    }

    void LoadCountries()
    {
        countries.assign(1, Country{}); // id 0 = ocean
        for (const auto& r : ReadTable(Asset("tari.txt"))) {
            if (r.size() < 9) continue;
            Country c;
            c.id = std::stoi(r[0]);
            c.name = r[1], c.continent = r[2], c.iso = r[5], c.capital = r[6];
            c.population = std::stod(r[3]);
            c.gdp = std::stod(r[4]);
            c.label = {std::stof(r[7]), std::stof(r[8])};
            if (c.id >= static_cast<int>(countries.size())) countries.resize(static_cast<std::size_t>(c.id) + 1);
            countries[static_cast<std::size_t>(c.id)] = c;
        }
        for (std::size_t i = 1; i < countries.size(); ++i) sortedCountries.push_back(static_cast<int>(i));
        std::sort(sortedCountries.begin(), sortedCountries.end(), [&](int a, int b) { return countries[static_cast<std::size_t>(a)].name < countries[static_cast<std::size_t>(b)].name; });
    }

    void LoadCapitals()
    {
        for (const auto& r : ReadTable(Asset("capitale.txt"))) {
            if (r.size() < 7) continue;
            Capital c;
            c.name = r[0];
            c.lonLat = {std::stof(r[2]), std::stof(r[1])};
            c.country = std::stoi(r[3]);
            c.population = std::stod(r[4]);
            c.cell = std::stoi(r[5]);
            c.width = std::stof(r[6]);
            if (c.name == "Bucuresti") home = static_cast<int>(capitals.size());
            capitals.push_back(c);
        }
    }

    int CapitalIndex(const std::string& name) const
    {
        for (std::size_t i = 0; i < capitals.size(); ++i)
            if (capitals[i].name == name) return static_cast<int>(i);
        return -1;
    }

    // ---------------------------------------------------------------------------------------------
    // Globul: sfera UV (u = longitudinea, v = latitudinea), cu varfurile ridicate dupa relief (exagerat)

    float HeightAt(float lonDeg, float latDeg) const // metri
    {
        const float x = (lonDeg + 180.0f) / 360.0f * static_cast<float>(heights.Width() - 1);
        const float z = (90.0f - latDeg) / 180.0f * static_cast<float>(heights.Depth() - 1);
        return std::max(0.0f, heights.HeightAt(x - heights.SizeX() * 0.5f, z - heights.SizeZ() * 0.5f));
    }

    float SurfaceRadius(glm::vec2 lonLat) const { return 1.0f + HeightAt(lonLat.x, lonLat.y) / (kEarthRadiusKm * 1000.0f) * exaggeration; }

    // Cerinta 1: sfera UV texturata. Cerinta 2: relieful (deplasarea varfurilor).
    void BuildGlobe()
    {
        // TODO (cerinta 1): globeData = o grila de (kSlices + 1) x (kStacks + 1) varfuri: u = i / kSlices
        // (longitudinea de la -180 la 180), v = j / kStacks (latitudinea de la -90 la 90); pozitia = FromLonLat(lon, lat),
        // texCoords = (u, v); doua triunghiuri pe fiecare celula. Coloana i = kSlices repeta coloana 0 (alta coordonata u).
        // TODO (cerinta 2): varful se ridica dupa relief: pozitia * SurfaceRadius({lon, lat}) (inaltimea din
        // inaltimi.png, exagerata). La schimbarea exagerarii se rescriu doar varfurile (UpdateVertices).
        // Deocamdata: sfera din engine (alta impartire a texturii).
        globeData = geometry::Sphere(1.0f, 128, 64);
        if (globeMesh) globeMesh->UpdateVertices(globeData.vertices);
        else globeMesh.emplace(globeData);
        appliedExaggeration = exaggeration;
    }

    void BuildStars()
    {
        MeshData d;
        std::uint32_t rng = 18;
        for (int i = 0; i < 5000; ++i) {
            const glm::vec3 p = glm::normalize(RandomInBox(rng, glm::vec3(1.0f)) + glm::vec3(1e-4f));
            const float b = std::pow(Random01(rng), 6.0f) * 0.9f + 0.1f;
            Vertex v;
            v.position = p * 150.0f;
            v.color = glm::vec4(glm::vec3(b) * glm::mix(glm::vec3(0.8f, 0.85f, 1.0f), glm::vec3(1.0f, 0.9f, 0.8f), Random01(rng)), 1.0f);
            d.vertices.push_back(v);
            d.indices.push_back(static_cast<std::uint32_t>(i));
        }
        stars.emplace(d, GL_POINTS);
    }

    // Reperele capitalelor (stalpi mici, instantiati) si etichetele (billboard-uri, un singur mesh rescris in
    // fiecare cadru: 4 varfuri pe eticheta).
    void BuildMarkers()
    {
        pinMesh.emplace(shapes::Cylinder(1.0f, 1.0f, 8));
        pinInstances.Attach(*pinMesh);
        std::vector<glm::mat4> pins;
        std::vector<glm::vec4> colors;
        for (std::size_t i = 0; i < capitals.size(); ++i) {
            pins.push_back(PinMatrix(capitals[i].lonLat, 0.0009f, 0.0045f));
            colors.push_back(static_cast<int>(i) == home ? glm::vec4(1.0f, 0.8f, 0.1f, 1.0f) : glm::vec4(0.9f, 0.15f, 0.12f, 1.0f));
        }
        pinInstances.Set(pins, colors);
        labelData.vertices.assign(capitals.size() * 4, Vertex{});
        for (std::size_t i = 0; i < capitals.size(); ++i) {
            const auto b = static_cast<std::uint32_t>(i * 4);
            labelData.indices.insert(labelData.indices.end(), {b, b + 1, b + 2, b, b + 2, b + 3});
        }
        labelMesh.emplace(labelData);
    }

    // Un cilindru vertical pe glob in punctul lon/lat (raza, inaltimea in unitati de raza a Pamantului).
    glm::mat4 PinMatrix(glm::vec2 lonLat, float radius, float height) const
    {
        const glm::vec3 up = FromLonLat(lonLat.x, lonLat.y);
        const glm::vec3 east = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), up) + glm::vec3(1e-5f, 0.0f, 0.0f));
        const glm::vec3 north = glm::cross(up, east);
        glm::mat4 m(1.0f);
        m[0] = glm::vec4(east * radius, 0.0f);
        m[1] = glm::vec4(up * height, 0.0f);
        m[2] = glm::vec4(north * radius, 0.0f);
        m[3] = glm::vec4(up * (SurfaceRadius(lonLat) - 0.0005f), 1.0f);
        return m;
    }

    // ---------------------------------------------------------------------------------------------
    // Soarele: punctul subsolar (declinatia dupa ziua anului, longitudinea dupa ora UTC; fara ecuatia timpului)

    glm::vec3 SunDirection() const
    {
        const float decl = 23.44f * std::sin(glm::radians(360.0f / 365.0f * static_cast<float>(284 + dayOfYear)));
        return FromLonLat(-15.0f * (utcHours - 12.0f), decl);
    }

    // ---------------------------------------------------------------------------------------------
    // Camera orbitala: tragerea cu mouse-ul roteste (mai incet aproape de suprafata), rotita = zoom, cu inertie

    glm::vec3 CameraPosition() const
    {
        return distance * glm::vec3(std::cos(pitch) * std::sin(yaw), std::sin(pitch), std::cos(pitch) * std::cos(yaw));
    }

    void FlyTo(glm::vec2 lonLat, float dist)
    {
        targetYaw = glm::radians(lonLat.x);
        while (targetYaw - yaw > glm::pi<float>()) targetYaw -= glm::two_pi<float>();
        while (targetYaw - yaw < -glm::pi<float>()) targetYaw += glm::two_pi<float>();
        targetPitch = glm::radians(glm::clamp(lonLat.y, -80.0f, 80.0f));
        targetDistance = dist;
        audio.Play(sounds.whoosh, 0.4f);
    }

    // Cerinta 4: rotirea si zoom-ul cu mouse-ul.
    void UpdateOrbit(const Input& in, float dt)
    {
        // TODO (cerinta 4): tragerea cu mouse-ul (in.MouseDelta, cand nu e deasupra interfetei) schimba targetYaw si
        // targetPitch, mai incet cand camera e aproape de suprafata (inmultit cu distance - 1); rotita (ScrollDelta)
        // schimba targetDistance (de exemplu (d - 1) * 0.85^scroll), limitata intre 1.06 si 8; si tastele WASD / Q E.
        // yaw, pitch si distance tind lin spre tinte (inertie); camera sta in CameraPosition() si priveste centrul.
        // Deocamdata: globul se roteste singur.
        (void)in;
        targetYaw += dt * 0.05f;
        const float s = 1.0f - std::exp(-5.0f * dt);
        yaw += (targetYaw - yaw) * s;
        pitch += (targetPitch - pitch) * s;
        distance += (targetDistance - distance) * s;
        camera.SetPosition(CameraPosition());
        camera.LookAt(glm::vec3(0.0f));
    }

    // Extindere (vezi README): click pe tara (picking prin textura de id-uri).
    int PickCountry(glm::vec2 mouse, glm::vec2& lonLat) const
    {
        (void)mouse;
        (void)lonLat;
        return -1;
    }

    void Select(int id)
    {
        selected = id;
        audio.Play(sounds.click, 0.5f);
        if (id > 0 && id < static_cast<int>(countries.size())) FlyTo(countries[static_cast<std::size_t>(id)].label, std::min(targetDistance, 2.2f));
    }

    // ---------------------------------------------------------------------------------------------

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        const Input& in = GetInput();
        if (in.IsMouseDown(GLFW_MOUSE_BUTTON_LEFT) && !wasDown) dragged = 0.0f;
        UpdateOrbit(in, dt);
        // click (fara tragere) = selectarea tarii; mouse-ul deasupra = evidentiere usoara
        glm::vec2 ll;
        if (!in.GuiWantsMouse()) {
            hovered = PickCountry(in.MousePosition(), ll);
            hoverLonLat = ll;
            if (wasDown && !in.IsMouseDown(GLFW_MOUSE_BUTTON_LEFT) && dragged < 4.0f) Select(std::max(0, hovered));
        }
        wasDown = in.IsMouseDown(GLFW_MOUSE_BUTTON_LEFT);
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_C)) showClouds = !showClouds;
            if (in.WasKeyPressed(GLFW_KEY_H) && home >= 0) Select(capitals[static_cast<std::size_t>(home)].country);
            if (in.WasKeyPressed(GLFW_KEY_ESCAPE)) selected = 0;
            if (in.WasKeyPressed(GLFW_KEY_T)) utcHours = std::fmod(utcHours + 1.0f, 24.0f); // o ora mai tarziu
        }
        utcHours += dt * timeSpeed / 3600.0f;
        if (utcHours >= 24.0f) utcHours -= 24.0f, dayOfYear = dayOfYear % 365 + 1;
        cloudOffset = std::fmod(cloudOffset + dt * 0.0015f, 1.0f);
        if (exaggeration != appliedExaggeration) {
            BuildGlobe();
            BuildMarkers();
        }
        UpdateLabels();

        // sunetul: ambianta, vantul aproape de suprafata
        audio.SetListener(camera);
        audio.SetVolume(voices.wind, 0.25f * glm::smoothstep(1.4f, 1.08f, distance));
        audio.SetVolume(voices.ambient, 0.2f * glm::smoothstep(1.2f, 2.5f, distance) + 0.05f);
    }

    // Cerinta 3: numele capitalelor ca billboard-uri.
    void UpdateLabels()
    {
        // TODO (cerinta 3): pentru fiecare capitala, 4 varfuri in labelData (indicii sunt gata, BuildMarkers): un
        // dreptunghi orientat spre camera (vectorii right si up ai camerei, din ViewMatrix), asezat putin deasupra
        // punctului capitalei (FromLonLat * (SurfaceRadius + 0.006)), cu inaltimea proportionala cu distanta pana la
        // camera (deci aceeasi marime pe ecran) si latimea = inaltimea * width / 32. Coordonatele de textura: celula
        // cell din etichete.png (4 celule de 256 x 32 pe rand, atlas de 1024 x 2048; v = 1 sus). Ascundeti
        // (varfuri in 0) etichetele de pe fata nevazuta a globului si, de departe, capitalele mici. Apoi
        // labelMesh->UpdateVertices(labelData.vertices).
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea

    void DrawCasters(bool shadowPass)
    {
        if (shadowPass) return;
        if (showLabels) lit.DrawInstanced(*pinMesh, pinInstances, Material{.shininess = 32.0f, .specular = 0.4f, .fog = false});
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        Environment env;
        env.sunDirection = SunDirection();
        env.sunColor = glm::vec3(1.25f, 1.22f, 1.15f);
        env.ambient = glm::vec3(0.025f, 0.03f, 0.045f);
        env.fogDensity = 0.0f;
        env.dayFactor = 0.0f;
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights(LightSet{});
        frame->SetClipPlane(glm::vec4(0.0f));
        // TODO (cerintele comune): umbrele (shadow mapping din soare, in jurul punctului privit): reperele capitalelor
        // (DrawCasters(true)) in harta de adancime, apoi frame->SetShadow(true, lightMatrix); shaderul globului
        // foloseste deja ShadowFactor.
        frame->Upload();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // stelele si soarele (departe)
        lit.Draw(*stars, glm::translate(glm::mat4(1.0f), camera.Position()), Material{.vertexColor = true, .unlit = true, .fog = false});
        lit.Draw(*sunMesh, glm::scale(glm::translate(glm::mat4(1.0f), camera.Position() + env.sunDirection * 120.0f), glm::vec3(1.1f)), Material{.color = glm::vec4(1.0f, 0.95f, 0.85f, 1.0f), .emissive = glm::vec3(8.0f, 7.5f, 6.5f), .unlit = true, .fog = false});
        glClear(GL_DEPTH_BUFFER_BIT);

        globeShader.Use();
        dayTexture.Bind(0), normalTexture.Bind(2), cloudTexture.Bind(3);
        globeShader.Set("uDay", 0), globeShader.Set("uNormals", 2), globeShader.Set("uClouds", 3);
        globeShader.Set("uScale", 1.0f);
        globeShader.Set("uRelief", reliefStrength);
        globeShader.Set("uCloudOffset", cloudOffset);
        globeShader.Set("uCloudShadow", showClouds ? 1.0f : 0.0f);
        globeMesh->Draw();
        glActiveTexture(GL_TEXTURE0);

        DrawCasters(false);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        if (showClouds) {
            cloudShader.Use();
            cloudTexture.Bind(0);
            cloudShader.Set("uClouds", 0);
            cloudShader.Set("uScale", 1.0f + 0.006f + exaggeration * 0.0002f);
            cloudShader.Set("uCloudOffset", cloudOffset);
            cloudShader.Set("uOpacity", glm::smoothstep(1.03f, 1.25f, distance));
            globeMesh->Draw();
        }
        lit.Draw(*labelMesh, glm::mat4(1.0f), Material{.texture = &labelAtlas, .vertexColor = true, .unlit = true, .fog = false});
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // ---------------------------------------------------------------------------------------------

    void OnGui() override
    {
        char line[200];
        const int hh = static_cast<int>(utcHours), mm = static_cast<int>(std::fmod(utcHours, 1.0f) * 60.0f);
        std::snprintf(line, sizeof line, "ziua %d, %02d:%02d UTC   altitudine %.0f km", dayOfYear, hh, mm, (distance - 1.0f) * kEarthRadiusKm);
        Hud("Proiect 18 - Glob interactiv", {"trageti cu mouse-ul: rotire   rotita / Q E: zoom   click: tara", "T: +1 ora   C: nori   H: Romania", line});

        const float W = static_cast<float>(Width()), H = static_cast<float>(Height());
        if (hovered > 0 && hovered < static_cast<int>(countries.size()) && !GetInput().GuiWantsMouse()) {
            ImGui::BeginTooltip();
            ImGui::Text("%s", countries[static_cast<std::size_t>(hovered)].name.c_str());
            ImGui::TextDisabled("%.2f, %.2f", hoverLonLat.y, hoverLonLat.x);
            ImGui::EndTooltip();
        }
        if (selected > 0 && selected < static_cast<int>(countries.size())) { // fisa tarii
            const Country& c = countries[static_cast<std::size_t>(selected)];
            ImGui::SetNextWindowPos(ImVec2(14.0f, H - 14.0f), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
            ImGui::SetNextWindowBgAlpha(0.7f);
            ImGui::Begin("##tara", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);
            ImGui::PushFont(bigFont);
            ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.35f, 1.0f), "%s", c.name.c_str());
            ImGui::PopFont();
            ImGui::Text("continent: %s   cod: %s", c.continent.c_str(), c.iso.c_str());
            ImGui::Text("capitala: %s", c.capital.c_str());
            ImGui::Text("populatie: %s locuitori", Thousands(c.population).c_str());
            ImGui::Text("PIB: %s mil. USD (%s USD / locuitor)", Thousands(c.gdp).c_str(), Thousands(c.population > 0 ? c.gdp * 1e6 / c.population : 0.0).c_str());
            if (home >= 0) ImGui::Text("distanta de la Bucuresti: %s km", Thousands(GreatCircleKm(capitals[static_cast<std::size_t>(home)].lonLat, c.label)).c_str());
            float solar = std::fmod(utcHours + c.label.x / 15.0f + 48.0f, 24.0f);
            ImGui::Text("ora solara locala: %02d:%02d (%s)", static_cast<int>(solar), static_cast<int>(std::fmod(solar, 1.0f) * 60.0f), glm::dot(FromLonLat(c.label.x, c.label.y), SunDirection()) > 0.0f ? "zi" : "noapte");
            ImGui::End();
        }

        ImGui::SetNextWindowPos(ImVec2(W - 330.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Glob");
        audio.Gui();
        const char* preview = selected > 0 ? countries[static_cast<std::size_t>(selected)].name.c_str() : "(alegeti o tara)";
        if (ImGui::BeginCombo("tara", preview)) {
            for (int id : sortedCountries)
                if (ImGui::Selectable(countries[static_cast<std::size_t>(id)].name.c_str(), id == selected)) Select(id);
            ImGui::EndCombo();
        }
        ImGui::SeparatorText("Relieful");
        ImGui::SliderFloat("exagerare (varfuri)", &exaggeration, 0.0f, 80.0f, "x%.0f");
        ImGui::SliderFloat("normal map", &reliefStrength, 0.0f, 3.0f, "%.1f");
        ImGui::SeparatorText("Ziua si noaptea");
        ImGui::SliderFloat("ora UTC", &utcHours, 0.0f, 23.99f, "%.2f");
        ImGui::SliderInt("ziua anului", &dayOfYear, 1, 365);
        ImGui::SliderFloat("viteza timpului", &timeSpeed, 0.0f, 7200.0f, "x%.0f");
        if (ImGui::Button("Acum")) {
            const std::time_t now = std::time(nullptr);
            const std::tm* utc = std::gmtime(&now);
            dayOfYear = utc->tm_yday + 1, utcHours = static_cast<float>(utc->tm_hour) + static_cast<float>(utc->tm_min) / 60.0f, timeSpeed = 1.0f;
        }
        ImGui::SeparatorText("Straturi");
        ImGui::Checkbox("nori (C)", &showClouds);
        ImGui::Checkbox("capitale", &showLabels);
        ImGui::SameLine();
        ImGui::SliderFloat("##marime", &labelSize, 0.6f, 1.6f, "marime %.1f");
        ImGui::Text("%d tari, %d capitale, %.0f FPS", static_cast<int>(countries.size()) - 1, static_cast<int>(capitals.size()), ImGui::GetIO().Framerate);
        ImGui::End();
    }

    static constexpr int kSlices = 512, kStacks = 256;

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Audio audio;
    ImFont* bigFont = nullptr;
    gl::Shader globeShader, cloudShader;
    struct { int ambient = -1, click = -1, whoosh = -1, ping = -1, wind = -1; } sounds;
    struct { int ambient = -1, wind = -1; } voices;

    gl::Texture2D dayTexture, normalTexture, cloudTexture, labelAtlas;
    Heightfield heights;
    MeshData globeData, labelData;
    std::optional<Mesh> globeMesh, stars, sunMesh, pinMesh, labelMesh;
    InstanceBuffer pinInstances;

    std::vector<Country> countries;
    std::vector<int> sortedCountries;
    std::vector<Capital> capitals;
    int home = -1, selected = 0, hovered = 0;
    glm::vec2 hoverLonLat{0.0f};

    float yaw = 0.0f, pitch = 0.0f, distance = 3.0f, targetYaw = 0.0f, targetPitch = 0.0f, targetDistance = 3.0f;
    glm::vec2 velocity{0.0f};
    float dragged = 0.0f;
    bool wasDown = false;

    int dayOfYear = 172;
    float utcHours = 12.0f, timeSpeed = 1.0f, cloudOffset = 0.0f;
    float exaggeration = 30.0f, appliedExaggeration = -1.0f, reliefStrength = 1.0f, labelSize = 1.0f;
    bool showClouds = true, showLabels = true;

    Camera camera;
};

int main()
{
    static GlobeApp app;
    return app.Run();
}
