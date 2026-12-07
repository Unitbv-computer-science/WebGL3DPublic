// Proiect 20 - Mini-joc multiplayer in arena (cod de baza)
//
// 2-4 roboti intr-o arena 3D, sincronizati prin WebSocket cu serverul Node din server/server.js (scris fara
// dependente: handshake-ul si cadrele WebSocket sunt deja facute). Fiecare client isi misca robotul local si trimite
// pozitia de 20 de ori pe secunda; serverul trimite tuturor instantanee (snapshot) cu starea camerei.
// Gata: arena, robotii, camera din spatele robotului, miscarea cu coliziuni, cerul, luminile, sunetele, legatura
// WebSocket (EM_JS) si jocul local, fara server: un "server" C++ in pagina (LocalServer), cu 3 boti, care trimite
// exact mesajele pe care trebuie sa le trimita server.js.
// De facut: serverul (cerinta 1, in server/server.js), trimiterea pozitiei si mesajele N / L / S (cerinta 2),
// interpolarea (cerinta 3) si umbrele (cerintele comune).

#include <proiect/Common.h>

#include <emscripten.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <deque>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace webgl3d;
using namespace webgl3d::proiect;

// ---------------------------------------------------------------------------------------------
// WebSocket-ul browserului (JavaScript, prin EM_JS): mesajele primite asteapta intr-o coada citita din C++.

EM_JS(void, JsWsOpen, (const char* url), {
    try {
        if (Module.ws) Module.ws.close();
        Module.wsInbox = [];
        Module.wsState = 0;
        var ws = new WebSocket(UTF8ToString(url));
        ws.onopen = function() { Module.wsState = 1; };
        ws.onclose = function() { Module.wsState = 3; };
        ws.onerror = function() { Module.wsState = 3; };
        ws.onmessage = function(e) { Module.wsInbox.push(String(e.data)); };
        Module.ws = ws;
    } catch (e) { Module.wsState = 3; }
});
EM_JS(int, JsWsState, (), { return Module.wsState | 0; }); // 0 se conecteaza, 1 deschis, 3 inchis / eroare
EM_JS(void, JsWsSend, (const char* text), {
    if (Module.ws && Module.wsState == 1) Module.ws.send(UTF8ToString(text));
});
EM_JS(int, JsWsPoll, (char* out, int max), {
    if (!Module.wsInbox || Module.wsInbox.length == 0) return -1;
    var b = new TextEncoder().encode(Module.wsInbox.shift());
    var n = Math.min(b.length, max - 1);
    HEAPU8.set(b.subarray(0, n), out);
    HEAPU8[out + n] = 0;
    return n;
});
EM_JS(void, JsWsClose, (), {
    if (Module.ws) Module.ws.close();
    Module.ws = null;
    Module.wsState = 0;
});
// Parametrul ?nume=valoare din adresa paginii ("" daca lipseste): ?server=ws://...&nume=Ana&camera=arena
EM_JS(void, JsQueryParam, (const char* key, char* out, int max), {
    var v = "";
    try { v = new URLSearchParams(window.location.search).get(UTF8ToString(key)) || ""; } catch (e) {}
    var b = new TextEncoder().encode(v);
    var n = Math.min(b.length, max - 1);
    HEAPU8.set(b.subarray(0, n), out);
    HEAPU8[out + n] = 0;
});
EM_JS(void, JsDefaultServer, (char* out, int max), {
    var host = window.location.hostname || "localhost";
    var b = new TextEncoder().encode("ws://" + host + ":8080");
    var n = Math.min(b.length, max - 1);
    HEAPU8.set(b.subarray(0, n), out);
    HEAPU8[out + n] = 0;
});

namespace {

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);
constexpr float kSpeed = 6.0f;        // m/s
constexpr float kRadius = 0.55f;      // raza robotului (coliziuni)
constexpr float kBulletSpeed = 32.0f; // la fel ca pe server
constexpr float kSendRate = 20.0f;    // pozitii trimise pe secunda
constexpr float kFireCooldown = 0.25f;
const glm::vec3 kColors[4] = {{0.95f, 0.28f, 0.22f}, {0.22f, 0.52f, 1.0f}, {0.30f, 0.85f, 0.35f}, {1.0f, 0.78f, 0.15f}};

std::vector<std::string> Split(const std::string& s)
{
    std::vector<std::string> out;
    std::istringstream in(s);
    std::string w;
    while (in >> w) out.push_back(w);
    return out;
}

float F(const std::vector<std::string>& p, std::size_t i) { return i < p.size() ? std::strtof(p[i].c_str(), nullptr) : 0.0f; }
int I(const std::vector<std::string>& p, std::size_t i) { return i < p.size() ? std::atoi(p[i].c_str()) : 0; }

std::string Format(const char* fmt, ...)
{
    char b[512];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    return b;
}

