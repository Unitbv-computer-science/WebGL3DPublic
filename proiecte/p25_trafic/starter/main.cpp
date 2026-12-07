// Proiect 25 - Simulator de trafic (cod de pornire)
//
// Reteaua de drumuri e gata: 12 drumuri (8 drepte, 4 curbe), 5 intersectii (Centru, Nord, Sud cu
// semafoare; Vest, Est cu prioritate de dreapta) si 4 porti pe margini. Graful are benzile (cate una pe
// sens), conexiunile prin intersectii (curbe Bezier) si matricea conflictelor dintre conexiuni. Vehiculele
// apar la porti, merg pe ruta lor cu viteza constanta si dispar la destinatie; semafoarele isi schimba
// fazele, dar nimeni nu le respecta. Orasul (cladiri, copaci, felinare, semafoare) e desenat, cerul la fel.
// Camera: libera (WASD + click dreapta); F urmareste un vehicul, C schimba modul, X revine.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.
#include <proiect/Common.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <queue>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

namespace {

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);
constexpr float kRoadWidth = 7.6f;   // doua benzi de 3.8 m
constexpr float kLaneOffset = 1.9f;  // axul benzii, la dreapta axului drumului
constexpr float kBox = 11.0f;        // jumatatea patratului intersectiei (22 m)
constexpr float kStop = 11.5f;       // linia de oprire, fata de centrul intersectiei
constexpr float kGateTrim = 6.0f;    // la porti banda se termina mai devreme (intoarcerea)
constexpr float kArea = 600.0f;      // harta de caldura acopera [-300, 300] x [-300, 300]
constexpr int kHeatSize = 256;
constexpr float kMinGap = 2.5f;      // distanta minima fata de vehiculul din fata, oprit (m)
constexpr float kHeadway = 1.3f;     // timpul de urmarire (s): distanta regulamentara = v * T
constexpr float kGreen = 10.0f, kYellow = 3.0f, kAllRed = 1.5f;
constexpr float kRefSpeed = 13.9f;   // 50 km/h: costul unei benzi = timpul de parcurgere

glm::vec2 RightOf(glm::vec2 d) { return {-d.y, d.x}; } // dreapta directiei d (in planul xz, y in sus)

glm::mat4 Basis(const glm::vec3& x, const glm::vec3& y, const glm::vec3& z, const glm::vec3& p)
{
    return glm::mat4(glm::vec4(x, 0.0f), glm::vec4(y, 0.0f), glm::vec4(z, 0.0f), glm::vec4(p, 1.0f));
}

// Polilinie cu lungimea cumulata: benzile si conexiunile din intersectii.
struct Path {
    std::vector<glm::vec3> points;
    std::vector<float> cum;

    void Finish()
    {
        cum.assign(points.size(), 0.0f);
        for (std::size_t i = 1; i < points.size(); ++i) cum[i] = cum[i - 1] + glm::distance(points[i - 1], points[i]);
    }
    float Length() const { return cum.empty() ? 0.0f : cum.back(); }
    glm::vec3 At(float s) const
    {
        s = glm::clamp(s, 0.0f, Length());
        const auto it = std::upper_bound(cum.begin(), cum.end(), s);
        const std::size_t i = glm::clamp<std::size_t>(static_cast<std::size_t>(it - cum.begin()), 1, points.size() - 1);
        const float seg = cum[i] - cum[i - 1];
        return glm::mix(points[i - 1], points[i], seg > 1e-5f ? (s - cum[i - 1]) / seg : 0.0f);
    }
    // Directia neteda (diferenta pe 1.5 m), ca vehiculele sa nu "sara" la colturile poliliniei.
    glm::vec3 DirAt(float s) const
    {
        const float a = glm::clamp(s - 0.75f, 0.0f, Length() - 1.5f);
        const glm::vec3 d = At(a + 1.5f) - At(a);
        return glm::length(d) > 1e-4f ? glm::normalize(d) : glm::vec3(0.0f, 0.0f, -1.0f);
    }
};

std::vector<glm::vec2> OffsetLine(const std::vector<glm::vec2>& line, float off)
{
    std::vector<glm::vec2> out;
    const std::size_t n = line.size();
    for (std::size_t i = 0; i < n; ++i) {
        const glm::vec2 t = glm::normalize(line[std::min(i + 1, n - 1)] - line[i > 0 ? i - 1 : 0]);
        out.push_back(line[i] + RightOf(t) * off);
    }
    return out;
}

// Taie 'a' metri de la inceput si 'b' de la sfarsit.
std::vector<glm::vec2> TrimLine(const std::vector<glm::vec2>& line, float a, float b)
{
    std::vector<float> cum(line.size(), 0.0f);
    for (std::size_t i = 1; i < line.size(); ++i) cum[i] = cum[i - 1] + glm::distance(line[i - 1], line[i]);
    const float end = cum.back() - b;
    auto at = [&](float s) {
        for (std::size_t i = 1; i < line.size(); ++i) {
            if (s <= cum[i]) return glm::mix(line[i - 1], line[i], (s - cum[i - 1]) / std::max(cum[i] - cum[i - 1], 1e-5f));
        }
        return line.back();
    };
    std::vector<glm::vec2> out{at(a)};
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (cum[i] > a + 0.5f && cum[i] < end - 0.5f) out.push_back(line[i]);
    }
    out.push_back(at(end));
    return out;
}

float DistanceToLine(glm::vec2 p, const std::vector<glm::vec2>& line)
{
    float best = 1e9f;
    for (std::size_t i = 1; i < line.size(); ++i) {
        const glm::vec2 a = line[i - 1], ab = line[i] - a;
        const float t = glm::clamp(glm::dot(p - a, ab) / std::max(glm::dot(ab, ab), 1e-6f), 0.0f, 1.0f);
        best = std::min(best, glm::distance(p, a + ab * t));
    }
    return best;
}

