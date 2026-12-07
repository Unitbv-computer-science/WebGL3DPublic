// Proiect 28 - Depozit inteligent (cod de baza)
//
// Depozitul e gata: grila de 36 x 26 celule (1.5 m) cu 260 de rafturi pe 3 niveluri, 2 statii de primire
// (benzile aduc cutiile), 2 statii de expediere, 4 statii de incarcare, peretii si lampile. Inventarul are
// ~200 de produse (id, nume, cantitate, locatie), iar comenzile de primire si expediere se genereaza
// automat. Robotii primesc comenzile (cea mai veche, la primul robot liber) si le executa pas cu pas,
// dar merg in linie dreapta prin rafturi si unii prin altii, iar cutiile sar direct pe furca.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <queue>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);
constexpr int kW = 36, kH = 26;           // celule
constexpr float kCell = 1.5f;
constexpr float kSpeed = 2.2f;             // m/s
constexpr float kTurnRate = 6.0f;          // rad/s
constexpr float kLiftSpeed = 1.2f;         // m/s
constexpr float kForkLow = 0.45f;          // furca coborata (pe robot)
constexpr float kConveyorTop = 0.8f;
constexpr int kMaxRobots = 20;
constexpr float kStep = 0.05f;             // pasul simularii (s)
const std::array<float, 3> kShelfTop = {0.125f, 1.175f, 2.225f}; // fata de sus a politelor

enum class Cell : std::uint8_t { Floor, Rack, Wall, Receive, Ship, Charger };

glm::vec3 CellCenter(int c)
{
    const int x = c % kW, y = c / kW;
    return {(static_cast<float>(x) - kW * 0.5f + 0.5f) * kCell, 0.0f, (static_cast<float>(y) - kH * 0.5f + 0.5f) * kCell};
}
int CellAt(int x, int y) { return y * kW + x; }
int Manhattan(int a, int b) { return std::abs(a % kW - b % kW) + std::abs(a / kW - b / kW); }

glm::mat4 Basis(const glm::vec3& x, const glm::vec3& y, const glm::vec3& z, const glm::vec3& p)
{
    return glm::mat4(glm::vec4(x, 0.0f), glm::vec4(y, 0.0f), glm::vec4(z, 0.0f), glm::vec4(p, 1.0f));
}

float YawTowards(glm::vec3 d) { return std::atan2(-d.x, -d.z); } // modelele privesc spre -Z

float AngleDiff(float a, float b)
{
    const float d = a - b;
    return std::atan2(std::sin(d), std::cos(d));
}

const char* kNames[] = {"Surub", "Piulita", "Bec LED", "Cablu", "Baterie", "Senzor", "Motor", "Placa", "Filtru", "Ventilator", "Rulment", "Releu", "Siguranta", "Conector", "Garnitura", "Arc"};

enum class Where { Shelf, Robot, Incoming, Leaving };

struct Product {
    int id = 0;
    std::string name;
    int qty = 0;
    int cell = -1, level = 0;   // locatia pe raft (rezervata si cand cutia e pe drum)
    Where where = Where::Shelf;
    glm::vec3 pos{0.0f};        // pozitia cutiei (pentru desenare)
    glm::vec4 color{1.0f};
    int station = -1;           // banda (primire / expediere)
    float leaveT = 0.0f;
    bool busy = false;          // are o comanda de expediere in lucru
};

enum class OrderType { Receive, Ship };

struct Order {
    int id;
    OrderType type;
    int product;     // id-ul produsului
    int qty;
    float created;
    float started = -1.0f, done = -1.0f;
    int robot = -1;
    int strategy = 0;
};

// Pasii unei sarcini: robotul ii executa in ordine.
enum class StepKind { Goto, LoadRack, UnloadRack, LoadConveyor, UnloadConveyor, Pick, Complete, Charge };
struct Step {
    StepKind kind;
    int cell = -1;     // celula tinta (Goto) sau celula raftului / statiei
    int level = 0;
};

enum class RobotState { Idle, Working, Charging };

struct Robot {
    int id = 0;
    int cell = 0, next = -1;   // celula curenta si cea in care intra (rezervata)
    float t = 0.0f;            // progresul trecerii cell -> next
    glm::vec3 pos{0.0f};
    float yaw = 0.0f;
    float fork = kForkLow;
    std::vector<int> path;
    std::size_t pathIdx = 0;
    std::deque<Step> steps;
    int phase = 0;             // fazele unei operatii la raft / banda
    float phaseT = 0.0f;
    int order = -1;            // indicele comenzii
    int carrying = -1;         // indicele produsului de pe furca
    int transfer = -1;         // id-ul cutiei in transfer (raft / banda <-> furca)
    RobotState state = RobotState::Idle;
    int home = 0;
    float battery = 100.0f;
    float distance = 0.0f;
    float wait = 0.0f;
    float idleTime = 0.0f;
    int tasksDone = 0;
    glm::vec4 color{1.0f};
    const char* status = "liber";
};

struct Station {
    int cell;           // celula in care sta robotul
    glm::vec3 nearEnd;  // capatul benzii dinspre robot (la inaltimea benzii)
    glm::vec3 out;      // directia spre exterior
    bool receive;
};

} // namespace