[[maybe_unused]] float AngleLerp(float a, float b, float t)
{
    float d = std::fmod(b - a + glm::pi<float>() * 3.0f, glm::two_pi<float>()) - glm::pi<float>();
    return a + d * t;
}

// ---------------------------------------------------------------------------------------------
// Harta arenei (assets/arena.txt, aceeasi pentru client si server)

struct Box {
    glm::vec2 center, half;
    float height;
};

struct Arena {
    float half = 22.0f;
    std::vector<Box> boxes;
    std::vector<glm::vec2> spawns;

    void Load(const std::string& path)
    {
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            const auto p = Split(line);
            if (p.empty()) continue;
            if (p[0] == "marime") half = F(p, 1);
            else if (p[0] == "box") boxes.push_back({{F(p, 1), F(p, 2)}, {F(p, 3) * 0.5f, F(p, 4) * 0.5f}, F(p, 5)});
            else if (p[0] == "spawn") spawns.push_back({F(p, 1), F(p, 2)});
        }
        if (spawns.empty()) spawns.push_back(glm::vec2(0.0f));
    }

    // Cercul de raza r din p, scos din obstacole si tinut in arena.
    glm::vec2 Resolve(glm::vec2 p, float r) const
    {
        for (int iter = 0; iter < 2; ++iter) {
            for (const Box& b : boxes) {
                const glm::vec2 q = glm::clamp(p, b.center - b.half, b.center + b.half);
                const glm::vec2 d = p - q;
                const float len = glm::length(d);
                if (len >= r) continue;
                if (len > 1e-4f) {
                    p = q + d / len * r;
                } else { // centrul in cutie: iesire pe axa cea mai apropiata
                    const glm::vec2 o = p - b.center;
                    const glm::vec2 pen = b.half - glm::abs(o);
                    if (pen.x < pen.y) p.x = b.center.x + (o.x < 0 ? -1.0f : 1.0f) * (b.half.x + r);
                    else p.y = b.center.y + (o.y < 0 ? -1.0f : 1.0f) * (b.half.y + r);
                }
            }
            p = glm::clamp(p, glm::vec2(-half + r), glm::vec2(half - r));
        }
        return p;
    }

    bool Blocked(glm::vec3 p) const
    {
        if (p.y < 0.0f || std::abs(p.x) > half || std::abs(p.z) > half) return true;
        for (const Box& b : boxes)
            if (std::abs(p.x - b.center.x) < b.half.x && std::abs(p.z - b.center.y) < b.half.y && p.y < b.height) return true;
        return false;
    }

    // Cat poate inainta o raza din a spre b fara sa intre intr-un obstacol (pentru camera).
    float Clear(glm::vec3 a, glm::vec3 b) const
    {
        const int n = 40;
        for (int i = 1; i <= n; ++i) {
            const float t = static_cast<float>(i) / n;
            if (Blocked(glm::mix(a, b, t))) return std::max(0.0f, static_cast<float>(i - 1) / n);
        }
        return 1.0f;
    }
};

// ---------------------------------------------------------------------------------------------
// Serverul local: aceeasi logica si aceleasi mesaje ca server.js, rulata in pagina (jocul fara retea, cu boti).

class LocalServer {
public:
    bool botsFire = true;

    void Reset(const Arena* a, int bots)
    {
        arena = a;
        players.clear();
        bullets.clear();
        clock = 0.0;
        nextBullet = 1;
        const char* names[] = {"Bot_Ana", "Bot_Radu", "Bot_Ioana"};
        for (int i = 0; i < bots; ++i) {
            P p;
            p.id = 100 + i;
            p.name = names[i % 3];
            p.color = i + 1;
            p.bot = true;
            Spawn(p);
            p.goal = RandomPoint();
            p.fireTimer = 1.0f + 0.5f * static_cast<float>(i);
            players.push_back(p);
        }
    }

    void Receive(const std::string& msg)
    {
        const auto p = Split(msg);
        if (p.empty()) return;
        if (p[0] == "Q") Out("Y local " + std::to_string(Count()));
        else if (p[0] == "J") Join(p.size() > 1 ? p[1] : "Jucator", p.size() > 3 && p[3] == "1");
        else if (p[0] == "P") {
            if (P* me = Find(1); me && !me->dead && !me->spectator) {
                me->pos = glm::vec3(F(p, 1), F(p, 2), F(p, 3));
                me->yaw = F(p, 4);
                me->pitch = F(p, 5);
            }
        } else if (p[0] == "F") {
            if (P* me = Find(1)) Fire(*me, {F(p, 1), F(p, 2), F(p, 3)}, {F(p, 4), F(p, 5), F(p, 6)});
        } else if (p[0] == "T") Out("T " + (p.size() > 1 ? p[1] : "0"));
        else if (p[0] == "C") Out("C 1 " + msg.substr(std::min<std::size_t>(2, msg.size())));
    }