// Banda de latime 'width' de-a lungul liniei (drum, trotuar): u pe latime, v = metri / uvLength.
void AddRibbon(MeshData& mesh, const std::vector<glm::vec2>& line, float width, float y, float uvLength, const glm::vec4& color = glm::vec4(1.0f))
{
    const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
    float v = 0.0f;
    const std::size_t n = line.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (i > 0) v += glm::distance(line[i - 1], line[i]) / uvLength;
        const glm::vec2 t = glm::normalize(line[std::min(i + 1, n - 1)] - line[i > 0 ? i - 1 : 0]);
        const glm::vec2 r = RightOf(t) * (width * 0.5f);
        for (int side = 0; side < 2; ++side) {
            Vertex vx;
            const glm::vec2 p = side == 0 ? line[i] - r : line[i] + r;
            vx.position = {p.x, y, p.y};
            vx.normal = kUp;
            vx.texCoords = {static_cast<float>(side), v};
            vx.color = color;
            mesh.vertices.push_back(vx);
        }
        if (i + 1 < n) {
            const std::uint32_t k = base + static_cast<std::uint32_t>(i) * 2;
            mesh.indices.insert(mesh.indices.end(), {k, k + 1, k + 2, k + 1, k + 3, k + 2});
        }
    }
}

// Patrat orizontal (intersectiile), cu uv 0..1.
void AddSquare(MeshData& mesh, glm::vec2 c, float half, float y)
{
    const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
    const glm::vec2 corners[] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
    for (int i = 0; i < 4; ++i) {
        Vertex v;
        v.position = {c.x + corners[i].x * half, y, c.y + corners[i].y * half};
        v.texCoords = {corners[i].x * 0.5f + 0.5f, corners[i].y * 0.5f + 0.5f};
        mesh.vertices.push_back(v);
    }
    mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
}

// Cladire: peretii cu uv in travee de 3 m (textura fatadei se repeta), acoperisul dintr-un colt al
// texturii (doar perete), mai inchis.
void AddBuilding(MeshData& mesh, glm::vec2 c, glm::vec2 size, float height, const glm::vec4& color)
{
    const glm::vec3 lo(c.x - size.x * 0.5f, 0.0f, c.y - size.y * 0.5f), hi(c.x + size.x * 0.5f, height, c.y + size.y * 0.5f);
    auto quad = [&](glm::vec3 a, glm::vec3 b, glm::vec3 cc, glm::vec3 d, glm::vec3 n, float w, float h, bool roof) {
        const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
        const glm::vec3 pts[] = {a, b, cc, d};
        const glm::vec2 uv[] = {{0.0f, 0.0f}, {w / 3.0f, 0.0f}, {w / 3.0f, h / 3.0f}, {0.0f, h / 3.0f}};
        for (int i = 0; i < 4; ++i) {
            Vertex v;
            v.position = pts[i];
            v.normal = n;
            v.texCoords = roof ? glm::vec2(0.05f, 0.05f) : uv[i];
            v.color = roof ? glm::vec4(glm::vec3(color) * 0.55f, 1.0f) : color;
            mesh.vertices.push_back(v);
        }
        mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    quad({lo.x, 0, hi.z}, {hi.x, 0, hi.z}, {hi.x, height, hi.z}, {lo.x, height, hi.z}, {0, 0, 1}, size.x, height, false);
    quad({hi.x, 0, lo.z}, {lo.x, 0, lo.z}, {lo.x, height, lo.z}, {hi.x, height, lo.z}, {0, 0, -1}, size.x, height, false);
    quad({hi.x, 0, hi.z}, {hi.x, 0, lo.z}, {hi.x, height, lo.z}, {hi.x, height, hi.z}, {1, 0, 0}, size.y, height, false);
    quad({lo.x, 0, lo.z}, {lo.x, 0, hi.z}, {lo.x, height, hi.z}, {lo.x, height, lo.z}, {-1, 0, 0}, size.y, height, false);
    quad({lo.x, height, hi.z}, {hi.x, height, hi.z}, {hi.x, height, lo.z}, {lo.x, height, lo.z}, kUp, size.x, size.y, true);
}

struct Node {
    glm::vec2 p{0.0f};
    std::string name;
    bool gate = false;      // poarta: aici apar si dispar vehiculele
    bool signal = false;    // intersectie cu semafoare (altfel: prioritate de dreapta)
    std::vector<int> in, out; // benzile care intra / ies
    int phase = 0;          // semaforul: banda de intrare care are verde (indice in 'in')
    int state = 0;          // 0 verde, 1 galben, 2 rosu peste tot
    float timer = 0.0f;
};

struct Road {
    int a = 0, b = 0;
    std::vector<glm::vec2> line; // axul drumului, de la nodul a la nodul b
};

struct Lane {
    int road = 0, from = 0, to = 0;
    Path path;
    glm::vec2 endDir{0.0f}; // directia de mers la linia de oprire
};

struct Connector {         // traiectoria printr-o intersectie: de pe o banda pe alta
    int node = 0, in = 0, out = 0;
    int turn = 0;          // 0 inainte, 1 dreapta, -1 stanga, 2 intoarcere
    float speed = 10.0f;   // viteza maxima in viraj
    Path path;
};

enum class Algo { AStar = 0, Dijkstra = 1, BFS = 2 };
enum class State { Free, Following, Red, Yield, Busy, Full };

struct Vehicle {
    int id = 0;
    bool van = false;
    glm::vec4 color{1.0f};
    float length = 4.4f, maxSpeed = 13.9f, accel = 1.8f, decel = 3.0f;
    std::vector<int> route;  // piesele: banda, conexiune, banda, ...
    std::vector<int> nodes;  // nodurile rutei (pentru afisare)
    int idx = 0;             // piesa curenta
    float s = 0.0f;          // pozitia centrului pe piesa (m)
    float v = 0.0f, acc = 0.0f;
    int dest = 0;
    int reserved = -1;       // conexiunea rezervata (intersectia urmatoare)
    float stopGap = 1e9f;    // distanta botului pana la linia de oprire
    float waitStop = 0.0f;   // de cat timp sta pe loc
    float waitTotal = 0.0f, startTime = 0.0f, distance = 0.0f;
    bool honked = false;
    State state = State::Free;
    glm::vec3 position{0.0f}, forward{0.0f, 0.0f, -1.0f};
    glm::mat4 Matrix() const
    {
        const glm::vec3 right = glm::normalize(glm::cross(forward, kUp));
        return Basis(right, kUp, -forward, position);
    }
};

} // namespace

