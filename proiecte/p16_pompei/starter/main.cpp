// Proiect 16 - Pompei inainte si dupa eruptie (cod de baza)
//
// Un cartier antic inspirat de Pompei: forumul (pardoseala, statuile, tarabele), templul lui Jupiter la capatul de
// nord, bazilica, arcul, ceasul solar si fantana din sud. Camera zboara liber (F: pe jos, fara coliziuni).
// Lipsesc porticurile de coloane, cartierele cu case, Vezuviul, coliziunile si turul ghidat.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);
constexpr float kLatitude = 40.75f; // Pompei
const glm::vec3 kVesuvius(-700.0f, 0.0f, -2600.0f);
constexpr float kVesuviusHeight = 650.0f, kVesuviusRadius = 1900.0f, kCraterRadius = 160.0f;

// O cladire: modelul (tipul), pozitia, rotatia, dreptunghiul pentru coliziuni, inaltimea zidurilor ruinate.
enum class Kind { House, Shop, Basilica, Temple, Arch };
struct Building {
    Kind kind;
    glm::vec3 pos{0.0f};
    float yaw = 0.0f;
    glm::vec2 half{1.0f};   // jumatatile dimensiunilor (in sistemul cladirii) pentru coliziuni
    float top = 6.0f;       // inaltimea zidurilor
    float ruinHeight = 3.0f; // cat ramane din ziduri azi
    glm::mat4 Model() const { return glm::rotate(glm::translate(glm::mat4(1.0f), pos), yaw, kUp); }
};

// Opririle turului ghidat.
struct Stop {
    glm::vec3 pos;
    glm::vec3 look;
    const char* title;
    const char* text;
};

// Pozitia soarelui (directia spre soare) pentru latitudinea data, ziua anului si ora solara.
glm::vec3 SunDirection(float latitudeDeg, int dayOfYear, float solarHour)
{
    const float decl = glm::radians(23.44f) * std::sin(glm::radians(360.0f / 365.0f * static_cast<float>(284 + dayOfYear)));
    const float lat = glm::radians(latitudeDeg);
    const float h = glm::radians(15.0f * (solarHour - 12.0f));
    const float sinAlt = std::sin(lat) * std::sin(decl) + std::cos(lat) * std::cos(decl) * std::cos(h);
    const float alt = std::asin(glm::clamp(sinAlt, -1.0f, 1.0f));
    float cosAz = (std::sin(decl) - sinAlt * std::sin(lat)) / std::max(1e-4f, std::cos(alt) * std::cos(lat));
    float az = std::acos(glm::clamp(cosAz, -1.0f, 1.0f)); // de la nord, spre est
    if (h > 0.0f) az = glm::two_pi<float>() - az;
    return glm::normalize(glm::vec3(std::cos(alt) * std::sin(az), std::sin(alt), -std::cos(alt) * std::cos(az)));
}

float Hash1(float x) { return glm::fract(std::sin(x * 91.7f) * 43758.55f); }

} // namespace