    void Update(float dt, std::vector<std::string>& out)
    {
        clock += dt;
        for (P& p : players) {
            if (p.dead > 0.0f) {
                p.dead -= dt;
                if (p.dead <= 0.0f) {
                    p.dead = 0.0f;
                    Spawn(p);
                    Out(Format("R %d %.2f %.2f", p.id, p.pos.x, p.pos.z));
                }
            } else if (p.bot) {
                Bot(p, dt);
            }
        }
        StepBullets(dt);
        snapshotTimer += dt;
        if (snapshotTimer >= 0.05f) {
            snapshotTimer -= 0.05f;
            std::string s = Format("S %.3f %d", clock, Count());
            for (const P& p : players)
                if (!p.spectator)
                    s += Format(" %d %.2f %.2f %.2f %.3f %.3f %d %d", p.id, p.pos.x, p.pos.y, p.pos.z, p.yaw, p.pitch, p.hp, p.score);
            Out(s);
        }
        out.insert(out.end(), queue.begin(), queue.end());
        queue.clear();
    }

private:
    struct P {
        int id = 0, color = 0, hp = 100, score = 0;
        std::string name;
        bool bot = false, spectator = false;
        glm::vec3 pos{0.0f};
        float yaw = 0.0f, pitch = 0.0f, dead = 0.0f, lastFire = -1.0f, fireTimer = 1.0f, stuck = 0.0f;
        glm::vec2 goal{0.0f};
    };
    struct Bullet {
        int id, owner;
        glm::vec3 pos, dir;
        float life;
    };

    void Out(const std::string& s) { queue.push_back(s); }
    int Count() const { return static_cast<int>(std::count_if(players.begin(), players.end(), [](const P& p) { return !p.spectator; })); }
    P* Find(int id)
    {
        for (P& p : players)
            if (p.id == id) return &p;
        return nullptr;
    }
    glm::vec2 RandomPoint()
    {
        std::uniform_real_distribution<float> u(-arena->half + 2.0f, arena->half - 2.0f);
        return arena->Resolve({u(rng), u(rng)}, 1.0f);
    }

    void Spawn(P& self)
    {
        glm::vec2 best = arena->spawns[0];
        float bestDist = -1.0f;
        for (glm::vec2 s : arena->spawns) {
            float d = 1e9f;
            for (const P& o : players)
                if (o.id != self.id && !o.spectator && o.dead == 0.0f) d = std::min(d, glm::distance(glm::vec2(o.pos.x, o.pos.z), s));
            if (d > bestDist) { bestDist = d; best = s; }
        }
        self.pos = glm::vec3(best.x, 0.0f, best.y);
        self.yaw = std::atan2(best.x, best.y); // privirea spre centru
        self.hp = 100;
    }

    void Join(const std::string& name, bool spectator)
    {
        players.erase(std::remove_if(players.begin(), players.end(), [](const P& p) { return p.id == 1; }), players.end());
        P me;
        me.id = 1;
        me.name = name;
        me.color = spectator ? -1 : 0;
        me.spectator = spectator;
        Spawn(me);
        players.push_back(me);
        Out(Format("W 1 %d %.2f %.2f %.3f", me.color, me.pos.x, me.pos.z, clock));
        for (const P& p : players) Out(Format("N %d %d %d %s", p.id, p.color, p.spectator ? 1 : 0, p.name.c_str()));
        Out("M " + name + " a intrat in arena (joc local, cu boti)");
    }

    void Fire(P& p, glm::vec3 from, glm::vec3 dir)
    {
        if (p.spectator || p.dead > 0.0f || clock - p.lastFire < kFireCooldown || glm::length(dir) < 1e-4f) return;
        p.lastFire = static_cast<float>(clock);
        dir = glm::normalize(dir);
        bullets.push_back({nextBullet++, p.id, from, dir, 2.0f});
        Out(Format("B %d %d %.2f %.2f %.2f %.4f %.4f %.4f", bullets.back().id, p.id, from.x, from.y, from.z, dir.x, dir.y, dir.z));
    }

    // Botul: merge spre un punct ales la intamplare, se uita la cel mai apropiat adversar si trage din cand in cand.
    void Bot(P& p, float dt)
    {
        glm::vec2 pos(p.pos.x, p.pos.z);
        const glm::vec2 to = p.goal - pos;
        if (glm::length(to) < 1.0f || p.stuck > 0.6f) {
            p.goal = RandomPoint();
            p.stuck = 0.0f;
        }
        const glm::vec2 want = pos + glm::normalize(to + glm::vec2(1e-4f)) * 4.2f * dt;
        const glm::vec2 got = arena->Resolve(want, kRadius);
        p.stuck = glm::distance(got, want) > 0.01f ? p.stuck + dt : 0.0f;
        p.pos = glm::vec3(got.x, 0.0f, got.y);

        const P* target = nullptr;
        float best = 24.0f;
        for (const P& o : players) {
            if (o.id == p.id || o.spectator || o.dead > 0.0f) continue;
            const float d = glm::distance(o.pos, p.pos);
            if (d < best) { best = d; target = &o; }
        }
        float desired = std::atan2(-to.x, -to.y);
        if (target) desired = std::atan2(-(target->pos.x - p.pos.x), -(target->pos.z - p.pos.z));
        p.yaw = AngleLerp(p.yaw, desired, 1.0f - std::exp(-dt * 5.0f));
        p.fireTimer -= dt;
        if (botsFire && target && p.fireTimer <= 0.0f) {
            std::uniform_real_distribution<float> u(-1.0f, 1.0f);
            p.fireTimer = 0.9f + 0.8f * (u(rng) * 0.5f + 0.5f);
            const glm::vec3 muzzle = p.pos + glm::vec3(0.0f, 1.0f, 0.0f) + glm::vec3(-std::sin(p.yaw), 0.0f, -std::cos(p.yaw)) * 0.7f;
            const glm::vec3 aim = target->pos + glm::vec3(u(rng), 0.9f + 0.3f * u(rng), u(rng)) * glm::vec3(0.5f, 1.0f, 0.5f);
            Fire(p, muzzle, aim - muzzle);
        }
    }