class TrafficApp : public Application {
public:
    TrafficApp() : Application({.title = "Proiect 25 - Simulator de trafic"}) {}

private:
    // ---------------------------------------------------------------------------------------------
    // Reteaua de drumuri (graful): nodurile, drumurile, benzile, conexiunile si conflictele (gata)

    int AddNode(glm::vec2 p, const char* name, bool gate, bool signal)
    {
        Node n;
        n.p = p;
        n.name = name;
        n.gate = gate;
        n.signal = signal;
        nodes.push_back(n);
        return static_cast<int>(nodes.size()) - 1;
    }

    void AddStraight(int a, int b)
    {
        Road r{a, b, {}};
        const glm::vec2 pa = nodes[a].p, pb = nodes[b].p;
        const int steps = std::max(1, static_cast<int>(glm::distance(pa, pb) / 5.0f));
        for (int i = 0; i <= steps; ++i) r.line.push_back(glm::mix(pa, pb, static_cast<float>(i) / static_cast<float>(steps)));
        roads.push_back(r);
    }

    // Drum curb: pleaca din a pe verticala, coteste cu raza R in coltul K = (a.x, b.y), ajunge in b
    // pe orizontala.
    void AddCurve(int a, int b, float radius)
    {
        Road r{a, b, {}};
        const glm::vec2 pa = nodes[a].p, pb = nodes[b].p, k(pa.x, pb.y);
        const glm::vec2 da = glm::normalize(pa - k), db = glm::normalize(pb - k);
        const glm::vec2 a1 = k + da * radius, b1 = k + db * radius, center = k + (da + db) * radius;
        const int s1 = static_cast<int>(glm::distance(pa, a1) / 5.0f);
        for (int i = 0; i < s1; ++i) r.line.push_back(glm::mix(pa, a1, static_cast<float>(i) / static_cast<float>(s1)));
        float t0 = std::atan2(a1.y - center.y, a1.x - center.x), t1 = std::atan2(b1.y - center.y, b1.x - center.x);
        if (t1 - t0 > glm::pi<float>()) t1 -= glm::two_pi<float>();
        if (t0 - t1 > glm::pi<float>()) t1 += glm::two_pi<float>();
        for (int i = 0; i < 16; ++i) {
            const float t = glm::mix(t0, t1, static_cast<float>(i) / 16.0f);
            r.line.push_back(center + glm::vec2(std::cos(t), std::sin(t)) * radius);
        }
        const int s2 = static_cast<int>(glm::distance(b1, pb) / 5.0f);
        for (int i = 0; i <= s2; ++i) r.line.push_back(glm::mix(b1, pb, static_cast<float>(i) / static_cast<float>(s2)));
        roads.push_back(r);
    }

    static Path ToPath(const std::vector<glm::vec2>& line)
    {
        Path p;
        for (const auto& q : line) p.points.push_back({q.x, 0.0f, q.y});
        p.Finish();
        return p;
    }

    void BuildNetwork()
    {
        const int c = AddNode({0.0f, 0.0f}, "Centru", false, true);
        const int n = AddNode({0.0f, -130.0f}, "Nord", false, true);
        const int s = AddNode({0.0f, 130.0f}, "Sud", false, true);
        const int w = AddNode({-130.0f, 0.0f}, "Vest", false, false);
        const int e = AddNode({130.0f, 0.0f}, "Est", false, false);
        const int gw = AddNode({-280.0f, 0.0f}, "Poarta Vest", true, false);
        const int ge = AddNode({280.0f, 0.0f}, "Poarta Est", true, false);
        const int gn = AddNode({0.0f, -280.0f}, "Poarta Nord", true, false);
        const int gs = AddNode({0.0f, 280.0f}, "Poarta Sud", true, false);
        for (int g : {gw, ge, gn, gs}) gates.push_back(g);
        AddStraight(c, n);
        AddStraight(c, s);
        AddStraight(c, w);
        AddStraight(c, e);
        AddStraight(w, gw);
        AddStraight(e, ge);
        AddStraight(n, gn);
        AddStraight(s, gs);
        AddCurve(w, n, 60.0f);
        AddCurve(e, n, 60.0f);
        AddCurve(w, s, 60.0f);
        AddCurve(e, s, 60.0f);

        // Benzile: cate una pe sens, la dreapta axului (circulatia pe dreapta), taiate la liniile de oprire.
        for (std::size_t r = 0; r < roads.size(); ++r) {
            for (int dir = 0; dir < 2; ++dir) {
                Lane lane;
                lane.road = static_cast<int>(r);
                lane.from = dir == 0 ? roads[r].a : roads[r].b;
                lane.to = dir == 0 ? roads[r].b : roads[r].a;
                std::vector<glm::vec2> line = roads[r].line;
                if (dir == 1) std::reverse(line.begin(), line.end());
                line = OffsetLine(line, kLaneOffset);
                line = TrimLine(line, nodes[lane.from].gate ? kGateTrim : kStop, nodes[lane.to].gate ? kGateTrim : kStop);
                lane.endDir = glm::normalize(line.back() - line[line.size() - 2]);
                lane.path = ToPath(line);
                const int id = static_cast<int>(lanes.size());
                lanes.push_back(lane);
                nodes[lane.from].out.push_back(id);
                nodes[lane.to].in.push_back(id);
            }
        }
        // ordinea fazelor semaforului: in sensul acelor de ceasornic
        for (auto& node : nodes) {
            std::sort(node.in.begin(), node.in.end(), [&](int a, int b) {
                const glm::vec2 da = lanes[a].endDir, db = lanes[b].endDir;
                return std::atan2(da.y, da.x) < std::atan2(db.y, db.x);
            });
        }

        // Conexiunile din intersectii: curbe Bezier de la capatul fiecarei benzi care intra la inceputul
        // fiecarei benzi care iese (fara intoarcere); la porti doar intoarcerea.
        for (std::size_t ni = 0; ni < nodes.size(); ++ni) {
            const Node& node = nodes[ni];
            for (int li : node.in) {
                for (int lo : node.out) {
                    const bool uturn = lanes[li].road == lanes[lo].road;
                    if (uturn != node.gate) continue;
                    Connector cn;
                    cn.node = static_cast<int>(ni);
                    cn.in = li;
                    cn.out = lo;
                    const glm::vec3 p0 = lanes[li].path.points.back(), p3 = lanes[lo].path.points.front();
                    const glm::vec3 d0 = lanes[li].path.DirAt(lanes[li].path.Length()), d3 = lanes[lo].path.DirAt(0.0f);
                    const float k = std::max(glm::distance(p0, p3) * 0.42f, uturn ? 6.0f : 3.0f);
                    const glm::vec3 p1 = p0 + d0 * k, p2 = p3 - d3 * k;
                    for (int i = 0; i <= 20; ++i) {
                        const float t = static_cast<float>(i) / 20.0f, u = 1.0f - t;
                        cn.path.points.push_back(u * u * u * p0 + 3.0f * u * u * t * p1 + 3.0f * u * t * t * p2 + t * t * t * p3);
                    }
                    cn.path.Finish();
                    const float cross = d0.x * d3.z - d0.z * d3.x;
                    cn.turn = uturn ? 2 : (std::abs(cross) < 0.3f ? 0 : (cross > 0.0f ? 1 : -1));
                    cn.speed = cn.turn == 0 ? 12.0f : (cn.turn == 1 ? 5.5f : (cn.turn == -1 ? 7.5f : 3.5f));
                    connectorOf[{li, lo}] = static_cast<int>(connectors.size());
                    connectors.push_back(cn);
                }
            }
        }
        // Conflictele: doua traiectorii din aceeasi intersectie, de pe benzi diferite, care trec la mai
        // putin de 2.3 m una de alta (se intersecteaza sau se unesc pe aceeasi banda de iesire).
        const std::size_t nc = connectors.size();
        conflicts.assign(nc * nc, 0);
        for (std::size_t a = 0; a < nc; ++a) {
            for (std::size_t b = a + 1; b < nc; ++b) {
                const Connector &ca = connectors[a], &cb = connectors[b];
                if (ca.node != cb.node || ca.in == cb.in) continue;
                bool hit = ca.out == cb.out;
                for (const auto& p : ca.path.points) {
                    for (const auto& q : cb.path.points) hit = hit || glm::distance(p, q) < 2.3f;
                }
                conflicts[a * nc + b] = conflicts[b * nc + a] = hit ? 1 : 0;
            }
        }
    }