class WarehouseApp : public Application {
public:
    WarehouseApp() : Application({.title = "Proiect 28 - Depozit inteligent "}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(28, 256);

        atlas = LoadTexture(Asset("depozit.png"));
        concrete = LoadTexture(Asset("beton.png"));
        wallTexture = LoadTexture(Asset("perete.png"));
        robotMesh.emplace(LoadObj(Asset("robot.obj")));
        forkMesh.emplace(LoadObj(Asset("furca.obj")));
        rackMesh.emplace(LoadObj(Asset("raft.obj")));
        boxMesh.emplace(LoadObj(Asset("cutie.obj")));
        conveyorMesh.emplace(LoadObj(Asset("banda.obj")));
        chargerMesh.emplace(LoadObj(Asset("incarcator.obj")));
        markerMesh.emplace(geometry::Sphere(0.2f, 10, 6));
        lampMesh.emplace(geometry::Box(1.2f, 0.12f, 0.3f));
        robotInstances.Attach(*robotMesh);
        forkInstances.Attach(*forkMesh);
        rackInstances.Attach(*rackMesh);
        boxInstances.Attach(*boxMesh);
        conveyorInstances.Attach(*conveyorMesh);
        chargerInstances.Attach(*chargerMesh);
        markerInstances.Attach(*markerMesh);

        camera.nearPlane = 0.2f;
        camera.farPlane = 600.0f;
        rig.mode = CameraRig::Mode::Free;
        rig.distance = 5.0f;
        rig.height = 6.0f;
        rig.smoothing = 6.0f;
        rig.cockpitOffset = {0.0f, 1.2f, -0.2f};
        rig.controller.moveSpeed = 15.0f;
        OverView();
        glEnable(GL_DEPTH_TEST);

        // Sunetul: hala (ambianta), motoarele celor mai apropiati 4 roboti (3D), benzile (3D), bip-ul la fiecare
        // comanda terminata. In assets/sunete mai sunt lift.wav (furca) si click.wav (butoanele).
        audio.Init();
        sounds.hall = audio.Load(Asset("sunete/hala.wav"));
        sounds.motor = audio.Load(Asset("sunete/motor.wav"));
        sounds.belt = audio.Load(Asset("sunete/banda.wav"));
        sounds.beep = audio.Load(Asset("sunete/bip.wav"));
        audio.Play(sounds.hall, 0.35f, 1.0f, true);
        for (auto& v : motorVoices) v = audio.Play3D(sounds.motor, glm::vec3(0.0f), 0.0f, 1.0f, true, 6.0f);

        BuildLayout();
        Reset();
        for (std::size_t i = 0; i < stations.size(); ++i) beltVoices[i] = audio.Play3D(sounds.belt, stations[i].nearEnd, 0.25f, 1.0f, true, 5.0f);
    }

    void OverView()
    {
        rig.mode = CameraRig::Mode::Free;
        camera.SetPosition({7.0f, 36.0f, 36.0f});
        camera.LookAt({7.0f, 0.0f, 3.0f}); // depozitul in stanga, panoul in dreapta
    }

    // ---------------------------------------------------------------------------------------------
    // Planul depozitului: grila, rafturile, statiile

    void BuildLayout()
    {
        grid.assign(kW * kH, Cell::Floor);
        for (int x = 0; x < kW; ++x) grid[CellAt(x, 0)] = grid[CellAt(x, kH - 1)] = Cell::Wall;
        for (int y = 0; y < kH; ++y) grid[CellAt(0, y)] = grid[CellAt(kW - 1, y)] = Cell::Wall;
        for (int y : {4, 5, 8, 9, 12, 13, 16, 17, 20, 21}) {
            for (int x = 4; x <= 31; ++x) {
                if (x != 13 && x != 22) grid[CellAt(x, y)] = Cell::Rack;
            }
        }
        stations.clear();
        for (int x : {9, 26}) {
            stations.push_back({CellAt(x, kH - 2), CellCenter(CellAt(x, kH - 2)) + glm::vec3(0.0f, kConveyorTop, 1.05f), {0.0f, 0.0f, 1.0f}, true});
            grid[CellAt(x, kH - 2)] = Cell::Receive;
        }
        for (int x : {9, 26}) {
            stations.push_back({CellAt(x, 1), CellCenter(CellAt(x, 1)) + glm::vec3(0.0f, kConveyorTop, -1.05f), {0.0f, 0.0f, -1.0f}, false});
            grid[CellAt(x, 1)] = Cell::Ship;
        }
        chargers.clear();
        for (int y : {8, 11, 14, 17}) {
            chargers.push_back(CellAt(1, y));
            grid[CellAt(1, y)] = Cell::Charger;
        }
        homes.clear();
        for (int y = 2; y <= kH - 3 && static_cast<int>(homes.size()) < kMaxRobots; ++y) homes.push_back(CellAt(kW - 2, y));
        RebuildStatic();
    }

    bool Walkable(int c) const { return grid[c] != Cell::Rack && grid[c] != Cell::Wall; }

    // Celula din pasaj de unde se ajunge la raftul c (deasupra sau dedesubt, cea libera).
    int AccessCell(int c) const
    {
        const int x = c % kW, y = c / kW;
        for (int dy : {-1, 1}) {
            const int n = CellAt(x, y + dy);
            if (y + dy > 0 && y + dy < kH - 1 && Walkable(n) && grid[n] == Cell::Floor) return n;
        }
        for (int dx : {-1, 1}) {
            const int n = CellAt(x + dx, y);
            if (Walkable(n) && grid[n] == Cell::Floor) return n;
        }
        return -1;
    }