    void StepBullets(float dt)
    {
        std::vector<Bullet> alive;
        for (Bullet& b : bullets) {
            bool hit = false;
            for (int k = 0; k < 3 && !hit; ++k) {
                const float h = dt / 3.0f;
                b.pos += b.dir * kBulletSpeed * h;
                b.life -= h;
                for (P& p : players) {
                    if (p.id == b.owner || p.spectator || p.dead > 0.0f) continue;
                    if (glm::distance(b.pos, p.pos + glm::vec3(0.0f, 0.9f, 0.0f)) < 0.65f) {
                        p.hp = std::max(0, p.hp - 25);
                        Out(Format("H %d %d %d", b.owner, p.id, p.hp));
                        if (p.hp == 0) {
                            p.dead = 2.5f;
                            if (P* killer = Find(b.owner)) killer->score++;
                            Out(Format("K %d %d", b.owner, p.id));
                        }
                        hit = true;
                        break;
                    }
                }
                if (!hit && (b.life <= 0.0f || arena->Blocked(b.pos))) hit = true;
            }
            if (hit) Out(Format("X %d %.2f %.2f %.2f", b.id, b.pos.x, b.pos.y, b.pos.z));
            else alive.push_back(b);
        }
        bullets = alive;
    }

    const Arena* arena = nullptr;
    std::vector<P> players;
    std::vector<Bullet> bullets;
    std::vector<std::string> queue;
    double clock = 0.0;
    float snapshotTimer = 0.0f;
    int nextBullet = 1;
    std::mt19937 rng{20};
};

// ---------------------------------------------------------------------------------------------
// Reteaua: WebSocket sau serverul local, cu intarziere si pierderi simulate (pentru testarea interpolarii)

class Net {
public:
    bool online = false;
    float latencyMs = 0.0f; // intarzierea simulata, pe fiecare sens
    float jitterMs = 0.0f;
    float lossPercent = 0.0f; // doar instantaneele (S) si pozitiile (P) se pot "pierde"
    LocalServer local;

    void StartLocal(const Arena& arena, const std::string& name)
    {
        JsWsClose();
        online = false;
        incoming.clear();
        outgoing.clear();
        local.Reset(&arena, 3);
        Send("J " + name + " local 0");
    }
    void Connect(const std::string& url)
    {
        online = true;
        incoming.clear();
        outgoing.clear();
        JsWsOpen(url.c_str());
    }
    int State() const { return online ? JsWsState() : 1; }

    void Send(const std::string& m)
    {
        if (Lost(m)) return;
        outgoing.push_back({clock + Delay(), m});
    }

    void Update(float dt)
    {
        clock += dt;
        while (!outgoing.empty() && outgoing.front().time <= clock) {
            if (online) JsWsSend(outgoing.front().text.c_str());
            else local.Receive(outgoing.front().text);
            outgoing.pop_front();
        }
        std::vector<std::string> fresh;
        if (online) {
            static char buffer[16384];
            while (JsWsPoll(buffer, sizeof buffer) >= 0) fresh.push_back(buffer);
        } else {
            local.Update(dt, fresh);
        }
        for (auto& m : fresh)
            if (!Lost(m)) incoming.push_back({std::max(clock + Delay(), incoming.empty() ? 0.0 : incoming.back().time), m});
    }

    bool Poll(std::string& m)
    {
        if (incoming.empty() || incoming.front().time > clock) return false;
        m = incoming.front().text;
        incoming.pop_front();
        return true;
    }

private:
    struct Item {
        double time;
        std::string text;
    };
    double Delay()
    {
        std::uniform_real_distribution<float> u(0.0f, 1.0f);
        return (latencyMs + jitterMs * u(rng)) / 1000.0;
    }
    bool Lost(const std::string& m)
    {
        if (lossPercent <= 0.0f || m.empty() || (m[0] != 'S' && m[0] != 'P')) return false;
        std::uniform_real_distribution<float> u(0.0f, 100.0f);
        return u(rng) < lossPercent;
    }
    std::deque<Item> outgoing, incoming;
    double clock = 0.0;
    std::mt19937 rng{7};
};