    int PieceCount() const { return static_cast<int>(lanes.size() + connectors.size()); }
    bool IsConnector(int piece) const { return piece >= static_cast<int>(lanes.size()); }
    int ConnectorIndex(int piece) const { return piece - static_cast<int>(lanes.size()); }
    const Path& PiecePath(int piece) const { return IsConnector(piece) ? connectors[static_cast<std::size_t>(ConnectorIndex(piece))].path : lanes[static_cast<std::size_t>(piece)].path; }
    bool Conflict(int a, int b) const { return conflicts[static_cast<std::size_t>(a) * connectors.size() + static_cast<std::size_t>(b)] != 0; }

    // ---------------------------------------------------------------------------------------------
    // Planificarea rutei

    std::vector<int> FindRoute(int from, int to, int& explored)
    {
        // TODO (cerinta 1): ruta cea mai buna de la nodul 'from' la nodul 'to', ca lista de benzi
        // (lanes[l].from -> lanes[l].to), cu A* (euristica: distanta in linie dreapta / kRefSpeed),
        // Dijkstra sau BFS, la alegere din interfata (1 / 2 / 3). Costul unei benzi: timpul de parcurgere
        // (lungimea / kRefSpeed). Portile (nodes[n].gate) nu se traverseaza, doar se pleaca / ajunge in ele.
        // 'explored' = cate noduri a scos algoritmul din coada (comparati A* cu Dijkstra).
        // Deocamdata: un drum la intamplare (o banda iesita la intamplare, pana ajunge sau se rataceste).
        std::vector<int> route;
        explored = 0;
        int u = from;
        for (int step = 0; step < 12 && u != to; ++step) {
            std::vector<int> options;
            for (int l : nodes[static_cast<std::size_t>(u)].out) {
                const int v = lanes[static_cast<std::size_t>(l)].to;
                const bool back = !route.empty() && lanes[static_cast<std::size_t>(l)].road == lanes[static_cast<std::size_t>(route.back())].road;
                if (!back && (v == to || !nodes[static_cast<std::size_t>(v)].gate)) options.push_back(l);
            }
            if (options.empty()) return {};
            const int l = options[static_cast<std::size_t>(Random01(rng) * (static_cast<float>(options.size()) - 0.001f))];
            route.push_back(l);
            u = lanes[static_cast<std::size_t>(l)].to;
            ++explored;
        }
        return u == to ? route : std::vector<int>{};
    }