    // Partea statica: rafturile, peretii, podeaua, benzile, incarcatoarele.
    void RebuildStatic()
    {
        std::vector<glm::mat4> racks;
        for (int c = 0; c < kW * kH; ++c) {
            if (grid[c] == Cell::Rack) racks.push_back(glm::translate(glm::mat4(1.0f), CellCenter(c)));
        }
        rackInstances.Set(racks);
        std::vector<glm::mat4> belts, chargerModels;
        for (const auto& s : stations) {
            const glm::vec3 center = s.nearEnd + s.out * 1.5f;
            belts.push_back(glm::rotate(glm::translate(glm::mat4(1.0f), {center.x, 0.0f, center.z}), glm::half_pi<float>(), kUp));
        }
        conveyorInstances.Set(belts);
        for (int c : chargers) chargerModels.push_back(glm::translate(glm::mat4(1.0f), CellCenter(c) + glm::vec3(-0.55f, 0.0f, 0.0f)));
        chargerInstances.Set(chargerModels);

        // peretii: cate o cutie pe fiecare latura, intrerupta la benzi
        MeshData walls;
        auto box = [&](glm::vec3 lo, glm::vec3 hi) {
            const glm::vec3 size = hi - lo, c = (lo + hi) * 0.5f;
            MeshData b = geometry::Box(size.x, size.y, size.z);
            for (auto& v : b.vertices) { // textura in metri (tabla pe 3 m)
                const glm::vec3 n = glm::abs(v.normal);
                const glm::vec3 wp = v.position + c;
                v.texCoords = n.x > 0.5f ? glm::vec2(wp.z, wp.y) / 3.0f : n.z > 0.5f ? glm::vec2(wp.x, wp.y) / 3.0f : glm::vec2(wp.x, wp.z) / 3.0f;
                v.position = wp;
            }
            shapes::Append(walls, b);
        };
        const float hx = kW * 0.5f * kCell, hz = kH * 0.5f * kCell, h = 3.0f, t = 0.3f;
        auto wallX = [&](float z, std::vector<float> gaps) { // perete de-a lungul lui X, cu goluri la benzi
            float x0 = -hx;
            std::sort(gaps.begin(), gaps.end());
            for (float g : gaps) {
                box({x0, 0.0f, z - t}, {g - 0.55f, h, z + t});
                box({g - 0.55f, 1.3f, z - t}, {g + 0.55f, h, z + t}); // deasupra golului
                x0 = g + 0.55f;
            }
            box({x0, 0.0f, z - t}, {hx, h, z + t});
        };
        std::vector<float> south, north;
        for (const auto& s : stations) (s.receive ? south : north).push_back(s.nearEnd.x);
        wallX(hz - kCell * 0.5f, south);
        wallX(-hz + kCell * 0.5f, north);
        box({-hx + kCell * 0.5f - t, 0.0f, -hz + kCell * 0.5f}, {-hx + kCell * 0.5f + t, h, hz - kCell * 0.5f});
        box({hx - kCell * 0.5f - t, 0.0f, -hz + kCell * 0.5f}, {hx - kCell * 0.5f + t, h, hz - kCell * 0.5f});
        wallMesh.emplace(walls);

        // podeaua: cate un patrat pe celula (culoarea celulei: statii, harta traseelor)
        floorData = MeshData{};
        for (int c = 0; c < kW * kH; ++c) {
            const glm::vec3 p = CellCenter(c);
            const auto b = static_cast<std::uint32_t>(floorData.vertices.size());
            for (int k = 0; k < 4; ++k) {
                Vertex v;
                v.position = p + glm::vec3((k & 1) ? kCell * 0.5f : -kCell * 0.5f, 0.0f, (k & 2) ? kCell * 0.5f : -kCell * 0.5f);
                v.normal = kUp;
                v.texCoords = glm::vec2(v.position.x, v.position.z) / 4.0f;
                v.color = glm::vec4(1.0f);
                floorData.vertices.push_back(v);
            }
            floorData.indices.insert(floorData.indices.end(), {b, b + 2, b + 1, b + 1, b + 2, b + 3});
        }
        floorMesh.emplace(floorData);
        UpdateFloorColors();
    }

    glm::vec4 BaseColor(int c) const
    {
        switch (grid[c]) {
        case Cell::Receive: return {0.55f, 1.0f, 0.55f, 1.0f};
        case Cell::Ship: return {0.55f, 0.7f, 1.0f, 1.0f};
        case Cell::Charger: return {1.0f, 0.9f, 0.4f, 1.0f};
        case Cell::Rack: return {0.8f, 0.8f, 0.8f, 1.0f};
        default: break;
        }
        for (int h : homes) {
            if (h == c) return {0.85f, 0.85f, 0.95f, 1.0f};
        }
        // marcajul pasajelor: o linie galbena langa rafturi
        const int x = c % kW, y = c / kW;
        for (int dy : {-1, 1}) {
            if (y + dy >= 0 && y + dy < kH && grid[CellAt(x, y + dy)] == Cell::Rack) return {1.0f, 0.95f, 0.75f, 1.0f};
        }
        return glm::vec4(1.0f);
    }

    void UpdateFloorColors()
    {
        for (int c = 0; c < kW * kH; ++c) {
            for (int k = 0; k < 4; ++k) floorData.vertices[static_cast<std::size_t>(c) * 4 + k].color = BaseColor(c);
        }
        floorMesh->UpdateVertices(floorData.vertices);
    }

    // ---------------------------------------------------------------------------------------------
    // Inventarul

    glm::vec3 SlotPosition(int cell, int level) const { return CellCenter(cell) + glm::vec3(0.0f, kShelfTop[static_cast<std::size_t>(level)], 0.0f); }

    int FindProduct(int id) const
    {
        for (std::size_t i = 0; i < products.size(); ++i) {
            if (products[i].id == id) return static_cast<int>(i);
        }
        return -1;
    }