// ---------------------------------------------------------------------------------------------
// Starea clientului

struct Snapshot {
    double time;
    glm::vec3 pos;
    float yaw, pitch;
};

struct Player {
    int id = 0, color = 0, hp = 100, score = 0;
    std::string name;
    bool spectator = false, dead = false;
    std::deque<Snapshot> snaps; // instantaneele primite (cele mai vechi primele)
    glm::vec3 pos{0.0f}, raw{0.0f};
    float yaw = 0.0f, pitch = 0.0f, hitFlash = 0.0f, bob = 0.0f;
    int voice = -1;
};

struct Bullet {
    int id, owner;
    glm::vec3 pos, dir;
    float life;
};

struct FeedLine {
    std::string text;
    float time;
    glm::vec3 color;
};

} // namespace

class ArenaApp : public Application {
public:
    ArenaApp() : Application({.title = "Proiect 20 - Multiplayer in arena"}) {}

private:
    void OnInit() override
    {
        frame.emplace();
        lit.Init();
        sky.Init(20, 256);

        arena.Load(Asset("arena.txt"));
        arenaTexture = LoadTexture(Asset("arena.png"));
        floorTexture = LoadTexture(Asset("podea.png"));
        robotTexture = LoadTexture(Asset("robot.png"));
        arenaMesh.emplace(LoadObj(Asset("arena.obj")));
        floorMesh.emplace(LoadObj(Asset("podea.obj")));
        robotMesh.emplace(LoadObj(Asset("robot.obj")));
        gunMesh.emplace(LoadObj(Asset("tun.obj")));
        padMesh.emplace(LoadObj(Asset("pad.obj")));

        audio.Init();
        sounds.hover = audio.Load(Asset("sunete/plutire.wav"));
        sounds.wind = audio.Load(Asset("sunete/vant.wav"));
        sounds.join = audio.Load(Asset("sunete/intrare.wav"));
        sounds.respawn = audio.Load(Asset("sunete/aparitie.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        audio.Play(sounds.wind, 0.18f, 1.0f, true);
        hoverVoice = audio.Play(sounds.hover, 0.12f, 1.0f, true);

        camera.fovDegrees = 60.0f;
        camera.nearPlane = 0.05f;
        camera.farPlane = 400.0f;
        char url[128];
        JsDefaultServer(url, sizeof url);
        std::snprintf(serverUrl, sizeof serverUrl, "%s", url);
        std::snprintf(playerName, sizeof playerName, "Jucator");
        // linkul de invitatie: ?server=ws://192.168.1.10:8080&nume=Ana intra direct in arena
        char q[128];
        JsQueryParam("nume", q, sizeof q);
        if (q[0]) std::snprintf(playerName, sizeof playerName, "%s", q);
        JsQueryParam("server", q, sizeof q);
        if (q[0]) {
            std::snprintf(serverUrl, sizeof serverUrl, "%s", q);
            ConnectOnline();
        } else {
            StartLocal(); // fara server: jocul local, cu boti
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Conectare

    void ResetWorld()
    {
        players.clear();
        myId = 0;
        clockOffset = 0.0;
        haveClock = false;
        joined = false;
        askedJoin = false;
    }

    void StartLocal()
    {
        ResetWorld();
        net.local.botsFire = false; // proiectilele sunt o extindere
        net.StartLocal(arena, playerName);
        status = "joc local, cu 3 boti";
    }

    void ConnectOnline()
    {
        ResetWorld();
        net.Connect(serverUrl);
        status = std::string("conectare la ") + serverUrl + " ...";
    }

    // ---------------------------------------------------------------------------------------------
    // Mesajele de la server (vezi protocolul din server/server.js)

    Player& Get(int id)
    {
        Player& p = players[id];
        p.id = id;
        return p;
    }

    void Handle(const std::string& msg)
    {
        const auto p = Split(msg);
        if (p.empty()) return;
        const std::string& k = p[0];
        if (k == "W") { // W id culoare x z timp: am intrat in arena
            myId = I(p, 1);
            myColor = std::max(0, I(p, 2));
            me = glm::vec3(F(p, 3), 0.0f, F(p, 4));
            myYaw = std::atan2(me.x, me.z); // privirea spre centrul arenei
            joined = true;
            SyncClock(std::strtod(p[5].c_str(), nullptr));
            audio.Play(sounds.respawn, 0.5f);
        } else if (k == "N") {
            // TODO (cerinta 2): `N id culoare spectator nume`: un jucator nou (sau unul care era deja in camera).
            // Completati Get(id): color, spectator, name; sunetul sounds.join (doar pentru ceilalti).
        } else if (k == "L") {
            // TODO (cerinta 2): `L id`: jucatorul a iesit. Opriti-i sunetul (audio.Stop(voice), daca voice >= 0) si
            // stergeti-l din players.
        } else if (k == "S") {
            // TODO (cerinta 2): `S timp n` urmat de n grupuri `id x y z yaw pitch viata scor`.
            //  - SyncClock(timp);
            //  - pentru fiecare jucator: hp, score; pentru ceilalti (id != myId), raw = pozitia si un Snapshot nou
            //    {timp, pozitia, yaw, pitch} adaugat la sfarsitul lui snaps (doar daca timp e mai nou decat ultimul),
            //    pastrand cel mult ~40 de instantanee. Pozitia proprie ramane cea locala (nu asteptam serverul).
        } else if (k == "M") {
            status = msg.substr(2);
        } else if (k == "T") {
            ping = static_cast<float>((now - std::strtod(p[1].c_str(), nullptr)) * 1000.0);
        }
        // extinderi: B (proiectil nou), X (proiectil oprit), H (lovitura), K (doborat), R (reaparitie), C (chat)
    }

    // Ceasul serverului: diferenta fata de ceasul local, netezita (mesajele vin cu intarzieri diferite).
    void SyncClock(double serverTime)
    {
        const double sample = serverTime - now;
        if (!haveClock || std::abs(sample - clockOffset) > 1.0) {
            clockOffset = sample;
            haveClock = true;
        } else {
            clockOffset += (sample - clockOffset) * 0.05;
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Pozitia de desenat a unui robot strain, din instantaneele primite (pl.snaps, cele mai vechi primele).

    void Interpolate(Player& pl)
    {
        if (pl.snaps.empty()) return;
        // TODO (cerinta 3): acum robotul "sare" in ultima pozitie primita (de 20 de ori pe secunda, cu intarzieri
        // variabile). Desenati-l la momentul renderTime = now + clockOffset - interpDelayMs / 1000 (pe ceasul
        // serverului, putin in trecut), interpoland intre cele doua instantanee care incadreaza acest moment:
        // pozitia cu glm::mix, unghiul yaw cu AngleLerp (drumul cel mai scurt pe cerc). Daca renderTime e dupa
        // ultimul instantaneu (pachet pierdut sau intarziat), extrapolati scurt cu viteza dintre ultimele doua.
        // Stergeti instantaneele vechi. Testati cu latenta, variatia si pierderile din panoul de retea.
        pl.pos = pl.snaps.back().pos;
        pl.yaw = pl.snaps.back().yaw;
        pl.pitch = pl.snaps.back().pitch;
    }

    // ---------------------------------------------------------------------------------------------

    glm::vec3 Forward(float yaw, float pitch) const
    {
        return {-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    }

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        now += dt;
        const Input& in = GetInput();
        const bool keys = !in.GuiWantsKeyboard();

        // reteaua
        net.Update(dt);
        if (net.online) {
            const int st = net.State();
            if (st == 1 && !askedJoin) {
                askedJoin = true;
                status = "conectat";
                net.Send(Format("J %s arena 0", playerName));
            } else if (st == 3) {
                StartLocal();
                status = "conexiunea a esuat sau s-a inchis; joc local, cu boti";
            }
        }
        std::string msg;
        while (net.Poll(msg)) Handle(msg);

        // privirea: tragere cu mouse-ul (sau Q E / sagetile)
        const bool down = in.IsMouseDown(GLFW_MOUSE_BUTTON_LEFT);
        if (down && !mouseWasDown) dragging = !in.GuiWantsMouse();
        if (down && dragging) {
            myYaw -= in.MouseDelta().x * 0.006f;
            myPitch = glm::clamp(myPitch - in.MouseDelta().y * 0.004f, -0.6f, 0.9f);
        }
        if (!down) dragging = false;
        mouseWasDown = down;
        if (keys) {
            if (in.IsKeyDown(GLFW_KEY_LEFT) || in.IsKeyDown(GLFW_KEY_Q)) myYaw += dt * 2.2f;
            if (in.IsKeyDown(GLFW_KEY_RIGHT) || in.IsKeyDown(GLFW_KEY_E)) myYaw -= dt * 2.2f;
            if (in.IsKeyDown(GLFW_KEY_UP)) myPitch = std::min(myPitch + dt, 0.9f);
            if (in.IsKeyDown(GLFW_KEY_DOWN)) myPitch = std::max(myPitch - dt, -0.6f);
        }

        // miscarea proprie (locala, imediata), cu coliziunile din arena
        glm::vec2 move(0.0f);
        if (keys) {
            if (in.IsKeyDown(GLFW_KEY_W)) move.y += 1.0f;
            if (in.IsKeyDown(GLFW_KEY_S)) move.y -= 1.0f;
            if (in.IsKeyDown(GLFW_KEY_D)) move.x += 1.0f;
            if (in.IsKeyDown(GLFW_KEY_A)) move.x -= 1.0f;
        }
        moving = joined && glm::length(move) > 0.0f;
        if (joined) {
            if (moving) move = glm::normalize(move);
            const glm::vec3 fwd(-std::sin(myYaw), 0.0f, -std::cos(myYaw)), right(std::cos(myYaw), 0.0f, -std::sin(myYaw));
            const glm::vec3 step = (fwd * move.y + right * move.x) * kSpeed * dt;
            const glm::vec2 p = arena.Resolve(glm::vec2(me.x + step.x, me.z + step.z), kRadius);
            me = glm::vec3(p.x, 0.0f, p.y);
            // TODO (cerinta 2): trimiteti pozitia de kSendRate (20) ori pe secunda (sendTimer), nu la fiecare cadru:
            // net.Send(Format("P %.2f %.2f %.2f %.3f %.3f", x, y, z, yaw, pitch)).
        }
        pingTimer += dt;
        if (pingTimer > 2.0f && joined) {
            pingTimer = 0.0f;
            net.Send(Format("T %.3f", now));
        }

        // ceilalti roboti (cu sunetul de plutire, pozitionat in 3D)
        for (auto& [id, pl] : players) {
            if (id == myId || pl.spectator) continue;
            const glm::vec3 before = pl.pos;
            Interpolate(pl);
            pl.bob += dt * (1.0f + glm::length(pl.pos - before) / std::max(dt, 1e-3f));
            if (pl.snaps.empty()) continue;
            if (pl.voice < 0) pl.voice = audio.Play3D(sounds.hover, pl.pos, 0.25f, 0.8f + 0.1f * static_cast<float>(pl.color), true, 4.0f);
            audio.SetPosition(pl.voice, pl.pos + glm::vec3(0, 0.5f, 0));
        }
        myBob += dt * (moving ? 6.0f : 2.0f);
        audio.SetVolume(hoverVoice, joined ? (moving ? 0.2f : 0.1f) : 0.0f);
        audio.SetPitch(hoverVoice, moving ? 1.15f : 1.0f);

        UpdateCamera();
        audio.SetListener(camera);
    }

    // Camera din spatele robotului, peste umarul drept; nu intra in ziduri.
    void UpdateCamera()
    {
        const glm::vec3 head = me + glm::vec3(0.0f, 1.6f, 0.0f);
        const glm::vec3 look = Forward(myYaw, myPitch);
        const glm::vec3 right(std::cos(myYaw), 0.0f, -std::sin(myYaw));
        const glm::vec3 wanted = head - look * 4.2f + right * 0.7f + kUp * 0.4f;
        const float k = arena.Clear(head, wanted);
        camera.SetPosition(glm::mix(head, wanted, std::max(k - 0.05f, 0.1f)));
        camera.LookAt(camera.Position() + look);
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea

    glm::mat4 RobotMatrix(glm::vec3 pos, float yaw, float bob) const
    {
        return glm::rotate(glm::translate(glm::mat4(1.0f), pos + glm::vec3(0.0f, 0.06f * std::sin(bob * 2.0f), 0.0f)), yaw, kUp);
    }
    glm::mat4 GunMatrix(glm::vec3 pos, float yaw, float pitch, float bob) const
    {
        return glm::rotate(glm::translate(RobotMatrix(pos, yaw, bob), glm::vec3(0.62f, 1.0f, -0.05f)), pitch, glm::vec3(1, 0, 0));
    }

    void DrawRobot(glm::vec3 pos, float yaw, float pitch, float bob, int color)
    {
        const glm::vec3 c = kColors[std::max(0, color) % 4];
        Material m{.color = glm::vec4(c, 1.0f), .texture = &robotTexture, .emissive = c * 0.15f, .shininess = 60.0f, .specular = 0.5f};
        lit.Draw(*robotMesh, RobotMatrix(pos, yaw, bob), m);
        lit.Draw(*gunMesh, GunMatrix(pos, yaw, pitch, bob), m);
    }

    void DrawScene()
    {
        lit.Draw(*floorMesh, glm::mat4(1.0f), Material{.texture = &floorTexture, .shininess = 30.0f, .specular = 0.2f});
        lit.Draw(*arenaMesh, glm::mat4(1.0f), Material{.texture = &arenaTexture, .shininess = 20.0f, .specular = 0.15f});
        for (std::size_t i = 0; i < arena.spawns.size(); ++i) {
            const glm::vec2 s = arena.spawns[i];
            const float pulse = 0.6f + 0.4f * std::sin(static_cast<float>(now) * 3.0f + static_cast<float>(i));
            lit.Draw(*padMesh, glm::translate(glm::mat4(1.0f), glm::vec3(s.x, 0.0f, s.y)),
                     Material{.color = glm::vec4(0.5f, 0.8f, 1.0f, 1.0f), .texture = &robotTexture, .emissive = glm::vec3(0.2f, 0.5f, 0.9f) * pulse});
        }
        if (joined) DrawRobot(me, myYaw, myPitch, myBob, myColor);
        for (auto& [id, pl] : players) {
            if (id == myId || pl.spectator || pl.snaps.empty()) continue;
            DrawRobot(pl.pos, pl.yaw, pl.pitch, pl.bob, pl.color);
        }
    }

    void OnRender() override
    {
        const float t = static_cast<float>(now);
        Environment env = DayNight(17.0f);
        env.fogDensity = 0.004f;
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        LightSet lights; // 4 proiectoare in colturile arenei, pe langa soare
        for (float sx : {-1.0f, 1.0f})
            for (float sz : {-1.0f, 1.0f}) {
                SpotLight s;
                s.position = glm::vec3(sx * (arena.half - 0.9f), 7.7f, sz * (arena.half - 0.9f));
                s.direction = glm::normalize(-s.position * glm::vec3(1.0f, 0.0f, 1.0f) - glm::vec3(0.0f, 8.0f, 0.0f));
                s.range = 40.0f;
                s.innerDegrees = 25.0f;
                s.outerDegrees = 45.0f;
                s.color = glm::vec3(1.0f, 0.95f, 0.85f);
                s.intensity = 0.35f;
                lights.spots.push_back(s);
            }
        frame->SetLights(lights);
        frame->SetClipPlane(glm::vec4(0.0f));
        // TODO (cerintele comune): umbrele din soare (env.sunDirection): harta de adancime randata din directia
        // soarelui (arena si robotii; o proiectie ortografica care cuprinde arena, cu latura ~2 * arena.half), apoi
        // frame->SetShadow(true, lightMatrix). Pe podea si pe ziduri umbra apare din frame.glsl (ShadowFactor).
        frame->Upload();

        glClearColor(env.fogColor.r, env.fogColor.g, env.fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        DrawScene();
        sky.Draw(env, t, 0.4f);
    }

    // ---------------------------------------------------------------------------------------------
    // Interfata

    void OnGui() override
    {
        Hud("Proiect 20 - Multiplayer in arena", {"WASD: mers   trageti cu mouse-ul / Q E / sageti: privirea", status});
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        dl->AddCircle(ImVec2(size.x * 0.5f, size.y * 0.5f), 9.0f, IM_COL32(255, 255, 255, 200), 16, 2.0f);

        ImGui::SetNextWindowPos(ImVec2(size.x - 10.0f, size.y - 10.0f), ImGuiCond_FirstUseEver, ImVec2(1.0f, 1.0f));
        ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Retea")) {
            ImGui::InputText("nume", playerName, sizeof playerName);
            ImGui::InputText("server", serverUrl, sizeof serverUrl);
            if (ImGui::Button("Conectare la server")) { ConnectOnline(); audio.Play(sounds.click, 0.5f); }
            ImGui::SameLine();
            if (ImGui::Button("Joc local (boti)")) { StartLocal(); audio.Play(sounds.click, 0.5f); }
            ImGui::TextWrapped("%s", status.c_str());
            ImGui::Separator();
            ImGui::Text("ping %.0f ms   jucatori: %d", ping, static_cast<int>(players.size()));
            for (const auto& [id, pl] : players) {
                const glm::vec3 c = kColors[std::max(0, pl.color) % 4];
                ImGui::TextColored(ImVec4(c.r, c.g, c.b, 1.0f), "#%d %s  (%d instantanee)", id, pl.name.c_str(), static_cast<int>(pl.snaps.size()));
            }
            ImGui::SliderFloat("intarziere randare", &interpDelayMs, 0.0f, 300.0f, "%.0f ms");
            ImGui::SliderFloat("latenta simulata", &net.latencyMs, 0.0f, 300.0f, "%.0f ms");
            ImGui::SliderFloat("variatie (jitter)", &net.jitterMs, 0.0f, 150.0f, "%.0f ms");
            ImGui::SliderFloat("pierderi", &net.lossPercent, 0.0f, 50.0f, "%.0f %%");
            audio.Gui();
        }
        ImGui::End();
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    Camera camera;

    Arena arena;
    gl::Texture2D arenaTexture, floorTexture, robotTexture;
    std::optional<Mesh> arenaMesh, floorMesh, robotMesh, gunMesh, padMesh;

    Net net;
    std::map<int, Player> players;
    int myId = 0, myColor = 0;
    bool joined = false, moving = false, askedJoin = false;
    glm::vec3 me{0.0f};
    float myYaw = 0.0f, myPitch = -0.1f, myBob = 0.0f;
    float sendTimer = 0.0f, pingTimer = 0.0f, ping = 0.0f;
    double now = 0.0, clockOffset = 0.0;
    bool haveClock = false;
    float interpDelayMs = 100.0f;
    bool mouseWasDown = false, dragging = false;
    int hoverVoice = -1;
    std::string status;
    char serverUrl[128] = {}, playerName[24] = {};

    struct {
        int hover = -1, wind = -1, join = -1, respawn = -1, click = -1;
    } sounds;
};

int main()
{
    ArenaApp app;
    return app.Run();
}