    // Benzile rutei -> piesele (banda, conexiunea dintre benzi, banda, ...).
    void AppendPieces(Vehicle& v, const std::vector<int>& laneRoute)
    {
        for (std::size_t i = 0; i < laneRoute.size(); ++i) {
            if (i > 0) v.route.push_back(static_cast<int>(lanes.size()) + connectorOf.at({laneRoute[i - 1], laneRoute[i]}));
            v.route.push_back(laneRoute[i]);
            v.nodes.push_back(lanes[static_cast<std::size_t>(laneRoute[i])].to);
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Vehiculele (aparitia, destinatia, sosirea)

    void TrySpawn()
    {
        const int g = gates[static_cast<std::size_t>(Random01(rng) * 3.999f)];
        const int startLane = nodes[static_cast<std::size_t>(g)].out[0];
        for (const auto& o : vehicles) {
            if (o.route[static_cast<std::size_t>(o.idx)] == startLane && o.s < 16.0f) return; // inceputul benzii e ocupat
        }
        int dest = g;
        while (dest == g) dest = gates[static_cast<std::size_t>(Random01(rng) * 3.999f)];
        int explored = 0;
        const std::vector<int> laneRoute = FindRoute(g, dest, explored);
        if (laneRoute.empty()) return;
        Vehicle v;
        v.id = nextId++;
        v.van = Random01(rng) < 0.25f;
        v.length = v.van ? 5.2f : 4.4f;
        v.maxSpeed = (v.van ? 12.0f : 13.9f) * (0.9f + 0.2f * Random01(rng));
        v.accel = v.van ? 1.4f : 1.9f;
        static const glm::vec4 kPaint[] = {{0.75f, 0.1f, 0.1f, 1}, {0.1f, 0.25f, 0.6f, 1}, {0.9f, 0.9f, 0.88f, 1}, {0.15f, 0.15f, 0.17f, 1}, {0.6f, 0.62f, 0.65f, 1}, {0.95f, 0.7f, 0.1f, 1}, {0.2f, 0.45f, 0.3f, 1}};
        v.color = v.van ? glm::vec4(0.92f, 0.92f, 0.9f, 1.0f) : kPaint[static_cast<int>(Random01(rng) * 6.999f)];
        v.nodes.push_back(g);
        AppendPieces(v, laneRoute);
        v.dest = dest;
        v.s = v.length * 0.5f;
        v.v = 8.0f;
        v.startTime = simTime;
        exploredSum += explored;
        ++routesPlanned;
        vehicles.push_back(v);
        Place(vehicles.back());
    }

    void FinishTrip(const Vehicle& v)
    {
        ++trips;
        tripTimeSum += simTime - v.startTime;
        tripWaitSum += v.waitTotal;
        tripDistanceSum += v.distance;
    }

    // La destinatie: dispare, sau (optiune) primeste o destinatie noua si se intoarce la poarta.
    // ---------------------------------------------------------------------------------------------
    // Regulile de circulatie

    // Accelerarea vehiculului i. 'occupants[piesa]' = vehiculele aflate pe acea piesa (banda sau conexiune).
    void Decide(std::size_t i, const std::vector<std::vector<int>>& occupants)
    {
        Vehicle& v = vehicles[i];
        (void)occupants;
        float v0 = v.maxSpeed;
        if (IsConnector(v.route[static_cast<std::size_t>(v.idx)])) v0 = connectors[static_cast<std::size_t>(ConnectorIndex(v.route[static_cast<std::size_t>(v.idx)]))].speed;
        // TODO (cerinta 2): urmarirea si frana. Cautati vehiculul din fata de-a lungul rutei (piesele
        // v.route[v.idx], v.route[v.idx + 1], ...: pe piesa curenta doar cele cu s mai mare) si distanta
        // libera pana la el (gap = distanta dintre centre - (lungimi) / 2). Acceleratia dupa modelul IDM:
        //   a = accel * (1 - (v / v0)^4 - (s* / gap)^2),  s* = kMinGap + v * kHeadway + v * dv / (2 sqrt(accel * decel))
        // (dv = v - viteza celui din fata). Incetiniti inainte de viraje (connectors[c].speed).
        // TODO (cerinta 3): semafoarele. Inainte de o intersectie cu semafor (nodes[n].signal), linia de oprire
        // (capatul benzii) e un obstacol oprit, pana cand banda primeste verde (nodes[n].in[nodes[n].phase]
        // == banda si state == 0). La galben opreste doar daca mai poate frana (v^2 / (2 * 4) < distanta).
        // TODO (cerinta 4): intersectiile fara semafor: prioritate de dreapta; rezervarea intersectiei
        // (v.reserved = conexiunea): nu intrati daca un vehicul a rezervat o conexiune in conflict cu a voastra
        // (Conflict(c1, c2)) si nici daca pe banda de iesire nu e loc (nu blocati intersectia).
        // Deocamdata: fiecare merge cu viteza lui, prin ceilalti si pe rosu.
        v.acc = v.v < v0 ? v.accel : -v.decel;
        v.state = State::Free;
    }

    void UpdateSignals(float h)
    {
        for (auto& n : nodes) {
            if (!n.signal) continue;
            n.timer += h;
            if (n.state == 0 && n.timer > kGreen) n.state = 1, n.timer = 0.0f;
            else if (n.state == 1 && n.timer > kYellow) n.state = 2, n.timer = 0.0f;
            else if (n.state == 2 && n.timer > kAllRed) n.phase = (n.phase + 1) % static_cast<int>(n.in.size()), n.state = 0, n.timer = 0.0f;
        }
    }

    void Place(Vehicle& v) const
    {
        const Path& p = PiecePath(v.route[static_cast<std::size_t>(v.idx)]);
        v.position = p.At(v.s) + glm::vec3(0.0f, 0.02f, 0.0f);
        v.forward = p.DirAt(v.s);
    }

    // Un pas al simularii (h secunde simulate).
    void Step(float h)
    {
        simTime += h;
        UpdateSignals(h);
        std::vector<std::vector<int>> occupants(static_cast<std::size_t>(PieceCount()));
        for (std::size_t i = 0; i < vehicles.size(); ++i) occupants[static_cast<std::size_t>(vehicles[i].route[static_cast<std::size_t>(vehicles[i].idx)])].push_back(static_cast<int>(i));
        for (std::size_t i = 0; i < vehicles.size(); ++i) Decide(i, occupants);

        std::vector<Vehicle> kept;
        for (auto& v : vehicles) {
            v.v = glm::clamp(v.v + v.acc * h, 0.0f, std::max(v.v, v.maxSpeed));
            v.s += v.v * h;
            v.distance += v.v * h;
            if (v.v < 0.5f) v.waitTotal += h;
            while (v.idx + 1 < static_cast<int>(v.route.size()) && v.s > PiecePath(v.route[static_cast<std::size_t>(v.idx)]).Length()) {
                v.s -= PiecePath(v.route[static_cast<std::size_t>(v.idx)]).Length();
                if (IsConnector(v.route[static_cast<std::size_t>(v.idx)])) v.reserved = -1; // a iesit din intersectie
                ++v.idx;
            }
            const bool last = v.idx + 1 == static_cast<int>(v.route.size());
            if (last && PiecePath(v.route[static_cast<std::size_t>(v.idx)]).Length() - v.s < v.length * 0.5f + 0.5f) {
                FinishTrip(v); // a ajuns la destinatie: dispare
                if (v.id == selectedId) selectedId = -1;
                continue;
            }
            Place(v);
            kept.push_back(std::move(v));
        }
        vehicles = std::move(kept);
        spawnTimer += h;
        if (spawnTimer > 0.6f && static_cast<int>(vehicles.size()) < targetVehicles) {
            spawnTimer = 0.0f;
            TrySpawn();
        }
    }

    // ---------------------------------------------------------------------------------------------
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(25, 256);

        atlas = LoadTexture(Asset("vehicule.png"));
        asphalt = LoadTexture(Asset("asfalt.png"));
        crossing = LoadTexture(Asset("intersectie.png"));
        grass = LoadTexture(Asset("iarba.png"));
        facade = LoadTexture(Asset("fatada.png"));
        carMesh.emplace(LoadObj(Asset("masina.obj")));
        vanMesh.emplace(LoadObj(Asset("duba.obj")));
        signalMesh.emplace(LoadObj(Asset("semafor.obj")));
        lampMesh.emplace(LoadObj(Asset("felinar.obj")));
        treeMesh.emplace(LoadObj(Asset("copac.obj")));
        carInstances.Attach(*carMesh);
        vanInstances.Attach(*vanMesh);
        signalInstances.Attach(*signalMesh);
        lampInstances.Attach(*lampMesh);
        treeInstances.Attach(*treeMesh);
        bulb.emplace(geometry::Sphere(0.15f, 10, 6));
        brakeCube.emplace(geometry::Box(1.0f, 1.0f, 1.0f));
        brakeInstances.Attach(*brakeCube);
        ground.emplace(geometry::Grid(1000.0f, 1000.0f, 4, 4));

        BuildNetwork();
        BuildCity();

        camera.farPlane = 1400.0f;
        camera.nearPlane = 0.2f;
        camera.SetPosition({-60.0f, 140.0f, 250.0f});
        camera.LookAt({0.0f, 0.0f, 30.0f});
        rig.mode = CameraRig::Mode::Free;
        rig.distance = 11.0f;
        rig.height = 4.0f;
        rig.smoothing = 5.0f;
        rig.cockpitOffset = {-0.35f, 1.2f, -0.1f}; // locul soferului
        rig.controller.moveSpeed = 60.0f;
        rig.ground = [](float, float) { return 0.0f; };
        rig.clearance = 0.8f;
        glEnable(GL_DEPTH_TEST);
    }

    // Orasul: drumurile si trotuarele (un singur mesh fiecare), intersectiile, cladirile (un mesh cu
    // culorile in varfuri), copacii, felinarele si semafoarele (instantiate).
    void BuildCity()
    {
        MeshData roadData, walkData, boxData;
        for (const auto& r : roads) {
            const std::vector<glm::vec2> line = TrimLine(r.line, nodes[static_cast<std::size_t>(r.a)].gate ? 0.0f : kBox, nodes[static_cast<std::size_t>(r.b)].gate ? 0.0f : kBox);
            AddRibbon(roadData, line, kRoadWidth, 0.02f, 8.0f);
            for (float side : {-1.0f, 1.0f}) {
                AddRibbon(walkData, OffsetLine(TrimLine(r.line, nodes[static_cast<std::size_t>(r.a)].gate ? 0.0f : kBox + 1.0f, nodes[static_cast<std::size_t>(r.b)].gate ? 0.0f : kBox + 1.0f), side * (kRoadWidth * 0.5f + 1.3f)), 2.6f, 0.12f, 4.0f);
            }
        }
        for (const auto& n : nodes) {
            if (!n.gate) AddSquare(boxData, n.p, kBox, 0.025f);
        }
        roadMesh.emplace(roadData);
        walkMesh.emplace(walkData);
        boxMesh.emplace(boxData);

        auto nearRoad = [&](glm::vec2 p, float margin) {
            for (const auto& r : roads) {
                if (DistanceToLine(p, r.line) < margin) return true;
            }
            return false;
        };
        // cladirile: pe o grila de 24 m, la distanta de drumuri; mai inalte spre centru
        MeshData buildings;
        std::vector<glm::vec4> rects; // centru, jumatati
        std::uint32_t r = 77;
        const glm::vec4 kWalls[] = {{0.95f, 0.88f, 0.78f, 1}, {0.85f, 0.85f, 0.88f, 1}, {0.92f, 0.78f, 0.7f, 1}, {0.8f, 0.86f, 0.8f, 1}, {0.98f, 0.95f, 0.9f, 1}, {0.75f, 0.72f, 0.7f, 1}};
        for (float z = -276.0f; z <= 276.0f; z += 24.0f) {
            for (float x = -276.0f; x <= 276.0f; x += 24.0f) {
                const glm::vec2 c(x + (Random01(r) - 0.5f) * 6.0f, z + (Random01(r) - 0.5f) * 6.0f);
                const glm::vec2 size(10.0f + 8.0f * Random01(r), 10.0f + 8.0f * Random01(r));
                if (c.x > 20.0f && c.x < 120.0f && c.y > 20.0f && c.y < 120.0f) continue; // parcul
                if (nearRoad(c, glm::length(size) * 0.5f + 6.0f) || Random01(r) < 0.12f) continue;
                const float d = glm::length(c);
                const float floors = std::floor(2.0f + Random01(r) * 3.0f + std::max(0.0f, 180.0f - d) / 30.0f);
                AddBuilding(buildings, c, size, floors * 3.0f, kWalls[static_cast<int>(Random01(r) * 5.999f)]);
                rects.push_back({c.x, c.y, size.x * 0.5f, size.y * 0.5f});
            }
        }
        buildingMesh.emplace(buildings);
        // copacii: in parc mai desi, in rest pe locurile ramase libere
        std::vector<glm::mat4> trees;
        std::vector<glm::vec4> greens;
        for (int k = 0; k < 900; ++k) {
            const bool park = k < 220;
            const glm::vec2 p = park ? glm::vec2(25.0f + 90.0f * Random01(r), 25.0f + 90.0f * Random01(r)) : glm::vec2((Random01(r) - 0.5f) * 600.0f, (Random01(r) - 0.5f) * 600.0f);
            if (nearRoad(p, 8.0f)) continue;
            bool inside = false;
            for (const auto& b : rects) inside = inside || (std::abs(p.x - b.x) < b.z + 2.5f && std::abs(p.y - b.y) < b.w + 2.5f);
            if (inside) continue;
            trees.push_back(glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), {p.x, 0.0f, p.y}), Random01(r) * 6.28f, kUp), glm::vec3(0.8f + 0.6f * Random01(r))));
            greens.push_back({0.25f + 0.2f * Random01(r), 0.45f + 0.2f * Random01(r), 0.18f + 0.1f * Random01(r), 1.0f});
        }
        treeInstances.Set(trees, greens);

        // felinarele: din 36 in 36 m pe marginea drumurilor, cu globul spre drum
        std::vector<glm::mat4> lamps;
        for (const auto& road : roads) {
            const Path p = ToPath(OffsetLine(road.line, kRoadWidth * 0.5f + 1.6f));
            for (float s = 18.0f; s < p.Length() - 10.0f; s += 36.0f) {
                const glm::vec3 pos = p.At(s);
                bool nearNode = false;
                for (const auto& n : nodes) nearNode = nearNode || glm::distance(glm::vec2(pos.x, pos.z), n.p) < 18.0f;
                if (nearNode) continue;
                const glm::vec3 d = p.DirAt(s);
                const glm::vec3 toRoad = -glm::normalize(glm::cross(d, kUp));
                lamps.push_back(Basis(glm::cross(kUp, toRoad), kUp, toRoad, pos));
                lampLights.push_back(pos + toRoad * 1.2f + kUp * 6.2f);
            }
        }
        lampInstances.Set(lamps);

        // semafoarele: unul la fiecare intrare intr-o intersectie cu semafoare, pe dreapta, la linia de oprire
        std::vector<glm::mat4> signals;
        for (std::size_t ni = 0; ni < nodes.size(); ++ni) {
            if (!nodes[ni].signal) continue;
            for (int l : nodes[ni].in) {
                const glm::vec2 d = lanes[static_cast<std::size_t>(l)].endDir, rr = RightOf(d);
                const glm::vec3 end = lanes[static_cast<std::size_t>(l)].path.points.back();
                const glm::vec3 pos = end + glm::vec3(rr.x, 0.0f, rr.y) * 3.3f + glm::vec3(d.x, 0.0f, d.y) * 0.6f;
                // baza semaforului: X = spre soferi (-d), Y = sus, Z = bratul spre banda (-dreapta)
                const glm::mat4 m = Basis({-d.x, 0.0f, -d.y}, kUp, {-rr.x, 0.0f, -rr.y}, pos);
                signals.push_back(m);
                signalHeads.push_back({static_cast<int>(ni), l, m});
            }
        }
        signalInstances.Set(signals);
    }

    // ---------------------------------------------------------------------------------------------
    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.05f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_G)) showGraph = !showGraph;
            if (in.WasKeyPressed(GLFW_KEY_N)) hours = hours > 7.0f && hours < 19.0f ? 21.5f : 11.0f;
            if (in.WasKeyPressed(GLFW_KEY_F) && !vehicles.empty()) {
                selectedId = vehicles[static_cast<std::size_t>(Random01(rng) * static_cast<float>(vehicles.size() - 1))].id;
                rig.mode = CameraRig::Mode::Follow;
                rig.Snap();
            }
            if (in.WasKeyPressed(GLFW_KEY_X)) selectedId = -1;
            // TODO (cerinta 5): controlul simularii: Spatiu = start / pauza, R = reset (fara vehicule, statisticile
            // la zero, semafoarele la faza 0), + / - = viteza simularii (si butoanele / slider-ul din OnGui).
        }
        // pasi fixi de cel mult 50 ms
        float left = dt;
        while (left > 1e-4f) {
            const float h = std::min(left, 0.05f);
            Step(h);
            left -= h;
        }
        const Vehicle* sel = Selected();
        if (!sel && rig.mode != CameraRig::Mode::Free) rig.mode = CameraRig::Mode::Free;
        rig.Update(in, dt, sel ? sel->Matrix() : glm::mat4(1.0f));
    }

    const Vehicle* Selected() const
    {
        for (const auto& v : vehicles) {
            if (v.id == selectedId) return &v;
        }
        return nullptr;
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea

    void UpdateInstances()
    {
        std::vector<glm::mat4> cars, vans, brakes;
        std::vector<glm::vec4> carColors, vanColors;
        for (const auto& v : vehicles) {
            const glm::mat4 m = v.Matrix();
            (v.van ? vans : cars).push_back(m);
            (v.van ? vanColors : carColors).push_back(v.color);
            const float rear = v.van ? 2.57f : 2.24f, y = v.van ? 0.95f : 0.72f;
            if (v.acc < -0.8f || v.v < 0.3f) { // stopurile (franare sau oprit)
                for (float x : {-0.6f, 0.6f}) brakes.push_back(glm::scale(m * glm::translate(glm::mat4(1.0f), {x, y, rear}), {0.42f, 0.16f, 0.05f}));
            }
        }
        carInstances.Set(cars, carColors);
        vanInstances.Set(vans, vanColors);
        brakeInstances.Set(brakes);
    }

    void DrawScene()
    {
        const Material paint{.texture = &atlas, .shininess = 64.0f, .specular = 0.8f, .vertexColor = true};
        lit.Draw(*ground, glm::translate(glm::mat4(1.0f), {0.0f, -0.03f, 0.0f}), Material{.texture = &grass, .uvScale = glm::vec2(125.0f), .specular = 0.0f});
        lit.Draw(*walkMesh, glm::mat4(1.0f), Material{.color = {0.62f, 0.6f, 0.58f, 1.0f}, .specular = 0.05f});
        lit.Draw(*roadMesh, glm::mat4(1.0f), Material{.texture = &asphalt, .specular = 0.15f});
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-1.0f, -2.0f);
        lit.Draw(*boxMesh, glm::mat4(1.0f), Material{.texture = &crossing, .specular = 0.15f});
        glDisable(GL_POLYGON_OFFSET_FILL);
        lit.Draw(*buildingMesh, glm::mat4(1.0f), Material{.texture = &facade, .shininess = 16.0f, .specular = 0.2f, .vertexColor = true});
        lit.DrawInstanced(*treeMesh, treeInstances, Material{.texture = &atlas, .specular = 0.05f, .vertexColor = true});
        lit.DrawInstanced(*lampMesh, lampInstances, Material{.texture = &atlas});
        lit.DrawInstanced(*signalMesh, signalInstances, Material{.texture = &atlas, .specular = 0.3f});
        if (carInstances.Count() > 0) lit.DrawInstanced(*carMesh, carInstances, paint);
        if (vanInstances.Count() > 0) lit.DrawInstanced(*vanMesh, vanInstances, paint);
        if (brakeInstances.Count() > 0) lit.DrawInstanced(*brakeCube, brakeInstances, Material{.color = {1.0f, 0.1f, 0.05f, 1.0f}, .emissive = {2.5f, 0.15f, 0.05f}, .unlit = true});

        // becurile semafoarelor: rosu sus, galben, verde jos
        for (const auto& head : signalHeads) {
            const Node& n = nodes[static_cast<std::size_t>(head.node)];
            const bool mine = n.in[static_cast<std::size_t>(n.phase)] == head.lane;
            const int lit3 = !mine || n.state == 2 ? 0 : (n.state == 1 ? 1 : 2);
            const glm::vec3 colors[] = {{1.0f, 0.08f, 0.05f}, {1.0f, 0.65f, 0.05f}, {0.1f, 1.0f, 0.35f}};
            for (int k = 0; k < 3; ++k) {
                const glm::mat4 m = head.matrix * glm::translate(glm::mat4(1.0f), {0.22f, 4.95f - 0.4f * static_cast<float>(k), 2.9f});
                const bool on = k == lit3;
                lit.Draw(*bulb, m, Material{.color = glm::vec4(colors[k] * (on ? 1.0f : 0.15f), 1.0f), .emissive = on ? colors[k] * 3.0f : glm::vec3(0.0f), .unlit = on});
            }
        }
        if (showGraph) DrawGraph();
    }

    // Graful: benzile (albastru), conexiunile (portocaliu; rosu cele rezervate acum), ca linii.
    void DrawGraph()
    {
        MeshData lines;
        auto add = [&](const Path& p, glm::vec4 color) {
            for (std::size_t i = 1; i < p.points.size(); ++i) {
                for (const auto& q : {p.points[i - 1], p.points[i]}) {
                    Vertex v;
                    v.position = q + glm::vec3(0.0f, 0.35f, 0.0f);
                    v.color = color;
                    lines.indices.push_back(static_cast<std::uint32_t>(lines.vertices.size()));
                    lines.vertices.push_back(v);
                }
            }
        };
        for (const auto& l : lanes) add(l.path, {0.2f, 0.5f, 1.0f, 1.0f});
        std::vector<char> busy(connectors.size(), 0);
        for (const auto& v : vehicles) {
            if (v.reserved >= 0) busy[static_cast<std::size_t>(v.reserved)] = 1;
        }
        for (std::size_t c = 0; c < connectors.size(); ++c) add(connectors[c].path, busy[c] ? glm::vec4(1.0f, 0.1f, 0.1f, 1.0f) : glm::vec4(1.0f, 0.6f, 0.1f, 1.0f));
        const Mesh mesh(lines, GL_LINES);
        glDisable(GL_DEPTH_TEST);
        lit.Draw(mesh, glm::mat4(1.0f), Material{.color = glm::vec4(1.0f), .emissive = glm::vec3(0.4f), .vertexColor = true, .unlit = true});
        glEnable(GL_DEPTH_TEST);
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = DayNight(hours, 0.0011f);
        UpdateInstances();
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights(LightSet{});
        frame->Upload();

        glViewport(0, 0, Width(), Height());
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawScene();
        sky.Draw(env, t, 0.4f);
    }

    void OnGui() override
    {
        char line[160];
        std::snprintf(line, sizeof line, "vehicule: %d   curse terminate: %d   ora %02d:%02d   camera: %s", static_cast<int>(vehicles.size()), trips, static_cast<int>(hours),
                      static_cast<int>(std::fmod(hours, 1.0f) * 60.0f), rig.ModeName());
        Hud("Proiect 25 - Simulator de trafic", {"G: graful (benzile si conexiunile)   N: zi / noapte   F: urmareste un vehicul   X: renunta   C: camera", line});
        // TODO (cerinta 5): fereastra "Simulare": Start / Pauza, Reset, viteza simularii (slider), numarul de
        // vehicule (targetVehicles), algoritmul rutei; panoul de statistici: numarul de vehicule, cursele
        // terminate, timpul mediu pe cursa, asteptarea medie in intersectii (v.waitTotal), viteza medie.
    }

    struct SignalHead {
        int node = 0, lane = 0;
        glm::mat4 matrix{1.0f};
    };

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    gl::Texture2D atlas, asphalt, crossing, grass, facade;
    std::optional<Mesh> carMesh, vanMesh, signalMesh, lampMesh, treeMesh, bulb, brakeCube;
    std::optional<Mesh> ground, roadMesh, walkMesh, boxMesh, buildingMesh;
    InstanceBuffer carInstances, vanInstances, signalInstances, lampInstances, treeInstances, brakeInstances;

    std::vector<Node> nodes;
    std::vector<Road> roads;
    std::vector<Lane> lanes;
    std::vector<Connector> connectors;
    std::map<std::pair<int, int>, int> connectorOf;
    std::vector<char> conflicts;
    std::vector<int> gates;
    std::vector<glm::vec3> lampLights;
    std::vector<SignalHead> signalHeads;

    std::vector<Vehicle> vehicles;
    int nextId = 1;
    int selectedId = -1;
    int targetVehicles = 20;
    float simTime = 0.0f, hours = 11.0f, spawnTimer = 0.0f;
    bool showGraph = false;
    int trips = 0, routesPlanned = 0;
    long exploredSum = 0;
    float tripTimeSum = 0.0f, tripWaitSum = 0.0f, tripDistanceSum = 0.0f;
    std::uint32_t rng = 2525;
    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static TrafficApp app;
    return app.Run();
}