    Product MakeProduct()
    {
        Product p;
        p.id = nextProductId++;
        char name[64];
        std::snprintf(name, sizeof name, "%s %c%d", kNames[static_cast<int>(Random01(rng) * 16.0f) % 16], 'A' + static_cast<int>(Random01(rng) * 6.0f), 10 + static_cast<int>(Random01(rng) * 90.0f));
        p.name = name;
        p.qty = 5 + static_cast<int>(Random01(rng) * 60.0f);
        const float hue = Random01(rng);
        p.color = glm::vec4(0.85f + 0.15f * std::cos(6.28f * hue), 0.85f + 0.15f * std::cos(6.28f * (hue - 0.33f)), 0.85f + 0.15f * std::cos(6.28f * (hue - 0.66f)), 1.0f);
        return p;
    }

    // Locul liber de pe raft cel mai apropiat de celula 'from' (ocupat = un produs il are rezervat).
    bool FreeSlot(int from, int& cell, int& level) const
    {
        std::vector<std::uint8_t> used(static_cast<std::size_t>(kW * kH * 3), 0);
        for (const auto& p : products) {
            if (p.cell >= 0) used[static_cast<std::size_t>(p.cell * 3 + p.level)] = 1;
        }
        int best = 1 << 30;
        for (int c = 0; c < kW * kH; ++c) {
            if (grid[c] != Cell::Rack || AccessCell(c) < 0) continue;
            for (int l = 0; l < 3; ++l) {
                if (used[static_cast<std::size_t>(c * 3 + l)]) continue;
                const int d = Manhattan(from, c) * 3 + l; // nivelurile de jos intai
                if (d < best) best = d, cell = c, level = l;
            }
        }
        return best < (1 << 30);
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 1: navigarea (A*, Dijkstra, BFS pe grila; optional ocolind robotii care blocheaza)

    // Cerinta 1: drumul de la 'start' la 'goal' pe grila, ca lista de celule (fara 'start').
    std::vector<int> FindPath(int start, int goal)
    {
        // TODO (cerinta 1): A*, Dijkstra sau BFS (la alegere din panou) pe celulele pe care se poate merge
        // (Walkable), cu vecinii din Neighbors(c); afisati cate noduri a explorat cautarea. Deocamdata drumul
        // merge intai pe X, apoi pe Y, prin rafturi.
        std::vector<int> path;
        int x = start % kW, y = start / kW;
        const int gx = goal % kW, gy = goal / kW;
        while (x != gx) path.push_back(CellAt(x += gx > x ? 1 : -1, y));
        while (y != gy) path.push_back(CellAt(x, y += gy > y ? 1 : -1));
        return path;
    }

    std::vector<int> Neighbors(int c) const
    {
        std::vector<int> out;
        const int x = c % kW, y = c / kW;
        if (y > 0) out.push_back(c - kW);
        if (x < kW - 1) out.push_back(c + 1);
        if (y < kH - 1) out.push_back(c + kW);
        if (x > 0) out.push_back(c - 1);
        return out;
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 2: sarcinile robotilor (pasii unei comenzi) si executia lor

    void Reset()
    {
        rng = 2828;
        products.clear();
        orders.clear();
        nextProductId = 1;
        nextOrderId = 1;
        simTime = 0.0f;
        completed = 0;
        totalDelivery = 0.0f;
        stationClaim = {-1, -1};
        for (auto& s : strategyStats) s = {};
        for (int i = 0; i < 200; ++i) {
            Product p = MakeProduct();
            int cell = -1, level = 0;
            // locuri raspandite prin tot depozitul
            for (int tries = 0; tries < 100; ++tries) {
                const int c = static_cast<int>(Random01(rng) * kW * kH) % (kW * kH);
                const int l = static_cast<int>(Random01(rng) * 3.0f) % 3;
                if (grid[c] != Cell::Rack || AccessCell(c) < 0) continue;
                bool used = false;
                for (const auto& o : products) used = used || (o.cell == c && o.level == l);
                if (!used) {
                    cell = c;
                    level = l;
                    break;
                }
            }
            if (cell < 0) break;
            p.cell = cell;
            p.level = level;
            p.pos = SlotPosition(cell, level);
            products.push_back(p);
        }
        robots.clear();
        for (int i = 0; i < robotCount; ++i) AddRobot();
        UpdateFloorColors();
    }

    void AddRobot()
    {
        Robot r;
        r.id = static_cast<int>(robots.size());
        r.home = homes[static_cast<std::size_t>(r.id)];
        r.cell = r.home;
        r.pos = CellCenter(r.cell);
        r.yaw = glm::half_pi<float>(); // spre vest
        const float hue = static_cast<float>(r.id) / kMaxRobots;
        r.color = glm::vec4(0.95f, 0.55f + 0.25f * std::cos(6.28f * hue), 0.15f + 0.1f * std::sin(6.28f * hue), 1.0f);
        r.battery = 60.0f + 40.0f * Random01(rng);
        robots.push_back(r);
    }

    void RemoveRobot()
    {
        if (robots.size() <= 1) return;
        Robot& r = robots.back();
        if (r.state != RobotState::Idle || r.next >= 0) return; // doar unul liber
        robots.pop_back();
    }

    void NewOrder(OrderType type, int productId, int qty)
    {
        orders.push_back({nextOrderId++, type, productId, qty, simTime});
    }

    void GenerateReceive()
    {
        Product p = MakeProduct();
        const int st = static_cast<int>(Random01(rng) * 2.0f) % 2; // statiile de primire sunt 0 si 1
        p.where = Where::Incoming;
        p.station = st;
        p.pos = stations[static_cast<std::size_t>(st)].nearEnd + stations[static_cast<std::size_t>(st)].out * 6.0f;
        products.push_back(p);
        NewOrder(OrderType::Receive, p.id, p.qty);
    }

    void GenerateShip()
    {
        for (int tries = 0; tries < 30; ++tries) {
            const auto i = static_cast<std::size_t>(Random01(rng) * static_cast<float>(products.size())) % std::max<std::size_t>(products.size(), 1);
            if (products.empty()) return;
            Product& p = products[i];
            if (p.where != Where::Shelf || p.busy) continue;
            p.busy = true;
            const int qty = std::max(1, std::min(p.qty, 1 + static_cast<int>(Random01(rng) * static_cast<float>(p.qty) * 0.7f)));
            NewOrder(OrderType::Ship, p.id, qty);
            return;
        }
    }

    // Pasii comenzii pentru robotul r.
    bool PlanOrder(Robot& r, Order& o)
    {
        const int pi = FindProduct(o.product);
        if (pi < 0) return false;
        Product& p = products[static_cast<std::size_t>(pi)];
        r.steps.clear();
        if (o.type == OrderType::Receive) {
            int cell = -1, level = 0;
            const Station& st = stations[static_cast<std::size_t>(p.station)];
            if (!FreeSlot(st.cell, cell, level)) return false;
            p.cell = cell; // locul e rezervat de acum
            p.level = level;
            r.steps = {{StepKind::Goto, st.cell}, {StepKind::LoadConveyor, p.station}, {StepKind::Goto, AccessCell(cell)}, {StepKind::UnloadRack, cell, level}, {StepKind::Complete}};
        } else {
            // statia de expediere cea mai apropiata de raft
            int best = 2;
            for (int s = 2; s < 4; ++s) {
                if (Manhattan(stations[static_cast<std::size_t>(s)].cell, p.cell) < Manhattan(stations[static_cast<std::size_t>(best)].cell, p.cell)) best = s;
            }
            r.steps = {{StepKind::Goto, AccessCell(p.cell)}, {StepKind::LoadRack, p.cell, p.level}, {StepKind::Goto, stations[static_cast<std::size_t>(best)].cell}, {StepKind::Pick, best}};
            if (p.qty > o.qty) { // cutia se intoarce pe raft
                r.steps.push_back({StepKind::Goto, AccessCell(p.cell)});
                r.steps.push_back({StepKind::UnloadRack, p.cell, p.level});
            } else {
                r.steps.push_back({StepKind::UnloadConveyor, best});
            }
            r.steps.push_back({StepKind::Complete});
        }
        r.state = RobotState::Working;
        r.phase = 0;
        r.path.clear();
        r.pathIdx = 0;
        return true;
    }

    void FinishOrder(Robot& r)
    {
        if (r.order < 0) return;
        Order& o = orders[static_cast<std::size_t>(r.order)];
        o.done = simTime;
        const float t = o.done - o.created;
        ++completed;
        totalDelivery += t;
        auto& s = strategyStats[static_cast<std::size_t>(o.strategy)];
        s.done++;
        s.time += t;
        s.distance += 0.0f;
        r.tasksDone++;
        r.order = -1;
        audio.Play3D(sounds.beep, r.pos + glm::vec3(0.0f, 1.0f, 0.0f), 0.35f, 1.0f, false, 8.0f);
    }

    // Deplasarea pe drum, celula cu celula. Intoarce true cand robotul a ajuns in celula 'goal'.
    bool Drive(Robot& r, int goal, float dt)
    {
        if (r.next >= 0) { // in trecere spre r.next
            r.t += kSpeed * dt / kCell;
            r.pos = glm::mix(CellCenter(r.cell), CellCenter(r.next), std::min(r.t, 1.0f));
            if (r.t >= 1.0f) {
                r.cell = r.next;
                r.next = -1;
                r.t = 0.0f;
                r.distance += kCell;
                ++r.pathIdx;
            }
            return false;
        }
        if (r.cell == goal) {
            r.path.clear();
            return true;
        }
        if (r.path.empty() || r.pathIdx >= r.path.size() || r.path.back() != goal) {
            r.path = FindPath(r.cell, goal);
            r.pathIdx = 0;
        }
        const int n = r.path[r.pathIdx];
        r.yaw = YawTowards(CellCenter(n) - CellCenter(r.cell));
        // TODO (cerinta 4): evitarea coliziunilor. Inainte de a intra in celula n, robotul o rezerva (owner[n]);
        // daca e a altui robot, asteapta; dupa ~1.5 s de asteptare replanifica ocolind robotii care stau in
        // drum; un robot liber care blocheaza se da la o parte. Eliberati celula din urma cand ati iesit din ea.
        // TODO (cerinta 2): intai rotirea spre celula urmatoare (cu viteza kTurnRate), apoi mersul.
        r.next = n;
        r.status = "merge";
        return false;
    }

    void UpdateRobot(Robot& r, float dt)
    {
        if (r.state != RobotState::Working) {
            r.status = "liber";
            // TODO (cerinta 2): dupa sarcina, robotul se intoarce la locul lui de parcare (r.home).
            return;
        }
        if (r.steps.empty()) {
            r.state = RobotState::Idle;
            return;
        }
        // TODO (cerinta 2): operatiile la raft si la banda: robotul se intoarce spre raft / banda, ridica furca
        // (r.fork, cu kLiftSpeed) la inaltimea cutiei (kShelfTop[nivel] sau kConveyorTop), o trage pe furca (sau
        // o impinge pe raft) in ~0.8 s si coboara furca. La expediere, operatorul ia bucatile in ~1.5 s.
        // Deocamdata cutia "sare" instantaneu pe furca si inapoi.
        Step& s = r.steps.front();
        bool done = true;
        switch (s.kind) {
        case StepKind::Goto:
            done = Drive(r, s.cell, dt);
            break;
        case StepKind::LoadRack:
            r.carrying = ProductAt(s.cell, s.level);
            break;
        case StepKind::LoadConveyor: {
            const int pi = FindProduct(orders[static_cast<std::size_t>(r.order)].product);
            done = pi >= 0 && glm::distance(products[static_cast<std::size_t>(pi)].pos, stations[static_cast<std::size_t>(s.cell)].nearEnd) < 0.05f;
            if (done) {
                r.carrying = pi;
                stationClaim[static_cast<std::size_t>(s.cell)] = -1;
            }
            break;
        }
        case StepKind::UnloadRack:
        case StepKind::UnloadConveyor:
            if (r.carrying >= 0) {
                Product& p = products[static_cast<std::size_t>(r.carrying)];
                if (s.kind == StepKind::UnloadRack) {
                    p.where = Where::Shelf;
                    p.pos = SlotPosition(s.cell, s.level);
                    p.busy = false;
                } else {
                    p.where = Where::Leaving;
                    p.station = s.cell;
                    p.leaveT = 0.0f;
                }
                r.carrying = -1;
            }
            break;
        case StepKind::Pick: {
            const int pi = FindProduct(orders[static_cast<std::size_t>(r.order)].product);
            if (pi >= 0) products[static_cast<std::size_t>(pi)].qty -= orders[static_cast<std::size_t>(r.order)].qty;
            FinishOrder(r);
            break;
        }
        case StepKind::Complete:
            FinishOrder(r);
            break;
        case StepKind::Charge:
            break;
        }
        if (done) r.steps.pop_front();
        if (r.carrying >= 0) {
            Product& p = products[static_cast<std::size_t>(r.carrying)];
            p.where = Where::Robot;
            p.pos = r.pos + glm::vec3(0.0f, r.fork + 0.06f, 0.0f);
        }
    }

    int ProductAt(int cell, int level) const
    {
        for (std::size_t i = 0; i < products.size(); ++i) {
            if (products[i].cell == cell && products[i].level == level && products[i].where == Where::Shelf) return static_cast<int>(i);
        }
        return -1;
    }

    // Prima cutie care asteapta pe banda de primire (in ordinea sosirii).
    int FirstIncoming(int station) const
    {
        for (std::size_t i = 0; i < products.size(); ++i) {
            if (products[i].where == Where::Incoming && products[i].station == station) return static_cast<int>(i);
        }
        return -1;
    }

    // Benzile: cutiile care sosesc inainteaza la rand spre capatul benzii, cele expediate pleaca.
    void UpdateBelts(float dt)
    {
        std::array<int, 4> queue{};
        for (auto& p : products) {
            if (p.where == Where::Incoming) {
                const Station& st = stations[static_cast<std::size_t>(p.station)];
                const glm::vec3 slot = st.nearEnd + st.out * (0.95f * static_cast<float>(queue[static_cast<std::size_t>(p.station)]++));
                const glm::vec3 d = slot - p.pos;
                const float len = glm::length(d);
                p.pos = len < 1.2f * dt ? slot : p.pos + d / len * 1.2f * dt;
            } else if (p.where == Where::Leaving) {
                const Station& st = stations[static_cast<std::size_t>(p.station)];
                p.pos += st.out * 1.2f * dt;
                p.leaveT += dt;
            }
        }
        // cutiile plecate dispar; produsele golite se scot din inventar
        products.erase(std::remove_if(products.begin(), products.end(), [](const Product& p) { return (p.where == Where::Leaving && p.leaveT > 3.0f); }), products.end());
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 3: alocarea comenzilor (cel mai apropiat, primul liber, coada de prioritati, cea mai scurta estimare)

    bool Available(const Robot& r) const { return r.state == RobotState::Idle && r.next < 0 && r.battery >= 25.0f; }

    int PickupCell(const Order& o) const
    {
        const int pi = FindProduct(o.product);
        if (pi < 0) return -1;
        const Product& p = products[static_cast<std::size_t>(pi)];
        if (o.type == OrderType::Receive) { // un singur robot pe banda, pentru prima cutie din coada
            if (stationClaim[static_cast<std::size_t>(p.station)] >= 0 || FirstIncoming(p.station) != pi) return -1;
            return stations[static_cast<std::size_t>(p.station)].cell;
        }
        return p.where == Where::Shelf ? AccessCell(p.cell) : -1;
    }

    // Cerinta 3: alocarea comenzilor. Deocamdata: cea mai veche comanda la primul robot liber.
    void Assign()
    {
        // TODO (cerinta 3): strategiile de alocare (la alegere din panou): cel mai apropiat robot, primul robot
        // liber, coada de prioritati (expedierile intai, apoi cele mai vechi), cea mai scurta estimare a
        // timpului de terminare (drumul pana la ridicare + livrarea, pentru perechile robot - comanda).
        for (std::size_t i = 0; i < orders.size(); ++i) {
            Order& o = orders[i];
            if (o.robot >= 0 || o.done >= 0 || PickupCell(o) < 0) continue;
            for (auto& r : robots) {
                if (!Available(r)) continue;
                if (!PlanOrder(r, o)) break;
                o.robot = r.id;
                o.started = simTime;
                if (o.type == OrderType::Receive) stationClaim[static_cast<std::size_t>(products[static_cast<std::size_t>(FindProduct(o.product))].station)] = r.id;
                r.order = static_cast<int>(i);
                break;
            }
        }
    }

    // ---------------------------------------------------------------------------------------------

    void Simulate(float dt)
    {
        simTime += dt;
        orderTimer += dt;
        if (autoOrders && ordersPerMinute > 0.0f && orderTimer > 60.0f / ordersPerMinute) {
            orderTimer = 0.0f;
            // echilibrul inventarului: mai multe primiri cand e gol, mai multe expedieri cand e plin
            int onShelf = 0;
            for (const auto& p : products) onShelf += p.where == Where::Shelf ? 1 : 0;
            const float pReceive = glm::clamp(0.5f + (200.0f - static_cast<float>(onShelf)) / 80.0f, 0.15f, 0.85f);
            if (Random01(rng) < pReceive) GenerateReceive();
            else GenerateShip();
        }
        Assign();
        // produsele se pot muta in vector (stergeri): robotii tin minte id-ul produsului de pe furca
        std::vector<int> carriedIds(robots.size(), -1);
        for (std::size_t i = 0; i < robots.size(); ++i) {
            if (robots[i].carrying >= 0) carriedIds[i] = products[static_cast<std::size_t>(robots[i].carrying)].id;
        }
        UpdateBelts(dt);
        for (std::size_t i = 0; i < robots.size(); ++i) {
            if (carriedIds[i] >= 0) robots[i].carrying = FindProduct(carriedIds[i]);
        }
        for (auto& r : robots) UpdateRobot(r, dt);
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_SPACE)) running = !running;
            if (in.WasKeyPressed(GLFW_KEY_O)) OverView();
        }
        // click: selecteaza un robot
        if (in.WasMousePressed(GLFW_MOUSE_BUTTON_LEFT) && !in.GuiWantsMouse()) {
            int ww = 1, wh = 1;
            glfwGetWindowSize(GetWindow(), &ww, &wh);
            glm::vec3 origin, dir;
            ScreenRay(camera, AspectRatio(), in.MousePosition(), glm::vec2(ww, wh), origin, dir);
            Select(origin, dir);
        }

        if (running) {
            const float total = dt * simSpeed;
            const int steps = static_cast<int>(std::ceil(total / kStep));
            for (int k = 0; k < steps; ++k) Simulate(total / static_cast<float>(steps));
        }

        const Robot& sel = robots[static_cast<std::size_t>(std::min<int>(selected, static_cast<int>(robots.size()) - 1))];
        rig.Update(in, dt, RobotMatrix(sel));
        audio.SetListener(camera);

        // motoarele celor mai apropiati 4 roboti in miscare
        std::vector<std::pair<float, int>> near;
        for (const auto& r : robots) {
            if (r.next >= 0) near.push_back({glm::distance(r.pos, camera.Position()), r.id});
        }
        std::sort(near.begin(), near.end());
        for (std::size_t k = 0; k < motorVoices.size(); ++k) {
            if (k < near.size() && running) {
                audio.SetPosition(motorVoices[k], robots[static_cast<std::size_t>(near[k].second)].pos);
                audio.SetVolume(motorVoices[k], 0.35f);
                audio.SetPitch(motorVoices[k], 0.9f + 0.05f * static_cast<float>(k) + 0.1f * std::min(simSpeed, 3.0f));
            } else {
                audio.SetVolume(motorVoices[k], 0.0f);
            }
        }
    }