class PompeiApp : public Application {
public:
    PompeiApp() : Application({.title = "Proiect 16 - Pompei inainte si dupa eruptie "}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(16, 256);
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->AddFontDefault();
        ImFontConfig cfg;
        cfg.SizePixels = 20.0f;
        bigFont = io.Fonts->AddFontDefault(&cfg);

        atlas79 = LoadTexture(Asset("pompei79.png"));
        atlasAzi = LoadTexture(Asset("pompei_azi.png"));
        paving = LoadTexture(Asset("pavaj.png"));
        travertine = LoadTexture(Asset("travertin.png"));
        clothTexture = LoadTexture(Asset("panza.png"));
        dialTexture = LoadTexture(Asset("cadran.png"));
        auto mesh = [&](const char* name) { return std::make_unique<Mesh>(LoadObj(Asset(name))); };
        columnMesh = mesh("coloana.obj");
        fallenMesh = mesh("coloana_cazuta.obj");
        templeMesh = mesh("templu.obj");
        templeRoof = mesh("templu_acoperis.obj");
        houseMesh = mesh("casa.obj");
        houseRoof = mesh("casa_acoperis.obj");
        shopMesh = mesh("taberna.obj");
        shopRoof = mesh("taberna_acoperis.obj");
        basilicaMesh = mesh("bazilica.obj");
        basilicaRoof = mesh("bazilica_acoperis.obj");
        archMesh = mesh("arc.obj");
        fountainMesh = mesh("fantana.obj");
        stallMesh = mesh("taraba.obj");
        dialMesh = mesh("cadran.obj");
        gnomonMesh = mesh("gnomon.obj");
        statueMesh = mesh("statuie.obj");
        amphoraMesh = mesh("amfora.obj");
        boxMesh.emplace(geometry::Box(1.0f, 1.0f, 1.0f));
        dialFace.emplace(geometry::Grid(1.3f, 1.3f, 1, 1));
        columnInstances.Attach(*columnMesh);
        fallenInstances.Attach(*fallenMesh);
        amphoraInstances.Attach(*amphoraMesh);

        BuildGround();
        BuildForum();
        BuildColonnades();
        BuildTown();
        BuildVesuvius();
        BuildCloth();
        BuildTour();

        camera.nearPlane = 0.2f;
        camera.farPlane = 6000.0f;
        rig.mode = CameraRig::Mode::Free;
        rig.controller.moveSpeed = 25.0f;
        ResetView();
        glEnable(GL_DEPTH_TEST);

        // Sunetul: multimea din forum (3D), fantanile (3D), pasarile si cicadele, vantul, pasii; eruptia: bubuitul
        // (in bucla) si exploziile; clopotul la opririle turului.
        audio.Init();
        sounds.crowd = audio.Load(Asset("sunete/multime.wav"));
        sounds.birds = audio.Load(Asset("sunete/pasari.wav"));
        sounds.cicadas = audio.Load(Asset("sunete/cicade.wav"));
        sounds.wind = audio.Load(Asset("sunete/vant.wav"));
        sounds.step = audio.Load(Asset("sunete/pasi.wav"));
        sounds.fountain = audio.Load(Asset("sunete/fantana.wav"));
        sounds.rumble = audio.Load(Asset("sunete/bubuit.wav"));
        sounds.blast = audio.Load(Asset("sunete/explozie.wav"));
        sounds.bell = audio.Load(Asset("sunete/clopot.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        voices.crowd = audio.Play3D(sounds.crowd, {0.0f, 1.5f, 0.0f}, 0.8f, 1.0f, true, 25.0f);
        voices.birds = audio.Play(sounds.birds, 0.3f, 1.0f, true);
        voices.cicadas = audio.Play(sounds.cicadas, 0.15f, 1.0f, true);
        voices.wind = audio.Play(sounds.wind, 0.1f, 1.0f, true);
        voices.rumble = audio.Play(sounds.rumble, 0.0f, 0.7f, true);
        for (const auto& f : fountains) fountainVoices.push_back(audio.Play3D(sounds.fountain, f + glm::vec3(0.0f, 0.8f, 0.0f), 0.6f, 1.0f, true, 4.0f));
    }

    void ResetView()
    {
        walkPos = {0.0f, 0.0f, 60.0f};
        camera.SetPosition(walkPos + glm::vec3(0.0f, kEye, 0.0f));
        camera.LookAt({0.0f, 6.0f, -80.0f}); // spre templu si Vezuviu
    }

    // ---------------------------------------------------------------------------------------------
    // Lumea

    void BuildGround()
    {
        terrain = Heightfield::FromNoise(241, 241, 12.0f, 9.0f, 0.004f, 4, 16);
        terrain.Flatten({0.0f, 0.0f}, {210.0f, 180.0f}, 0.0f, 120.0f);
        terrain.UpdateRange();
        groundData = terrain.BuildMesh(1);
        std::uint32_t r = 16;
        for (auto& v : groundData.vertices) {
            const float n = 0.9f + 0.2f * Random01(r);
            const bool field = std::fmod(std::abs(v.position.x * 0.013f + v.position.z * 0.007f), 1.0f) > 0.5f;
            v.color = glm::vec4((field ? glm::vec3(0.55f, 0.6f, 0.32f) : glm::vec3(0.45f, 0.56f, 0.28f)) * n, 1.0f);
            groundBase.push_back(v.color);
        }
        groundMesh.emplace(groundData);
        // pavajul orasului si dalele forumului (quad-uri peste teren)
        MeshData town = geometry::Grid(420.0f, 360.0f, 1, 1);
        townFloor.emplace(town);
        MeshData forum = geometry::Grid(40.0f, 150.0f, 1, 1);
        forumFloor.emplace(forum);
    }

    void BuildForum()
    {
        buildings.clear();
        // templul lui Jupiter la nord (fata spre sud), bazilica la sud-vest, arcul langa templu
        buildings.push_back({Kind::Temple, {0.0f, 0.0f, -86.0f}, 0.0f, {8.5f, 14.0f}, 13.5f, 4.0f});
        buildings.push_back({Kind::Basilica, {-48.0f, 0.0f, 48.0f}, 0.0f, {12.0f, 25.0f}, 10.0f, 3.5f});
        buildings.push_back({Kind::Arch, {15.0f, 0.0f, -74.0f}, 0.0f, {4.2f, 1.5f}, 12.0f, 9.0f});
        statues = {{-12.0f, 0.0f, -40.0f}, {12.0f, 0.0f, -40.0f}, {-12.0f, 0.0f, 10.0f}, {12.0f, 0.0f, 10.0f}, {0.0f, 0.0f, 40.0f}};
        dialPos = {-8.0f, 0.0f, -58.0f};
        // tarabele din forum
        stalls = {{-8.0f, 0.0f, -15.0f}, {-3.5f, 0.0f, -15.0f}, {3.5f, 0.0f, -15.0f}, {8.0f, 0.0f, -15.0f}, {-8.0f, 0.0f, 25.0f}, {8.0f, 0.0f, 25.0f}};
        std::vector<glm::mat4> amph;
        std::uint32_t r = 5;
        for (const auto& s : stalls) {
            for (int k = 0; k < 3; ++k) amph.push_back(glm::translate(glm::mat4(1.0f), s + glm::vec3(-1.2f + k * 0.5f + Random01(r) * 0.1f, 0.0f, -1.3f)));
        }
        amphoraInstances.Set(amph);
    }

    // Cerinta 1: porticurile forumului si ale templului (coloane instantiate).
    void BuildColonnades()
    {
        columns.clear();
        // TODO (cerinta 1): pozitiile coloanelor (columns): pe laturile lungi ale forumului (x = -20 si x = 20,
        // z de la -68 la 72, la 3.6 m), pe latura de sud (z = 74) si porticul templului (doua randuri de cate 6,
        // pe podium, la y = 3, in fata cellei). Apoi UpdateColumns() le pune in columnInstances (o singura
        // desenare instantiata). Acoperisurile porticurilor (porticoRoofs) si zidurile din spate (porticoWalls):
        // cutii scalate (boxMesh), la 3 m in spatele coloanelor.
        columnBroken.assign(columns.size(), 1.0f);
        UpdateColumns();
    }

    void UpdateColumns()
    {
        const float k = glm::smoothstep(0.35f, 0.85f, ruin);
        std::vector<glm::mat4> m;
        for (std::size_t i = 0; i < columns.size(); ++i) {
            const float h = glm::mix(1.0f, columnBroken[i], k);
            if (h < 0.02f) continue;
            m.push_back(glm::scale(glm::translate(glm::mat4(1.0f), columns[i]), {1.0f, h, 1.0f}));
        }
        columnInstances.Set(m);
    }

    // Cerinta 2: insulele (cvartalele) cu case si pravalii, fantanile la intersectii.
    void BuildTown()
    {
        fountains.clear();
        // TODO (cerinta 2): o grila de cvartale (de exemplu 30 x 40 m, cu strazi de 7 m) la est si la vest de forum,
        // ocolind bazilica. In fiecare cvartal, loturi cu o casa cu atrium (Kind::House, 12 x 16 m) sau doua
        // pravalii (Kind::Shop, 10 x 8 m), cu usa spre strada (yaw), cu variatie aleatoare (Random01). Pentru
        // fiecare cladire: half (pentru coliziuni), top si ruinHeight. Fantani la cateva intersectii.
        fountains.push_back({0.0f, 0.0f, 85.0f});
    }

    // Cerinta 3: Vezuviul in fundal.
    void BuildVesuvius()
    {
        // TODO (cerinta 3): un mesh polar in jurul lui kVesuvius: inele (raza pana la kVesuviusRadius) x segmente;
        // inaltimea scade de la kVesuviusHeight spre margine (de exemplu (1 - r / R)^1.5), cu ravene (sinusuri
        // dupa unghi) si craterul (o adancitura sub kCraterRadius). Normalele din panta, culoarea varfurilor dupa
        // inaltime (vii jos, tuf si cenusa sus), indicii pe triunghiuri; apoi vesuvius.emplace(...).
    }

    // Extindere: panzele tarabelor (grila de varfuri, animata in fiecare cadru).
    void BuildCloth()
    {
        clothData = {};
        for (int j = 0; j <= kClothZ; ++j) {
            for (int i = 0; i <= kClothX; ++i) {
                Vertex v;
                v.position = {-1.8f + 3.6f * i / kClothX, 2.5f, -1.3f + 2.6f * j / kClothZ};
                v.normal = kUp;
                v.texCoords = {static_cast<float>(i) / kClothX, static_cast<float>(j) / kClothZ};
                clothData.vertices.push_back(v);
            }
        }
        for (int j = 0; j < kClothZ; ++j) {
            for (int i = 0; i < kClothX; ++i) {
                const std::uint32_t a = static_cast<std::uint32_t>(j * (kClothX + 1) + i), b = a + kClothX + 1;
                clothData.indices.insert(clothData.indices.end(), {a, b, a + 1, a + 1, b, b + 1});
            }
        }
        clothMesh.emplace(clothData);
    }

    void UpdateCloth(float t)
    {
        // marginile din fata si din spate sunt prinse de stalpi; mijlocul se umfla si faluri trec pe panza
        for (int j = 0; j <= kClothZ; ++j) {
            for (int i = 0; i <= kClothX; ++i) {
                Vertex& v = clothData.vertices[static_cast<std::size_t>(j * (kClothX + 1) + i)];
                const float u = static_cast<float>(i) / kClothX, w = static_cast<float>(j) / kClothZ;
                const float free = std::sin(w * glm::pi<float>()) * (0.6f + 0.4f * std::sin(u * glm::pi<float>()));
                const float wave = std::sin(u * 7.0f - t * 3.1f * windSpeed + w * 2.0f) * 0.5f + std::sin(u * 13.0f - t * 5.3f + w * 5.0f) * 0.2f;
                v.position.y = 2.75f - 0.55f * w - 0.12f * free + wave * 0.12f * free * windSpeed; // inclinata spre fata
                v.position.z = -1.3f + 2.6f * w + 0.05f * wave * free;
            }
        }
        for (int j = 0; j <= kClothZ; ++j) { // normalele din diferente finite
            for (int i = 0; i <= kClothX; ++i) {
                auto P = [&](int a, int b) { return clothData.vertices[static_cast<std::size_t>(std::clamp(b, 0, kClothZ) * (kClothX + 1) + std::clamp(a, 0, kClothX))].position; };
                const glm::vec3 dx = P(i + 1, j) - P(i - 1, j), dz = P(i, j + 1) - P(i, j - 1);
                clothData.vertices[static_cast<std::size_t>(j * (kClothX + 1) + i)].normal = glm::normalize(glm::cross(dz, dx));
            }
        }
        clothMesh->UpdateVertices(clothData.vertices);
    }

    // Cerinta 4: turul ghidat (traseu prin punctele de interes, cu opriri si explicatii).
    void BuildTour()
    {
        stops = {
            {{0.0f, 1.7f, 66.0f}, {0.0f, 6.0f, -80.0f}, "Forumul",
             "Centrul vietii publice: piata, tribunale, temple si cladiri oficiale. Forumul din Pompei are aproximativ 140 x 38 m si era inconjurat de porticuri cu coloane."},
            {{0.0f, 1.7f, -45.0f}, {0.0f, 9.0f, -90.0f}, "Templul lui Jupiter",
             "Capitoliul orasului, pe un podium inalt la capatul de nord al forumului. In spatele lui se vede Vezuviul: pentru locuitori era doar un munte verde, cu vii."},
            {{-8.0f, 1.7f, -54.5f}, {-8.0f, 0.5f, -58.0f}, "Ceasul solar",
             "Umbra gnomonului arata ora. Cadranul nostru are ore egale (moderne); romanii imparteau ziua, de la rasarit la apus, in 12 ore, mai lungi vara."},
            {{-28.0f, 1.7f, 48.0f}, {-48.0f, 4.0f, 48.0f}, "Bazilica",
             "Tribunal si loc de afaceri, una dintre cele mai vechi bazilici romane cunoscute (sec. II i.Hr.)."},
            {{60.0f, 1.7f, 23.5f}, {75.0f, 2.0f, 30.0f}, "Strada si pravaliile",
             "Strazile erau pavate cu bazalt, cu trotuare inalte si pietre de trecere. Tabernele aveau tejghele de zidarie deschise spre strada."},
            {{73.0f, 1.7f, 47.0f}, {73.0f, 2.0f, 60.0f}, "Fantana publica",
             "Apa venea printr-un apeduct si ajungea la fantani de strada, astfel incat nimeni nu locuia la mai mult de 50 m de una."},
            {{0.0f, 1.7f, 80.0f}, {-700.0f, 300.0f, -2600.0f}, "Vezuviul",
             "In anul 79 d.Hr. eruptia a acoperit orasul cu cenusa si lapilli. Pliniu cel Tanar o descrie; data traditionala este 24 august, dar descoperiri recente sugereaza toamna."},
        };
        std::vector<glm::vec3> pts;
        for (const auto& s : stops) pts.push_back(s.pos);
        tourPath = Spline(pts, false);
        stopDistances.clear();
        // distanta pe traseu pana la fiecare oprire (cautare pe esantioane)
        for (const auto& s : stops) {
            float best = 0.0f, bd = 1e9f;
            for (float d = 0.0f; d <= tourPath.Length(); d += 0.5f) {
                const float e = glm::distance(tourPath.PositionAt(d), s.pos);
                if (e < bd) bd = e, best = d;
            }
            stopDistances.push_back(best);
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 4: mersul pe jos, cu coliziuni

    // Cerinta 4: coliziunile la mersul pe jos.
    bool Blocked(glm::vec2 p) const
    {
        (void)p;
        // TODO (cerinta 4): punctul p (x, z) e blocat de zidurile cladirilor (in sistemul cladirii: inversa
        // b.Model(); in interior se poate intra doar pe usa), de podiumul templului, de stalpii arcului, de
        // coloane (cerc de 0.7 m), de zidurile porticurilor si de ceasul solar.
        return false;
    }

    void UpdateWalk(const Input& in, float dt)
    {
        if (in.IsMouseDown(GLFW_MOUSE_BUTTON_RIGHT) && !in.GuiWantsMouse()) {
            const glm::vec2 d = in.MouseDelta();
            camera.Rotate(d.x * 0.15f, -d.y * 0.15f);
        }
        glm::vec3 f = camera.Forward();
        f.y = 0.0f;
        f = glm::length(f) > 0.01f ? glm::normalize(f) : glm::vec3(0, 0, -1);
        const glm::vec3 side = glm::normalize(glm::cross(f, kUp));
        glm::vec3 move(0.0f);
        if (!in.GuiWantsKeyboard()) {
            if (in.IsKeyDown(GLFW_KEY_W)) move += f;
            if (in.IsKeyDown(GLFW_KEY_S)) move -= f;
            if (in.IsKeyDown(GLFW_KEY_D)) move += side;
            if (in.IsKeyDown(GLFW_KEY_A)) move -= side;
        }
        const float speed = in.IsKeyDown(GLFW_KEY_LEFT_SHIFT) ? 7.0f : 3.0f;
        if (glm::length(move) > 0.01f) {
            const glm::vec3 step = glm::normalize(move) * speed * dt;
            const glm::vec2 p(walkPos.x, walkPos.z);
            if (!Blocked(p + glm::vec2(step.x, step.z))) walkPos += step;
            else if (!Blocked(p + glm::vec2(step.x, 0.0f))) walkPos.x += step.x; // alunecare pe zid
            else if (!Blocked(p + glm::vec2(0.0f, step.z))) walkPos.z += step.z;
            stepTimer -= dt * speed / 3.0f;
            if (stepTimer <= 0.0f) stepTimer = 0.55f, audio.Play(sounds.step, 0.2f, 0.9f + 0.2f * Random01(rng));
            bob += dt * speed * 2.2f;
        }
        walkPos.y = std::max(0.0f, terrain.HeightAt(walkPos.x, walkPos.z));
        camera.SetPosition(walkPos + glm::vec3(0.0f, kEye + std::sin(bob) * 0.03f, 0.0f));
    }

    // Cerinta 4: turul ghidat.
    void UpdateTour(float dt)
    {
        (void)dt;
        // TODO (cerinta 4): camera merge pe tourPath (tourDistance creste cu ~3 m/s); la fiecare oprire
        // (stopDistances) se opreste cateva secunde (stopTimer), priveste spre stops[i].look (cu tranzitie lina:
        // tourLook) si afiseaza explicatia (vedeti OnGui); clopotul (sounds.bell) la sosire; Spatiu trece mai
        // departe. La sfarsitul traseului touring = false.
        touring = false;
    }

    void StartTour()
    {
        touring = true;
        tourDistance = 0.0f;
        currentStop = -1;
        stopTimer = 0.0f;
        tourLook = stops[0].look;
        mode = Mode::Walk;
    }

    // ---------------------------------------------------------------------------------------------
    // Extindere: eruptia

    void UpdateEruption(float dt)
    {
        (void)dt; // extindere: eruptia (coloana pliniana, cenusa, lapilli, piroclaste, cerul intunecat, cenusa depusa)
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_G)) touring ? (void)(touring = false) : StartTour();
            if (in.WasKeyPressed(GLFW_KEY_F)) mode = mode == Mode::Walk ? Mode::Fly : Mode::Walk, touring = false;
            if (in.WasKeyPressed(GLFW_KEY_H)) ResetView(), touring = false;
            if (in.WasKeyPressed(GLFW_KEY_SPACE) && touring) stopTimer = 0.0f; // urmatoarea oprire
            if (in.WasKeyPressed(GLFW_KEY_J)) GoToSundial();
        }
        if (ruinTarget >= 0.0f) {
            ruin += glm::clamp(ruinTarget - ruin, -dt * 0.25f, dt * 0.25f);
            if (ruin == ruinTarget) ruinTarget = -1.0f;
        }
        if (touring) UpdateTour(dt);
        else if (mode == Mode::Walk) UpdateWalk(in, dt);
        else rig.Update(in, dt, glm::mat4(1.0f)), walkPos = glm::vec3(camera.Position().x, 0.0f, camera.Position().z);
        camera.SetPosition(camera.Position() + shake);
        audio.SetListener(camera);
        hour += dt * timeSpeed / 60.0f;
        if (hour >= 24.0f) hour -= 24.0f, dayOfYear = dayOfYear % 365 + 1;
        UpdateEruption(dt);
        UpdateColumns();
        // extindere: panzele tarabelor in vant (UpdateCloth)
        // sunetul: viata orasului doar in anul 79 si ziua; vantul se aude mai tare peste ruine
        const float alive = (1.0f - ruin) * (1.0f - eruptLevel);
        const float day = glm::smoothstep(-0.05f, 0.15f, SunDir().y);
        audio.SetVolume(voices.crowd, 0.8f * alive * day);
        for (int v : fountainVoices) audio.SetVolume(v, 0.6f * (1.0f - ruin));
        audio.SetVolume(voices.birds, 0.3f * day * (1.0f - eruptLevel));
        audio.SetVolume(voices.cicadas, 0.15f * day * (1.0f - eruptLevel));
        audio.SetVolume(voices.wind, 0.08f + 0.2f * ruin + 0.3f * eruptLevel);
    }

    void GoToSundial()
    {
        touring = false;
        mode = Mode::Walk;
        walkPos = dialPos + glm::vec3(0.0f, 0.0f, 2.2f);
        camera.SetPosition(walkPos + glm::vec3(0.0f, kEye, 0.0f));
        camera.LookAt(dialPos + glm::vec3(0.0f, 1.0f, -0.3f));
    }

    void ToggleEruption()
    {
        erupting = !erupting;
        if (erupting) eruptTime = 0.0f, blasted = false;
        audio.Play(sounds.click, 0.4f);
    }

    glm::vec3 SunDir() const { return DayNight(hour).sunDirection; } // extindere: pozitia astronomica (latitudine, data, ora)

    Environment CurrentEnvironment() const
    {
        Environment env = DayNight(hour);
        env.fogDensity = 0.00028f;
        return env;
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea: fiecare obiect cu atlasul din anul 79, apoi (daca ruin > 0) a doua oara cu atlasul de azi,
    // transparent cu alpha = ruin: amestecul celor doua texturi.

    // Extindere: amestecul texturilor 79 / azi (a doua desenare, transparenta, cu atlasul de azi).
    void DrawBlend(const Mesh& m, const glm::mat4& model, bool shadowPass, float alpha = 1.0f)
    {
        if (!shadowPass) lit.Draw(m, model, Material{.color = glm::vec4(1.0f, 1.0f, 1.0f, alpha), .texture = &atlas79, .specular = 0.1f});
    }
    void DrawBlendInstanced(const Mesh& m, const InstanceBuffer& ib, bool shadowPass)
    {
        if (ib.Count() > 0 && !shadowPass) lit.DrawInstanced(m, ib, Material{.texture = &atlas79, .specular = 0.15f});
    }

    void DrawScene(bool shadowPass)
    {
        const float ruinWalls = glm::smoothstep(0.3f, 0.9f, ruin);
        const float roofAlpha = 1.0f - glm::smoothstep(0.05f, 0.45f, ruin);
        if (!shadowPass) {
            lit.Draw(*groundMesh, glm::mat4(1.0f), Material{.texture = &travertine, .uvScale = glm::vec2(400.0f), .specular = 0.02f, .vertexColor = true});
            const glm::vec4 dust = glm::mix(glm::vec4(1.0f), glm::vec4(0.75f, 0.72f, 0.66f, 1.0f), ruin);
            const glm::vec4 ashTint = glm::mix(glm::vec4(1.0f), glm::vec4(0.45f, 0.44f, 0.43f, 1.0f), ashCover);
            lit.Draw(*townFloor, glm::translate(glm::mat4(1.0f), {0.0f, 0.02f, 0.0f}), Material{.color = dust * ashTint, .texture = &paving, .uvScale = glm::vec2(70.0f, 60.0f), .specular = 0.15f});
            lit.Draw(*forumFloor, glm::translate(glm::mat4(1.0f), {0.0f, 0.05f, 0.0f}), Material{.color = dust * ashTint, .texture = &travertine, .uvScale = glm::vec2(5.0f, 19.0f), .specular = 0.1f});
            if (vesuvius) lit.Draw(*vesuvius, glm::mat4(1.0f), Material{.texture = &travertine, .specular = 0.0f, .vertexColor = true});
        }
        // cladirile: zidurile se surpa (plan de taiere la inaltimea ramasa), acoperisurile dispar
        for (const auto& b : buildings) {
            const glm::mat4 m = b.Model();
            const float cut = glm::mix(b.top + 6.0f, b.ruinHeight, ruinWalls);
            if (!shadowPass) {
                frame->SetClipPlane(ruinWalls > 0.0f ? glm::vec4(0.0f, -1.0f, 0.0f, cut) : glm::vec4(0.0f));
                frame->Upload();
            }
            const Mesh* body = b.kind == Kind::House ? houseMesh.get() : b.kind == Kind::Shop ? shopMesh.get() : b.kind == Kind::Basilica ? basilicaMesh.get() : b.kind == Kind::Temple ? templeMesh.get() : archMesh.get();
            const Mesh* roofMesh = b.kind == Kind::House ? houseRoof.get() : b.kind == Kind::Shop ? shopRoof.get() : b.kind == Kind::Basilica ? basilicaRoof.get() : b.kind == Kind::Temple ? templeRoof.get() : nullptr;
            DrawBlend(*body, m, shadowPass);
            if (roofMesh && roofAlpha > 0.01f && !(shadowPass && roofAlpha < 0.5f)) DrawBlend(*roofMesh, m, shadowPass, roofAlpha);
        }
        if (!shadowPass) {
            frame->SetClipPlane(glm::vec4(0.0f));
            frame->Upload();
        }
        // porticurile
        DrawBlendInstanced(*columnMesh, columnInstances, shadowPass);
        if (ruin > 0.5f) DrawBlendInstanced(*fallenMesh, fallenInstances, shadowPass);
        if (roofAlpha > 0.01f) {
            for (const auto& r : porticoRoofs) {
                if (!shadowPass) lit.Draw(*boxMesh, r, Material{.color = glm::vec4(0.62f, 0.32f, 0.2f, roofAlpha)});
            }
        }
        for (const auto& w : porticoWalls) {
            const glm::mat4 m = glm::scale(w, {1.0f, glm::mix(1.0f, 0.45f, ruinWalls), 1.0f}) * glm::translate(glm::mat4(1.0f), {0.0f, -0.5f * (1.0f - glm::mix(1.0f, 0.45f, ruinWalls)) / glm::mix(1.0f, 0.45f, ruinWalls), 0.0f});
            if (!shadowPass) lit.Draw(*boxMesh, m, Material{.color = glm::mix(glm::vec4(0.62f, 0.18f, 0.14f, 1.0f), glm::vec4(0.6f, 0.45f, 0.38f, 1.0f), ruin)});
        }
        for (const auto& s : statues) DrawBlend(*statueMesh, glm::translate(glm::mat4(1.0f), s), shadowPass);
        for (const auto& f : fountains) DrawBlend(*fountainMesh, glm::translate(glm::mat4(1.0f), f), shadowPass);
        // ceasul solar: soclul, cadranul (textura cu liniile orelor) si gnomonul (umbra lui arata ora)
        DrawBlend(*dialMesh, glm::translate(glm::mat4(1.0f), dialPos), shadowPass);
        if (!shadowPass) {
            lit.Draw(*dialFace, glm::translate(glm::mat4(1.0f), dialPos + glm::vec3(0.0f, 1.105f, 0.0f)), Material{.texture = &dialTexture, .specular = 0.1f});
            lit.Draw(*gnomonMesh, glm::translate(glm::mat4(1.0f), dialPos + glm::vec3(0.0f, 1.1f, 0.25f)), Material{.texture = &atlas79, .shininess = 64.0f, .specular = 0.6f});
        }
        // tarabele cu panze (doar in anul 79: dispar treptat)
        const float market = 1.0f - glm::smoothstep(0.0f, 0.3f, ruin);
        if (market > 0.01f) {
            for (const auto& s : stalls) {
                if (!shadowPass) {
                    lit.Draw(*stallMesh, glm::translate(glm::mat4(1.0f), s), Material{.color = glm::vec4(1, 1, 1, market), .texture = &atlas79});
                    lit.Draw(*clothMesh, glm::translate(glm::mat4(1.0f), s), Material{.color = glm::vec4(1, 1, 1, market), .texture = &clothTexture, .specular = 0.05f});
                }
            }
            if (!shadowPass) lit.DrawInstanced(*amphoraMesh, amphoraInstances, Material{.color = glm::vec4(1, 1, 1, market), .texture = &atlas79});
        }
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = CurrentEnvironment();
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        LightSet lights;
        if (eruptLevel > 0.05f) lights.points.push_back({kVesuvius + glm::vec3(0.0f, kVesuviusHeight + 50.0f, 0.0f), 2500.0f, {1.0f, 0.4f, 0.1f}, 3.0f * eruptLevel});
        frame->SetLights(lights);
        frame->SetClipPlane(glm::vec4(0.0f));
        // TODO (cerintele comune): umbrele (shadow mapping din soare): DrawScene(true) deseneaza in harta de
        // adancime; apoi frame->SetShadow(true, lightMatrix).
        frame->Upload();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawScene(false);
        sky.Draw(env, t, glm::mix(0.3f, 1.0f, glm::smoothstep(0.3f, 0.8f, eruptLevel)));
    }

    // ---------------------------------------------------------------------------------------------

    void OnGui() override
    {
        const char* months[] = {"ian", "feb", "mar", "apr", "mai", "iun", "iul", "aug", "sep", "oct", "noi", "dec"};
        const int mdays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        int m = 0, d = dayOfYear;
        while (m < 11 && d > mdays[m]) d -= mdays[m], ++m;
        char line[200];
        std::snprintf(line, sizeof line, "%d %s, ora solara %02d:%02d   %s   %s", d, months[m], static_cast<int>(hour), static_cast<int>(std::fmod(hour, 1.0f) * 60.0f),
                      ruin < 0.5f ? "anul 79" : "azi", touring ? "tur ghidat (Spatiu: mai departe)" : mode == Mode::Walk ? "pe jos" : "zbor liber");
        Hud("Proiect 16 - Pompei inainte si dupa eruptie", {"WASD + click dreapta: mers / privire   F: pe jos / zbor   G: tur ghidat   J: ceasul solar   H: inapoi", line});

        if (touring && currentStop >= 0 && stopTimer > 0.0f) { // explicatia opririi curente
            const Stop& s = stops[static_cast<std::size_t>(currentStop)];
            const float W = static_cast<float>(Width());
            ImGui::SetNextWindowPos(ImVec2(W * 0.5f, static_cast<float>(Height()) - 30.0f), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
            ImGui::SetNextWindowSize(ImVec2(std::min(640.0f, W - 40.0f), 0.0f));
            ImGui::SetNextWindowBgAlpha(0.75f);
            ImGui::Begin("##oprire", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoInputs);
            ImGui::PushFont(bigFont);
            ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.5f, 1.0f), "%d / %d  %s", currentStop + 1, static_cast<int>(stops.size()), s.title);
            ImGui::PopFont();
            ImGui::TextWrapped("%s", s.text);
            ImGui::End();
        }

        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 330.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Pompei");
        audio.Gui();
        ImGui::SeparatorText("Soarele si ceasul solar");
        ImGui::SliderInt("ziua anului", &dayOfYear, 1, 365);
        ImGui::SliderFloat("ora solara", &hour, 0.0f, 23.99f, "%.2f");
        ImGui::SliderFloat("viteza timpului", &timeSpeed, 0.0f, 120.0f, "%.0f min/s");
        const glm::vec3 sun = SunDir();
        ImGui::Text("soarele: inaltimea %.1f, azimutul %.1f grade", glm::degrees(std::asin(sun.y)), glm::degrees(std::atan2(sun.x, -sun.z)) < 0 ? glm::degrees(std::atan2(sun.x, -sun.z)) + 360.0f : glm::degrees(std::atan2(sun.x, -sun.z)));
        if (ImGui::Button("La ceasul solar (J)")) GoToSundial();
        ImGui::SameLine();
        if (ImGui::Button("24 august, 13:00")) dayOfYear = 236, hour = 13.0f;
        ImGui::SeparatorText("Tur");
        if (ImGui::Button(touring ? "Opreste turul" : "Turul ghidat (G)")) touring ? (void)(touring = false) : StartTour();
        ImGui::SameLine();
        if (ImGui::Button(mode == Mode::Walk ? "Zbor liber (F)" : "Pe jos (F)")) mode = mode == Mode::Walk ? Mode::Fly : Mode::Walk, touring = false;
        ImGui::Text("%d cladiri, %d coloane, %.0f FPS", static_cast<int>(buildings.size()), columnInstances.Count(), ImGui::GetIO().Framerate);
        ImGui::End();
    }

    enum class Mode { Walk, Fly };
    static constexpr float kEye = 1.7f;
    static constexpr int kClothX = 14, kClothZ = 10;

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    ImFont* bigFont = nullptr;
    struct { int crowd = -1, birds = -1, cicadas = -1, wind = -1, step = -1, fountain = -1, rumble = -1, blast = -1, bell = -1, click = -1; } sounds;
    struct { int crowd = -1, birds = -1, cicadas = -1, wind = -1, rumble = -1; } voices;
    std::vector<int> fountainVoices;

    gl::Texture2D atlas79, atlasAzi, paving, travertine, clothTexture, dialTexture;
    std::unique_ptr<Mesh> columnMesh, fallenMesh, templeMesh, templeRoof, houseMesh, houseRoof, shopMesh, shopRoof, basilicaMesh, basilicaRoof, archMesh, fountainMesh, stallMesh, dialMesh, gnomonMesh, statueMesh, amphoraMesh;
    std::optional<Mesh> groundMesh, townFloor, forumFloor, vesuvius, boxMesh, dialFace, clothMesh;
    InstanceBuffer columnInstances, fallenInstances, amphoraInstances;

    Heightfield terrain;
    MeshData groundData, clothData;
    std::vector<glm::vec4> groundBase;
    std::vector<Building> buildings;
    std::vector<glm::vec3> columns, statues, fountains, stalls;
    std::vector<float> columnBroken;
    std::vector<glm::mat4> porticoRoofs, porticoWalls;
    glm::vec3 dialPos{0.0f};

    std::vector<Stop> stops;
    Spline tourPath;
    std::vector<float> stopDistances;
    bool touring = false;
    float tourDistance = 0.0f, stopTimer = 0.0f;
    int currentStop = -1;
    glm::vec3 tourLook{0.0f};

    Mode mode = Mode::Fly;
    glm::vec3 walkPos{0.0f}, shake{0.0f};
    float stepTimer = 0.0f, bob = 0.0f;
    float ruin = 0.0f, ruinTarget = -1.0f, hour = 10.5f, timeSpeed = 2.0f, windSpeed = 1.0f;
    int dayOfYear = 236; // 24 august
    bool erupting = false, blasted = false;
    float eruptTime = 0.0f, eruptLevel = 0.0f, ashCover = 0.0f, appliedAsh = -1.0f, appliedRuin = -1.0f;
    std::uint32_t rng = 79;

    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static PompeiApp app;
    return app.Run();
}