    void Select(const glm::vec3& origin, const glm::vec3& dir)
    {
        float best = 1e9f;
        for (const auto& r : robots) {
            const glm::vec3 c = r.pos + glm::vec3(0.0f, 0.8f, 0.0f);
            const float t = glm::dot(c - origin, dir);
            if (t < 0.0f) continue;
            const float d = glm::distance(origin + dir * t, c);
            if (d < 0.9f && t < best) best = t, selected = r.id;
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea

    static glm::mat4 RobotMatrix(const Robot& r) { return glm::rotate(glm::translate(glm::mat4(1.0f), r.pos), r.yaw, kUp); }

    void UpdateInstances()
    {
        std::vector<glm::mat4> bodies, forks, boxes, markers;
        std::vector<glm::vec4> bodyColors, forkColors, boxColors, markerColors;
        for (const auto& r : robots) {
            const glm::mat4 m = RobotMatrix(r);
            bodies.push_back(m);
            bodyColors.push_back(r.id == selected ? glm::vec4(1.0f, 0.85f, 0.3f, 1.0f) : r.color);
            forks.push_back(glm::translate(m, {0.0f, r.fork, 0.0f}));
            forkColors.push_back(glm::vec4(0.8f, 0.8f, 0.82f, 1.0f));
            markers.push_back(glm::translate(m, {0.0f, 3.25f, 0.44f}));
            glm::vec4 c = r.state == RobotState::Idle ? glm::vec4(0.3f, 1.0f, 0.4f, 1.0f) : r.state == RobotState::Charging ? glm::vec4(1.0f, 0.85f, 0.1f, 1.0f) : glm::vec4(0.2f, 0.6f, 1.0f, 1.0f);
            if (r.status[0] == 'a' && r.status[1] == 's') c = {1.0f, 0.25f, 0.15f, 1.0f}; // asteapta
            markerColors.push_back(c);
        }
        for (const auto& p : products) {
            if (p.where == Where::Incoming && glm::distance(p.pos, stations[static_cast<std::size_t>(p.station)].nearEnd) > 3.2f) continue; // inca nu a intrat pe banda
            boxes.push_back(glm::translate(glm::mat4(1.0f), p.pos));
            boxColors.push_back(p.color);
        }
        robotInstances.Set(bodies, bodyColors);
        forkInstances.Set(forks, forkColors);
        boxInstances.Set(boxes, boxColors);
        markerInstances.Set(markers, markerColors);
    }

    void DrawScene()
    {
        lit.Draw(*floorMesh, glm::mat4(1.0f), Material{.texture = &concrete, .specular = 0.15f, .vertexColor = true});
        lit.Draw(*wallMesh, glm::mat4(1.0f), Material{.texture = &wallTexture, .specular = 0.3f});
        lit.DrawInstanced(*rackMesh, rackInstances, Material{.texture = &atlas, .specular = 0.3f});
        if (boxInstances.Count() > 0) lit.DrawInstanced(*boxMesh, boxInstances, Material{.texture = &atlas, .specular = 0.05f, .vertexColor = true});
        lit.DrawInstanced(*robotMesh, robotInstances, Material{.texture = &atlas, .shininess = 48.0f, .specular = 0.5f, .vertexColor = true});
        lit.DrawInstanced(*forkMesh, forkInstances, Material{.texture = &atlas, .specular = 0.4f, .vertexColor = true});
        lit.DrawInstanced(*conveyorMesh, conveyorInstances, Material{.texture = &atlas, .specular = 0.4f});
        lit.DrawInstanced(*chargerMesh, chargerInstances, Material{.texture = &atlas, .emissive = {0.05f, 0.05f, 0.0f}, .specular = 0.4f});
        lit.DrawInstanced(*markerMesh, markerInstances, Material{.vertexColor = true, .unlit = true});
        for (const auto& l : lamps) lit.Draw(*lampMesh, glm::translate(glm::mat4(1.0f), l), Material{.emissive = {2.0f, 2.0f, 1.9f}, .unlit = true});
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        UpdateInstances();
        Environment env = DayNight(11.0f, 0.0f);
        env.sunDirection = glm::normalize(glm::vec3(0.35f, 1.0f, 0.45f)); // lumina prin luminatoare
        env.ambient = {0.32f, 0.33f, 0.36f};
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        LightSet lights;
        lamps.clear();
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 3; ++j) {
                const glm::vec3 p((static_cast<float>(i) - 1.5f) * 12.0f, 6.0f, (static_cast<float>(j) - 1.0f) * 11.0f);
                lamps.push_back(p);
                lights.points.push_back({p - glm::vec3(0.0f, 0.2f, 0.0f), 14.0f, {1.0f, 0.97f, 0.9f}, 0.6f});
            }
        }
        frame->SetLights(lights);
        // TODO (cerintele comune): umbrele (shadow mapping) rafturilor, cutiilor, robotilor si benzilor.
        frame->Upload();
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawScene();
        sky.Draw(env, t, 0.4f);
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 5: interfata (simularea, inventarul, comenzile) si statisticile

    void OnGui() override
    {
        int pendingOrders = 0;
        for (const auto& o : orders) pendingOrders += o.done < 0 ? 1 : 0;
        char line[200];
        std::snprintf(line, sizeof line, "%s   timp %02d:%02d   comenzi terminate: %d   in asteptare: %d   camera: %s", running ? "ruleaza" : "PAUZA", static_cast<int>(simTime) / 60,
                      static_cast<int>(simTime) % 60, completed, pendingOrders, rig.ModeName());
        Hud("Proiect 28 - Depozit inteligent",
            {"Spatiu: start / pauza   click: robotul (C: camera din spate / din robot)   O: vedere de ansamblu   WASD + click dreapta: camera libera", line});

        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 300.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(290.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Simulare");
        audio.Gui();
        // TODO (cerinta 5): butoanele Start, Pauza, Reset si slider-ul vitezei simularii (mai multi pasi de
        // kStep pe cadru); numarul de roboti; algoritmul de navigare si strategia de alocare.
        // Statisticile in timp real: robotii activi, comenzile terminate si in asteptare, timpul mediu de
        // livrare, distanta parcursa de fiecare robot. Fereastra "Inventar": tabelul produselor (id, nume,
        // cantitate, locatie), adaugarea (comanda de primire) si stergerea, comenzi de primire / expediere.
        ImGui::Text("produse: %d   comenzi: %d", static_cast<int>(products.size()), static_cast<int>(orders.size()));
        ImGui::End();
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    struct { int hall = -1, motor = -1, belt = -1, beep = -1; } sounds;
    std::array<int, 4> motorVoices{-1, -1, -1, -1};
    std::array<int, 4> beltVoices{-1, -1, -1, -1};

    gl::Texture2D atlas, concrete, wallTexture;
    std::optional<Mesh> robotMesh, forkMesh, rackMesh, boxMesh, conveyorMesh, chargerMesh, markerMesh, lampMesh, wallMesh, floorMesh;
    MeshData floorData;
    InstanceBuffer robotInstances, forkInstances, rackInstances, boxInstances, conveyorInstances, chargerInstances, markerInstances;
    std::vector<glm::vec3> lamps;

    std::vector<Cell> grid;
    std::vector<int> owner;      // TODO (cerinta 4): rezervarea celulelor: id-ul robotului sau -1
    std::vector<Station> stations;
    std::vector<int> chargers, homes;
    std::array<int, 2> stationClaim{-1, -1}; // robotul care vine la banda de primire
    std::vector<Product> products;
    std::vector<Order> orders;
    std::vector<Robot> robots;
    struct StrategyStats { int done = 0; float time = 0.0f, distance = 0.0f; };
    std::array<StrategyStats, 4> strategyStats{};
    std::uint32_t rng = 2828;
    int nextProductId = 1, nextOrderId = 1;
    float simTime = 0.0f, orderTimer = 0.0f;
    int completed = 0;
    float totalDelivery = 0.0f;

    bool running = true;
    float simSpeed = 1.0f;
    int robotCount = 10;
    bool autoOrders = true;
    float ordersPerMinute = 8.0f;
    int selected = 0;

    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static WarehouseApp app;
    return app.Run();
}
