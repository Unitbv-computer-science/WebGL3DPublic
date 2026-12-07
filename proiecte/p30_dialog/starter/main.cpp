// Proiect 30 - Modul de dialog (cod de baza)
//
// Satul Valea Mare: casele, fantana, fierria, taraba, gardul cu poarta, padurea si patru personaje (batranul
// Toma, Ilie fierarul, Ana negustoreasa, Radu paznicul). Jucatorul merge cu WASD si vorbeste cu E. Dialogurile
// se citesc din fisierul binar assets/dialoguri.dlg (LoadDialogs): personajele, obiectele, sarcinile si, pentru
// fiecare personaj, nodurile de dialog cu alegeri, conditii si evenimente. Deocamdata conversatia porneste
// mereu din nodul 0, toate alegerile sunt vizibile, iar conditiile si evenimentele nu au efect.
// Cerintele sunt marcate cu TODO (cerinta N); vezi README.md.

#include <proiect/Common.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

using namespace webgl3d;
using namespace webgl3d::proiect;

// ---------------------------------------------------------------------------------------------
// Browserul: localStorage (salvarea), descarcarea unui fisier, vocea sintetizata (Web Speech)

#ifdef __EMSCRIPTEN__
EM_JS(void, js_store, (const char* key, int keyLen, const unsigned char* data, int len), {
    try {
        var k = new TextDecoder().decode(HEAPU8.subarray(key, key + keyLen));
        var b = HEAPU8.subarray(data, data + len);
        var s = "";
        for (var i = 0; i < len; i++) s += String.fromCharCode(b[i]);
        localStorage.setItem(k, btoa(s));
    } catch (e) {}
});
EM_JS(int, js_stored_size, (const char* key, int keyLen), {
    try {
        var v = localStorage.getItem(new TextDecoder().decode(HEAPU8.subarray(key, key + keyLen)));
        return v === null ? -1 : atob(v).length;
    } catch (e) { return -1; }
});
EM_JS(void, js_load, (const char* key, int keyLen, unsigned char* out, int len), {
    try {
        var s = atob(localStorage.getItem(new TextDecoder().decode(HEAPU8.subarray(key, key + keyLen))));
        for (var i = 0; i < len && i < s.length; i++) HEAPU8[out + i] = s.charCodeAt(i);
    } catch (e) {}
});
EM_JS(void, js_remove, (const char* key, int keyLen), {
    try { localStorage.removeItem(new TextDecoder().decode(HEAPU8.subarray(key, key + keyLen))); } catch (e) {}
});
EM_JS(void, js_download, (const char* name, int nameLen, const unsigned char* data, int len), {
    var blob = new Blob([HEAPU8.slice(data, data + len)], {type: 'application/octet-stream'});
    var a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = new TextDecoder().decode(HEAPU8.subarray(name, name + nameLen));
    document.body.appendChild(a);
    a.click();
    a.remove();
});
EM_JS(void, js_speak, (const char* text, int len, float pitch, float rate), {
    if (!window.speechSynthesis) return;
    speechSynthesis.cancel();
    var u = new SpeechSynthesisUtterance(new TextDecoder().decode(HEAPU8.subarray(text, text + len)));
    u.lang = 'ro-RO';
    u.pitch = pitch;
    u.rate = rate;
    var voices = speechSynthesis.getVoices();
    for (var i = 0; i < voices.length; i++) {
        if (voices[i].lang && voices[i].lang.indexOf('ro') === 0) { u.voice = voices[i]; break; }
    }
    speechSynthesis.speak(u);
});
EM_JS(void, js_stop_speaking, (), { if (window.speechSynthesis) speechSynthesis.cancel(); });
#endif

namespace storage {
void Save(const std::string& key, const std::vector<std::uint8_t>& data)
{
#ifdef __EMSCRIPTEN__
    js_store(key.c_str(), static_cast<int>(key.size()), data.data(), static_cast<int>(data.size()));
#else
    std::ofstream(key + ".bin", std::ios::binary).write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
#endif
}
std::vector<std::uint8_t> Load(const std::string& key)
{
#ifdef __EMSCRIPTEN__
    const int n = js_stored_size(key.c_str(), static_cast<int>(key.size()));
    if (n < 0) return {};
    std::vector<std::uint8_t> data(static_cast<std::size_t>(n));
    js_load(key.c_str(), static_cast<int>(key.size()), data.data(), n);
    return data;
#else
    std::ifstream f(key + ".bin", std::ios::binary);
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(f), {});
#endif
}
void Remove(const std::string& key)
{
#ifdef __EMSCRIPTEN__
    js_remove(key.c_str(), static_cast<int>(key.size()));
#else
    std::remove((key + ".bin").c_str());
#endif
}
void Download(const std::string& name, const std::vector<std::uint8_t>& data)
{
#ifdef __EMSCRIPTEN__
    js_download(name.c_str(), static_cast<int>(name.size()), data.data(), static_cast<int>(data.size()));
#else
    Save(name, data);
#endif
}
void Speak(const std::string& text, float pitch, float rate)
{
#ifdef __EMSCRIPTEN__
    js_speak(text.c_str(), static_cast<int>(text.size()), pitch, rate);
#else
    (void)text, (void)pitch, (void)rate;
#endif
}
void StopSpeaking()
{
#ifdef __EMSCRIPTEN__
    js_stop_speaking();
#endif
}
} // namespace storage

namespace {

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

// ---------------------------------------------------------------------------------------------
// Modelul de date al dialogului

enum class Cond : std::uint8_t { Always, HasItem, QuestActive, QuestDone, Chose, Flag, Level, Gold, Talked, Count };
enum class Ev : std::uint8_t { StartQuest, CompleteQuest, GiveItem, TakeItem, OpenShop, AddXp, AddGold, SetFlag, Count };
const char* kCondNames[] = {"mereu", "are obiectul", "sarcina activa", "sarcina terminata", "a ales", "semnal", "nivel minim", "bani minim", "a vorbit cu"};
const char* kEventNames[] = {"incepe sarcina", "termina sarcina", "primeste obiect", "da obiectul", "deschide magazinul", "experienta", "bani", "semnal"};

struct Condition {
    Cond type = Cond::Always;
    std::string key;
    int value = 0;
    bool negate = false;
};
struct Event {
    Ev type = Ev::SetFlag;
    std::string key;
    int value = 0;
};
struct Choice {
    std::string text;
    int next = -1;
    std::vector<Condition> conds;
    std::vector<Event> events;
};
struct Node {
    int speaker = -1;    // -1 = naratiune
    std::string text;
    int next = -1;       // -1 = sfarsitul conversatiei
    glm::vec2 pos{0.0f}; // pozitia in editor
    std::vector<Event> events;
    std::vector<Choice> choices;
};
struct Entry { // prima intrare cu conditiile indeplinite da nodul de inceput
    std::vector<Condition> conds;
    int node = 0;
};
struct Dialogue {
    std::string id, title;
    int npc = 0;
    std::vector<Entry> entries;
    std::vector<Node> nodes;
};
struct Speaker {
    std::string name, portrait;
};
struct Item {
    std::string id, name;
    int price = 0;
};
struct Quest {
    std::string id, title, description;
};
struct DialogDB {
    std::vector<Speaker> speakers;
    std::vector<Item> items;
    std::vector<Quest> quests;
    std::vector<Dialogue> dialogues;
};

// Citirea / scrierea binara (little-endian; WebAssembly si x86 sunt little-endian).
class Writer {
public:
    std::vector<std::uint8_t> data;
    void Bytes(const void* p, std::size_t n) { data.insert(data.end(), static_cast<const std::uint8_t*>(p), static_cast<const std::uint8_t*>(p) + n); }
    void U8(std::uint8_t v) { Bytes(&v, 1); }
    void U16(std::uint16_t v) { Bytes(&v, 2); }
    void U32(std::uint32_t v) { Bytes(&v, 4); }
    void I32(std::int32_t v) { Bytes(&v, 4); }
    void F32(float v) { Bytes(&v, 4); }
    void Str(const std::string& s)
    {
        U16(static_cast<std::uint16_t>(s.size()));
        Bytes(s.data(), s.size());
    }
};
class Reader {
public:
    explicit Reader(const std::vector<std::uint8_t>& d) : data(d) {}
    bool ok = true;
    void Bytes(void* p, std::size_t n)
    {
        if (pos + n > data.size()) {
            ok = false;
            std::memset(p, 0, n);
            return;
        }
        std::memcpy(p, data.data() + pos, n);
        pos += n;
    }
    std::uint8_t U8() { std::uint8_t v; Bytes(&v, 1); return v; }
    std::uint16_t U16() { std::uint16_t v; Bytes(&v, 2); return v; }
    std::uint32_t U32() { std::uint32_t v; Bytes(&v, 4); return v; }
    std::int32_t I32() { std::int32_t v; Bytes(&v, 4); return v; }
    float F32() { float v; Bytes(&v, 4); return v; }
    std::string Str()
    {
        const std::uint16_t n = U16();
        std::string s(n, '\0');
        if (n > 0) Bytes(s.data(), n);
        return s;
    }
    std::uint32_t Count(std::uint32_t max = 10000)
    {
        const std::uint32_t n = U32();
        if (n > max) ok = false;
        return ok ? n : 0;
    }

private:
    const std::vector<std::uint8_t>& data;
    std::size_t pos = 0;
};

void WriteCond(Writer& w, const Condition& c) { w.U8(static_cast<std::uint8_t>(c.type)), w.Str(c.key), w.I32(c.value), w.U8(c.negate ? 1 : 0); }
void WriteEvent(Writer& w, const Event& e) { w.U8(static_cast<std::uint8_t>(e.type)), w.Str(e.key), w.I32(e.value); }
Condition ReadCond(Reader& r)
{
    Condition c;
    c.type = static_cast<Cond>(std::min<std::uint8_t>(r.U8(), static_cast<std::uint8_t>(Cond::Count) - 1));
    c.key = r.Str();
    c.value = r.I32();
    c.negate = r.U8() != 0;
    return c;
}
Event ReadEvent(Reader& r)
{
    Event e;
    e.type = static_cast<Ev>(std::min<std::uint8_t>(r.U8(), static_cast<std::uint8_t>(Ev::Count) - 1));
    e.key = r.Str();
    e.value = r.I32();
    return e;
}

// Cerinta 1: scrierea dialogurilor in acelasi format binar ca LoadDialogs (pentru editor).
std::vector<std::uint8_t> WriteDialogs(const DialogDB& db)
{
    (void)db;
    // TODO (cerinta 1): scrieti cu Writer, in ordinea din LoadDialogs: "DLG1", versiunea 1, personajele,
    // obiectele, sarcinile si dialogurile (intrarile cu conditiile, nodurile cu evenimentele si alegerile).
    // Verificare: LoadDialogs(WriteDialogs(db)) trebuie sa dea aceleasi date.
    return {};
}

bool LoadDialogs(const std::vector<std::uint8_t>& bytes, DialogDB& out)
{
    Reader r(bytes);
    char magic[4];
    r.Bytes(magic, 4);
    if (!r.ok || std::memcmp(magic, "DLG1", 4) != 0 || r.U32() != 1) return false;
    DialogDB db;
    for (std::uint32_t i = 0, n = r.Count(); i < n; ++i) {
        Speaker s;
        s.name = r.Str();
        s.portrait = r.Str();
        db.speakers.push_back(s);
    }
    for (std::uint32_t i = 0, n = r.Count(); i < n; ++i) {
        Item it;
        it.id = r.Str();
        it.name = r.Str();
        it.price = r.I32();
        db.items.push_back(it);
    }
    for (std::uint32_t i = 0, n = r.Count(); i < n; ++i) {
        Quest q;
        q.id = r.Str();
        q.title = r.Str();
        q.description = r.Str();
        db.quests.push_back(q);
    }
    for (std::uint32_t i = 0, n = r.Count(); i < n && r.ok; ++i) {
        Dialogue d;
        d.id = r.Str();
        d.title = r.Str();
        d.npc = r.I32();
        for (std::uint32_t k = 0, ne = r.Count(); k < ne; ++k) {
            Entry e;
            for (std::uint32_t c = 0, nc = r.Count(); c < nc; ++c) e.conds.push_back(ReadCond(r));
            e.node = r.I32();
            d.entries.push_back(e);
        }
        for (std::uint32_t k = 0, nn = r.Count(); k < nn && r.ok; ++k) {
            Node nd;
            nd.speaker = r.I32();
            nd.text = r.Str();
            nd.next = r.I32();
            nd.pos.x = r.F32();
            nd.pos.y = r.F32();
            for (std::uint32_t e = 0, ne = r.Count(); e < ne; ++e) nd.events.push_back(ReadEvent(r));
            for (std::uint32_t c = 0, nc = r.Count(); c < nc; ++c) {
                Choice ch;
                ch.text = r.Str();
                ch.next = r.I32();
                for (std::uint32_t q = 0, nq = r.Count(); q < nq; ++q) ch.conds.push_back(ReadCond(r));
                for (std::uint32_t q = 0, nq = r.Count(); q < nq; ++q) ch.events.push_back(ReadEvent(r));
                nd.choices.push_back(ch);
            }
            d.nodes.push_back(nd);
        }
        db.dialogues.push_back(d);
    }
    if (!r.ok) return false;
    out = std::move(db);
    return true;
}

std::vector<std::uint8_t> ReadFile(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(f), {});
}

// ---------------------------------------------------------------------------------------------
// Starea jocului (se salveaza)

struct GameState {
    int gold = 25, xp = 0;
    std::map<std::string, int> items;  // id -> bucati
    std::map<std::string, int> quests; // id -> 1 activa, 2 terminata
    std::set<std::string> flags;       // semnale ("poarta", "binecuvantare"...)
    std::set<std::string> chosen;      // alegerile facute: "dialog:nod:alegere"
    std::set<std::string> talked;      // conversatiile terminate (id-ul dialogului)
    std::string dialog;                // conversatia curenta ("" = niciuna)
    int node = -1;
    glm::vec3 playerPos{0.0f, 0.0f, 12.0f};
    float playerYaw = 0.0f;
    std::vector<std::string> journal;  // ultimele evenimente
};

// Cerinta 1: persistenta: starea jocului in binar (salvata in browser cu storage::Save).
std::vector<std::uint8_t> WriteState(const GameState& s)
{
    (void)s;
    // TODO (cerinta 1): un format binar propriu ("SAV1", banii, experienta, obiectele, sarcinile, semnalele,
    // alegerile facute, conversatiile terminate, conversatia curenta si nodul, pozitia jucatorului, jurnalul).
    return {};
}

bool LoadState(const std::vector<std::uint8_t>& bytes, GameState& out)
{
    (void)bytes;
    (void)out;
    // TODO (cerinta 1): citirea formatului din WriteState (cu Reader); intoarce false daca datele lipsesc sau
    // sunt stricate.
    return false;
}

// ---------------------------------------------------------------------------------------------
// Satul

struct Person {
    int speaker = 0;
    glm::vec3 pos{0.0f};
    float yaw = 0.0f, homeYaw = 0.0f;
    glm::vec4 clothes{1.0f};
    glm::vec4 hair{0.28f, 0.19f, 0.12f, 1.0f};
    int extra = -1; // accesoriul: 0 barba, 1 coif, 2 basma, 3 sort
    glm::vec4 extraColor{1.0f};
    float gesture = 0.0f; // 0..1, cat de tare gesticuleaza
    float phase = 0.0f;
    bool hammering = false;
};

struct Box2 {
    glm::vec2 min, max;
};

float YawTo(glm::vec2 d) { return std::atan2(-d.x, -d.y); }
float AngleDiff(float a, float b)
{
    float d = std::fmod(b - a + 3.0f * glm::pi<float>(), 2.0f * glm::pi<float>()) - glm::pi<float>();
    return d;
}

} // namespace

class DialogApp : public Application {
public:
    DialogApp() : Application({.title = "Proiect 30 - Modul de dialog "}) {}

private:
    void OnInit() override
    {
        // fonturile mai mari pentru cutia de dialog (inainte de primul cadru ImGui)
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->AddFontDefault();
        ImFontConfig cfg;
        cfg.SizePixels = 20.0f;
        textFont = io.Fonts->AddFontDefault(&cfg);
        cfg.SizePixels = 26.0f;
        nameFont = io.Fonts->AddFontDefault(&cfg);

        frame.emplace();
        lit.Init();
        sky.Init(30, 256);

        atlas = LoadTexture(Asset("sat.png"));
        grass = LoadTexture(Asset("iarba.png"));
        road = LoadTexture(Asset("drum.png"));
        boxTexture = LoadTexture(Asset("cutie_dialog.png"), false);
        plateTexture = LoadTexture(Asset("nume.png"), false);
        buttonTexture = LoadTexture(Asset("buton.png"), false);
        auto mesh = [&](const char* name) { return std::make_unique<Mesh>(LoadObj(Asset(name))); };
        bodyCloth = mesh("om_haine.obj");
        bodyRest = mesh("om_rest.obj");
        hairMesh = mesh("par.obj");
        armCloth = mesh("brat_haine.obj");
        armRest = mesh("brat_rest.obj");
        extras[0] = mesh("barba.obj");
        extras[1] = mesh("coif.obj");
        extras[2] = mesh("basma.obj");
        extras[3] = mesh("sort.obj");
        houseMesh = mesh("casa.obj");
        wellMesh = mesh("fantana.obj");
        treeMesh = mesh("copac.obj");
        fenceMesh = mesh("gard.obj");
        gateMesh = mesh("poarta.obj");
        benchMesh = mesh("banca.obj");
        anvilMesh = mesh("nicovala.obj");
        stallMesh = mesh("taraba.obj");
        rockMesh = mesh("stanca.obj");
        oreMesh = mesh("minereu.obj");
        ringMesh = mesh("inel.obj");
        exclamMesh = mesh("semn_exclamare.obj");
        questionMesh = mesh("semn_intrebare.obj");
        treeInstances.Attach(*treeMesh);
        fenceInstances.Attach(*fenceMesh);

        BuildVillage();

        camera.nearPlane = 0.1f;
        camera.farPlane = 800.0f;
        rig.mode = CameraRig::Mode::Follow;
        rig.distance = 5.5f;
        rig.height = 2.4f;
        rig.smoothing = 4.0f;
        rig.cockpitOffset = {0.0f, 1.6f, -0.2f};
        rig.ground = [this](float x, float z) { return terrain.HeightAt(x, z); };
        rig.clearance = 0.5f;
        glEnable(GL_DEPTH_TEST);

        // Sunetul: pasarile si vantul (ambianta), pasii, ciocanul fierarului (3D), vocea (cate un sunet scurt la
        // cateva litere, cand vocea sintetizata e oprita), foaia intoarsa (continua), obiectele, banii, sarcinile,
        // nivelul nou, poarta, click-ul.
        audio.Init();
        sounds.birds = audio.Load(Asset("sunete/pasari.wav"));
        sounds.wind = audio.Load(Asset("sunete/vant.wav"));
        sounds.step = audio.Load(Asset("sunete/pasi.wav"));
        sounds.hammer = audio.Load(Asset("sunete/ciocan.wav"));
        sounds.voice = audio.Load(Asset("sunete/voce.wav"));
        sounds.page = audio.Load(Asset("sunete/pagina.wav"));
        sounds.item = audio.Load(Asset("sunete/obiect.wav"));
        sounds.coins = audio.Load(Asset("sunete/monede.wav"));
        sounds.quest = audio.Load(Asset("sunete/sarcina.wav"));
        sounds.level = audio.Load(Asset("sunete/nivel.wav"));
        sounds.gate = audio.Load(Asset("sunete/poarta.wav"));
        sounds.click = audio.Load(Asset("sunete/click.wav"));
        audio.Play(sounds.birds, 0.35f, 1.0f, true);
        audio.Play(sounds.wind, 0.15f, 1.0f, true);
        hammerVoice = audio.Play3D(sounds.hammer, anvil + glm::vec3(0.0f, 0.8f, 0.0f), 0.6f, 1.0f, true, 6.0f);

        // dialogurile: versiunea editata (din browser) sau fisierul din assets
        const auto edited = storage::Load("p30_dialoguri");
        if (!edited.empty() && LoadDialogs(edited, db)) {
            dbSource = "modificat in editor (salvat in browser)";
        } else if (LoadDialogs(ReadFile(Asset("dialoguri.dlg")), db)) {
            dbSource = "assets/dialoguri.dlg";
        } else {
            dbSource = "EROARE: nu am putut citi dialoguri.dlg";
        }
        for (const auto& s : db.speakers) portraits.push_back(LoadTexture(Asset(s.portrait), false));

        // starea salvata (daca exista): inclusiv conversatia in curs
        if (LoadState(storage::Load("p30_stare"), state)) {
            Note("Joc incarcat din salvare.");
            if (!state.dialog.empty()) {
                const int d = FindDialogue(state.dialog);
                if (d >= 0 && state.node >= 0 && state.node < static_cast<int>(db.dialogues[static_cast<std::size_t>(d)].nodes.size())) {
                    talk.dialog = d;
                    talk.node = state.node;
                    talk.reveal = 1e6f;
                    talk.person = PersonOf(db.dialogues[static_cast<std::size_t>(d)].npc);
                    RefreshChoices();
                } else {
                    state.dialog.clear();
                }
            }
        }
        gateAngle = state.flags.count("poarta") ? 1.75f : 0.0f;
        rig.Snap();
    }

    // ---------------------------------------------------------------------------------------------
    // Satul: terenul, drumul, casele, gardul cu poarta, personajele

    void BuildVillage()
    {
        terrain = Heightfield::FromNoise(129, 129, 1.0f, 3.0f, 0.03f, 4, 30);
        terrain.Flatten({0.0f, -4.0f}, {40.0f, 36.0f}, 0.0f, 14.0f); // satul e pe teren plat
        terrain.UpdateRange();
        terrainMesh.emplace(terrain.BuildMesh(1));

        Spline path({{0.0f, 0.0f, 40.0f}, {0.0f, 0.0f, 14.0f}, {0.0f, 0.0f, 3.5f}, {1.5f, 0.0f, -6.0f}, {0.0f, 0.0f, -18.0f}, {0.0f, 0.0f, -34.0f}, {-2.0f, 0.0f, -50.0f}}, false);
        roadMesh.emplace(path.BuildRibbon(3.0f, 1.0f, 3.0f, 0.03f));
        Spline side({{-9.0f, 0.0f, 3.0f}, {-3.0f, 0.0f, 2.0f}, {3.0f, 0.0f, 1.0f}, {12.0f, 0.0f, 2.0f}}, false);
        sideRoadMesh.emplace(side.BuildRibbon(2.2f, 1.0f, 3.0f, 0.025f));

        houses = {{{-14.0f, 0.0f, -10.0f}, 0.0f}, {{13.0f, 0.0f, -11.0f}, 0.0f}, {{-15.0f, 0.0f, 11.0f}, 1.57f}, {{15.0f, 0.0f, 9.0f}, -1.57f}};
        for (const auto& [p, yaw] : houses) {
            const bool turned = std::abs(yaw) > 0.5f;
            const glm::vec2 half = turned ? glm::vec2(2.6f, 3.1f) : glm::vec2(3.1f, 2.6f);
            obstacles.push_back({glm::vec2(p.x, p.z) - half, glm::vec2(p.x, p.z) + half});
        }
        obstacles.push_back({{-1.0f, -1.0f}, {1.0f, 1.0f}});                         // fantana
        obstacles.push_back({{1.6f, -2.0f}, {2.4f, 0.0f}});                           // banca
        anvil = {11.0f, 0.0f, 2.0f};
        obstacles.push_back({{10.6f, 1.6f}, {11.4f, 2.4f}});
        forge = {13.5f, 4.2f, -10.0f};
        stall = {-8.0f, 0.0f, 4.0f};
        obstacles.push_back({{-9.3f, 3.5f}, {-6.7f, 4.5f}});
        rock = {24.0f, 0.0f, 18.0f};
        obstacles.push_back({{21.8f, 16.4f}, {26.5f, 20.0f}});
        orePos = {21.0f, 0.0f, 15.5f};
        ringPos = {1.6f, 0.0f, 1.7f};

        // gardul (z = -30), cu poarta de 4 m in mijloc
        std::vector<glm::mat4> fences;
        for (float x = -61.5f; x < 61.0f; x += 3.0f) {
            if (std::abs(x) < 3.0f) continue;
            fences.push_back(glm::translate(glm::mat4(1.0f), {x, Ground(x, -30.0f), -30.0f}));
        }
        fenceInstances.Set(fences);
        obstacles.push_back({{-64.0f, -30.3f}, {-2.0f, -29.7f}});
        obstacles.push_back({{2.0f, -30.3f}, {64.0f, -29.7f}});

        std::vector<glm::mat4> trees;
        std::vector<glm::vec4> treeColors;
        std::uint32_t r = 3030;
        for (int i = 0; i < 900 && trees.size() < 260; ++i) {
            const glm::vec2 p((Random01(r) - 0.5f) * 124.0f, (Random01(r) - 0.5f) * 124.0f);
            const bool forest = p.y < -34.0f && std::abs(p.x) > 4.0f;                   // padurea de dincolo de poarta
            const bool edge = std::abs(p.x) > 34.0f || p.y > 40.0f;
            if (!forest && !edge) continue;
            if (forest && std::abs(p.x + 1.0f) < 4.0f) continue;                         // drumul prin padure
            const float s = 0.8f + 0.6f * Random01(r);
            trees.push_back(glm::rotate(glm::scale(glm::translate(glm::mat4(1.0f), {p.x, Ground(p.x, p.y) - 0.1f, p.y}), glm::vec3(s)), Random01(r) * 6.28f, kUp));
            treeColors.push_back(glm::vec4(0.85f + 0.2f * Random01(r), 0.9f + 0.15f * Random01(r), 0.8f, 1.0f));
            if (!forest) obstacles.push_back({{p.x - 0.4f, p.y - 0.4f}, {p.x + 0.4f, p.y + 0.4f}});
        }
        treeInstances.Set(trees, treeColors);

        // personajele (speaker = indicele din dialoguri.dlg)
        people.clear();
        Person toma{.speaker = 1, .pos = {2.0f, 0.0f, -2.6f}, .clothes = {0.45f, 0.4f, 0.3f, 1.0f}, .hair = {0.9f, 0.9f, 0.88f, 1.0f}, .extra = 0, .extraColor = {0.92f, 0.92f, 0.9f, 1.0f}};
        toma.homeYaw = YawTo({-1.0f, 0.4f});
        Person ilie{.speaker = 2, .pos = {11.9f, 0.0f, 2.9f}, .clothes = {0.35f, 0.3f, 0.26f, 1.0f}, .hair = {0.12f, 0.1f, 0.08f, 1.0f}, .extra = 3, .extraColor = {0.3f, 0.22f, 0.15f, 1.0f}, .hammering = true};
        ilie.homeYaw = YawTo({-0.9f, -0.9f});
        Person ana{.speaker = 3, .pos = {-8.0f, 0.0f, 5.3f}, .clothes = {0.75f, 0.22f, 0.26f, 1.0f}, .extra = 2, .extraColor = {0.75f, 0.22f, 0.26f, 1.0f}};
        ana.homeYaw = YawTo({0.0f, -1.0f});
        Person radu{.speaker = 4, .pos = {3.6f, 0.0f, -28.4f}, .clothes = {0.25f, 0.42f, 0.3f, 1.0f}, .extra = 1, .extraColor = {0.75f, 0.77f, 0.8f, 1.0f}};
        radu.homeYaw = YawTo({-0.4f, 1.0f});
        for (Person p : {toma, ilie, ana, radu}) {
            p.pos.y = Ground(p.pos.x, p.pos.z);
            p.yaw = p.homeYaw;
            p.phase = static_cast<float>(people.size()) * 1.7f;
            people.push_back(p);
            obstacles.push_back({glm::vec2(p.pos.x, p.pos.z) - 0.35f, glm::vec2(p.pos.x, p.pos.z) + 0.35f});
        }
    }

    float Ground(float x, float z) const { return terrain.HeightAt(x, z); }

    int PersonOf(int speaker) const
    {
        for (std::size_t i = 0; i < people.size(); ++i) {
            if (people[i].speaker == speaker) return static_cast<int>(i);
        }
        return -1;
    }
    int FindDialogue(const std::string& id) const
    {
        for (std::size_t i = 0; i < db.dialogues.size(); ++i) {
            if (db.dialogues[i].id == id) return static_cast<int>(i);
        }
        return -1;
    }
    int DialogueOf(int speaker) const
    {
        for (std::size_t i = 0; i < db.dialogues.size(); ++i) {
            if (db.dialogues[i].npc == speaker) return static_cast<int>(i);
        }
        return -1;
    }
    std::string ItemName(const std::string& id) const
    {
        for (const auto& i : db.items) {
            if (i.id == id) return i.name;
        }
        return id;
    }
    std::string QuestTitle(const std::string& id) const
    {
        for (const auto& q : db.quests) {
            if (q.id == id) return q.title;
        }
        return id;
    }
    int Level() const { return 1 + state.xp / 100; }
    int ItemCount(const std::string& id) const
    {
        const auto it = state.items.find(id);
        return it == state.items.end() ? 0 : it->second;
    }
    int QuestState(const std::string& id) const
    {
        const auto it = state.quests.find(id);
        return it == state.quests.end() ? 0 : it->second;
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 4: conditiile si evenimentele

    // Cerinta 4: o conditie (din alegeri sau din intrarile dialogului).
    bool Check(const Condition& c) const
    {
        (void)c;
        // TODO (cerinta 4): mereu, are obiectul (ItemCount >= valoare), sarcina activa / terminata
        // (QuestState), a ales ("dialog:nod:alegere" in state.chosen), semnal (state.flags), nivel minim, bani
        // minim, a vorbit cu (state.talked); c.negate inverseaza rezultatul.
        return true;
    }
    bool CheckAll(const std::vector<Condition>& conds) const
    {
        return std::all_of(conds.begin(), conds.end(), [&](const Condition& c) { return Check(c); });
    }

    void Note(const std::string& text)
    {
        state.journal.push_back(text);
        if (state.journal.size() > 8) state.journal.erase(state.journal.begin());
        toast = text;
        toastTime = 3.5f;
    }

    // Cerinta 4: un eveniment declansat de un nod sau de o alegere.
    void Apply(const Event& e)
    {
        // TODO (cerinta 4): incepe / termina sarcina (state.quests: 1 activa, 2 terminata), primeste / da
        // obiectul (state.items), deschide magazinul (shop = e.key), experienta (cu nivel nou la fiecare 100:
        // banner, sunetul sounds.level), bani, semnal (state.flags). Notati fiecare eveniment cu Note(...) si
        // folositi sunetele (sounds.quest, sounds.item, sounds.coins).
        if (e.type == Ev::OpenShop) shop = e.key;
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 3: conversatia (ramificarea) si cerinta 5: persistenta

    struct Talk {
        int dialog = -1, node = -1, person = -1;
        float reveal = 0.0f;
        int lastBlip = 0;
        std::vector<int> choices; // indicii alegerilor vizibile (cu conditiile indeplinite)
    };

    void SaveGame()
    {
        state.dialog = talk.dialog >= 0 ? db.dialogues[static_cast<std::size_t>(talk.dialog)].id : "";
        state.node = talk.node;
        state.playerPos = player.pos;
        state.playerYaw = player.yaw;
        storage::Save("p30_stare", WriteState(state));
    }

    void NewGame()
    {
        storage::Remove("p30_stare");
        state = GameState{};
        talk = Talk{};
        shop.clear();
        player.pos = state.playerPos;
        player.yaw = state.playerYaw;
        gateAngle = 0.0f;
        storage::StopSpeaking();
        Note("Joc nou.");
        rig.Snap();
    }

    void StartDialogue(int d, int person)
    {
        // TODO (cerinta 3): nodul de inceput = nodul primei intrari (dl.entries) cu conditiile indeplinite
        // (CheckAll), ca personajul sa-si aminteasca ce s-a intamplat. Deocamdata: nodul 0.
        talk = Talk{};
        talk.dialog = d;
        talk.person = person;
        EnterNode(db.dialogues[static_cast<std::size_t>(d)].nodes.empty() ? -1 : 0);
    }

    void EnterNode(int n)
    {
        const Dialogue& dl = db.dialogues[static_cast<std::size_t>(talk.dialog)];
        if (n < 0 || n >= static_cast<int>(dl.nodes.size())) {
            EndDialogue();
            return;
        }
        talk.node = n;
        talk.reveal = 0.0f;
        talk.lastBlip = 0;
        // TODO (cerinta 3): evenimentele nodului (node.events, cu Apply).
        RefreshChoices();
        SaveGame();
    }

    void RefreshChoices()
    {
        // TODO (cerinta 4): doar alegerile cu conditiile indeplinite (CheckAll(choice.conds)).
        talk.choices.clear();
        const Node& node = db.dialogues[static_cast<std::size_t>(talk.dialog)].nodes[static_cast<std::size_t>(talk.node)];
        for (std::size_t i = 0; i < node.choices.size(); ++i) talk.choices.push_back(static_cast<int>(i));
    }

    void Choose(int i)
    {
        const Dialogue& dl = db.dialogues[static_cast<std::size_t>(talk.dialog)];
        const Choice& c = dl.nodes[static_cast<std::size_t>(talk.node)].choices[static_cast<std::size_t>(i)];
        // TODO (cerinta 3): retineti alegerea (state.chosen: "dialog:nod:alegere", pentru conditiile "a ales")
        // si aplicati evenimentele alegerii (c.events); sunetul sounds.click.
        EnterNode(c.next);
    }

    void Continue()
    {
        const Node& node = db.dialogues[static_cast<std::size_t>(talk.dialog)].nodes[static_cast<std::size_t>(talk.node)];
        if (talk.reveal < static_cast<float>(node.text.size())) {
            talk.reveal = 1e6f;
            return;
        }
        if (!talk.choices.empty()) return;
        audio.Play(sounds.page, 0.5f);
        EnterNode(node.next);
    }

    void EndDialogue()
    {
        if (talk.dialog >= 0) state.talked.insert(db.dialogues[static_cast<std::size_t>(talk.dialog)].id);
        talk = Talk{};
        storage::StopSpeaking();
        SaveGame();
    }

    // Extindere: semnul de deasupra personajului (2 = "?" o sarcina se poate preda, 1 = "!" sarcina noua).
    int QuestMarker(int speaker) const
    {
        (void)speaker;
        return 0;
    }

    // ---------------------------------------------------------------------------------------------
    // Jucatorul si lumea

    glm::vec2 Collide(glm::vec2 p) const
    {
        const float r = 0.35f;
        auto blocked = obstacles;
        if (gateAngle < 1.2f) blocked.push_back({{-2.0f, -30.3f}, {2.0f, -29.7f}}); // poarta inchisa
        for (const auto& b : blocked) {
            const glm::vec2 lo = b.min - r, hi = b.max + r;
            if (p.x <= lo.x || p.x >= hi.x || p.y <= lo.y || p.y >= hi.y) continue;
            const float dl = p.x - lo.x, dr = hi.x - p.x, dd = p.y - lo.y, du = hi.y - p.y;
            const float m = std::min({dl, dr, dd, du});
            if (m == dl) p.x = lo.x;
            else if (m == dr) p.x = hi.x;
            else if (m == dd) p.y = lo.y;
            else p.y = hi.y;
        }
        return glm::clamp(p, glm::vec2(-60.0f), glm::vec2(60.0f));
    }

    void UpdatePlayer(const Input& in, float dt)
    {
        player.moving = false;
        if (talk.dialog >= 0 || in.GuiWantsKeyboard()) return;
        float turn = 0.0f, move = 0.0f;
        if (in.IsKeyDown(GLFW_KEY_A) || in.IsKeyDown(GLFW_KEY_LEFT)) turn += 1.0f;
        if (in.IsKeyDown(GLFW_KEY_D) || in.IsKeyDown(GLFW_KEY_RIGHT)) turn -= 1.0f;
        if (in.IsKeyDown(GLFW_KEY_W) || in.IsKeyDown(GLFW_KEY_UP)) move += 1.0f;
        if (in.IsKeyDown(GLFW_KEY_S) || in.IsKeyDown(GLFW_KEY_DOWN)) move -= 0.6f;
        const float speed = in.IsKeyDown(GLFW_KEY_LEFT_SHIFT) ? 6.0f : 3.2f;
        player.yaw += turn * 2.4f * dt;
        if (move != 0.0f) {
            const glm::vec2 fwd(-std::sin(player.yaw), -std::cos(player.yaw));
            const glm::vec2 p = Collide(glm::vec2(player.pos.x, player.pos.z) + fwd * move * speed * dt);
            player.pos = {p.x, Ground(p.x, p.y), p.y};
            player.moving = true;
            player.phase += speed * dt * 2.2f;
            stepTimer -= dt * speed / 3.2f;
            if (stepTimer <= 0.0f) {
                stepTimer = 0.45f;
                audio.Play(sounds.step, 0.25f, 0.9f + 0.2f * Random01(rng));
            }
        }
    }

    // Cel mai apropiat personaj (sau obiect) in fata jucatorului, la mai putin de 3 m.
    void FindInteraction()
    {
        nearPerson = -1;
        nearPickup = -1;
        float best = 3.0f;
        const glm::vec2 p(player.pos.x, player.pos.z), fwd(-std::sin(player.yaw), -std::cos(player.yaw));
        for (std::size_t i = 0; i < people.size(); ++i) {
            const glm::vec2 d = glm::vec2(people[i].pos.x, people[i].pos.z) - p;
            const float l = glm::length(d);
            if (l < best && glm::dot(d / std::max(l, 1e-3f), fwd) > 0.2f) best = l, nearPerson = static_cast<int>(i);
        }
        if (RingVisible() && glm::distance(p, glm::vec2(ringPos.x, ringPos.z)) < 1.8f) nearPickup = 0;
        if (!state.flags.count("minereu_luat") && glm::distance(p, glm::vec2(orePos.x, orePos.z)) < 2.2f) nearPickup = 1;
    }
    bool RingVisible() const { return QuestState("inel") == 1 && ItemCount("inel") == 0; }

    void Pickup()
    {
        if (nearPickup == 0) Apply({Ev::GiveItem, "inel", 1});
        if (nearPickup == 1) {
            Apply({Ev::GiveItem, "minereu", 1});
            state.flags.insert("minereu_luat");
        }
        SaveGame();
    }

    void UpdatePeople(float dt)
    {
        (void)dt;
        // Extindere: personajele se intorc spre jucator (p.yaw) si gesticuleaza cand vorbesc (p.gesture, 0..1).
        // ciocanul lui Ilie se aude doar cand bate (nu cand vorbeste)
        const Person& ilie = people[1];
        audio.SetVolume(hammerVoice, talk.person == 1 || glm::distance(player.pos, ilie.pos) < 4.0f ? 0.0f : 0.6f);
    }

    // ---------------------------------------------------------------------------------------------

    void OnUpdate(float dt) override
    {
        dt = std::min(dt, 0.1f);
        const Input& in = GetInput();
        if (!in.GuiWantsKeyboard()) {
            if (in.WasKeyPressed(GLFW_KEY_F2)) showEditor = !showEditor;
            if (in.WasKeyPressed(GLFW_KEY_J)) showJournal = !showJournal;
            if (talk.dialog >= 0) {
                if (in.WasKeyPressed(GLFW_KEY_SPACE) || in.WasKeyPressed(GLFW_KEY_ENTER)) Continue();
                for (int k = 0; k < 9 && talk.dialog >= 0; ++k) {
                    const Node& n = db.dialogues[static_cast<std::size_t>(talk.dialog)].nodes[static_cast<std::size_t>(talk.node)];
                    if (in.WasKeyPressed(GLFW_KEY_1 + k) && k < static_cast<int>(talk.choices.size()) && talk.reveal >= static_cast<float>(n.text.size()))
                        Choose(talk.choices[static_cast<std::size_t>(k)]);
                }
                if (in.WasKeyPressed(GLFW_KEY_ESCAPE)) EndDialogue();
            } else if (in.WasKeyPressed(GLFW_KEY_E) && shop.empty()) {
                if (nearPerson >= 0) {
                    const int d = DialogueOf(people[static_cast<std::size_t>(nearPerson)].speaker);
                    if (d >= 0) StartDialogue(d, nearPerson);
                } else if (nearPickup >= 0) {
                    Pickup();
                }
            }
        }
        UpdatePlayer(in, dt);
        FindInteraction();
        UpdatePeople(dt);

        // textul apare litera cu litera; un sunet scurt la cateva litere (daca vocea sintetizata e oprita)
        if (talk.dialog >= 0) {
            const Node& n = db.dialogues[static_cast<std::size_t>(talk.dialog)].nodes[static_cast<std::size_t>(talk.node)];
            const float before = talk.reveal;
            talk.reveal += dt * textSpeed;
            if (n.speaker >= 0 && before < static_cast<float>(n.text.size()) && static_cast<int>(talk.reveal) / 3 > talk.lastBlip) {
                talk.lastBlip = static_cast<int>(talk.reveal) / 3;
                const float pitch = n.speaker == 1 ? 0.75f : n.speaker == 3 ? 1.35f : n.speaker == 0 ? 1.1f : 0.95f;
                audio.Play(sounds.voice, 0.35f, pitch * (0.92f + 0.16f * Random01(rng)));
            }
        }

        // poarta se deschide dupa semnalul "poarta"
        if (state.flags.count("poarta") && gateAngle < 1.75f) {
            if (gateAngle == 0.0f) audio.Play3D(sounds.gate, {0.0f, 1.0f, -30.0f}, 0.8f, 1.0f, false, 8.0f);
            gateAngle = std::min(1.75f, gateAngle + dt * 0.6f);
        }

        // camera: din spatele jucatorului (extindere: in dialog se apropie, peste umarul jucatorului)
        const glm::mat4 target = glm::rotate(glm::translate(glm::mat4(1.0f), player.pos), player.yaw, kUp);
        rig.Update(in, dt, target);
        audio.SetListener(camera);

        toastTime = std::max(0.0f, toastTime - dt);
        bannerTime = std::max(0.0f, bannerTime - dt);
        saveTimer += dt;
        if (saveTimer > 5.0f) {
            saveTimer = 0.0f;
            SaveGame();
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Desenarea

    void DrawPerson(const Person& p, bool shadowPass, float t)
    {
        const bool walking = &p == &player && player.moving;
        glm::mat4 base = glm::rotate(glm::translate(glm::mat4(1.0f), p.pos), p.yaw, kUp);
        if (walking) base = glm::translate(base, {0.0f, std::abs(std::sin(p.phase * 3.0f)) * 0.04f, 0.0f});
        const Material cloth{.color = p.clothes, .texture = &atlas, .specular = 0.1f};
        const Material rest{.texture = &atlas, .specular = 0.15f};
        auto draw = [&](const Mesh& m, const glm::mat4& model, const Material& mat) {
            (void)shadowPass;
            lit.Draw(m, model, mat);
        };
        // capul: da din cap cand vorbeste
        const float nod = 0.06f * p.gesture * std::sin(t * 7.0f + p.phase);
        const glm::mat4 head = glm::translate(glm::rotate(glm::translate(base, {0.0f, 1.45f, 0.0f}), nod, glm::vec3(1, 0, 0)), {0.0f, -1.45f, 0.0f});
        draw(*bodyCloth, base, cloth);
        draw(*bodyRest, base, rest);
        if (p.extra != 1 && p.extra != 2) draw(*hairMesh, head, Material{.color = p.hair, .texture = &atlas, .specular = 0.2f});
        if (p.extra >= 0) {
            const Material em{.color = p.extraColor, .texture = &atlas, .specular = p.extra == 1 ? 0.6f : 0.1f};
            draw(*extras[static_cast<std::size_t>(p.extra)], p.extra == 3 ? base : head, em);
        }
        // bratele: mers (balans), gesturi (bratul drept ridicat, mana deschisa), ciocanul lui Ilie
        float right = 0.0f, left = 0.0f, rightOut = 0.0f;
        if (walking) right = 0.5f * std::sin(p.phase * 3.0f), left = -right;
        if (p.gesture > 0.01f) {
            right = glm::mix(right, -1.1f + 0.35f * std::sin(t * 3.1f + p.phase), p.gesture);
            rightOut = 0.35f * p.gesture;
            left = glm::mix(left, -0.35f + 0.2f * std::sin(t * 2.3f), p.gesture * 0.6f);
        } else if (p.hammering && p.gesture < 0.01f && glm::distance(p.pos, player.pos) > 4.0f) {
            const float cycle = std::fmod(t, 0.6f) / 0.6f;
            right = -1.9f + 1.4f * (cycle < 0.15f ? cycle / 0.15f : 1.0f - (cycle - 0.15f) / 0.85f) * 1.0f;
        }
        const glm::mat4 rArm = glm::rotate(glm::rotate(glm::translate(base, {0.28f, 1.38f, 0.0f}), -rightOut, glm::vec3(0, 0, 1)), right, glm::vec3(1, 0, 0));
        const glm::mat4 lArm = glm::rotate(glm::rotate(glm::translate(base, {-0.28f, 1.38f, 0.0f}), left, glm::vec3(1, 0, 0)), 3.14159f, kUp);
        for (const auto& arm : {rArm, lArm}) {
            draw(*armCloth, arm, cloth);
            draw(*armRest, arm, rest);
        }
    }

    void DrawScene(bool shadowPass, float t)
    {
        auto draw = [&](const Mesh& m, const glm::mat4& model, const Material& mat) {
            (void)shadowPass;
            lit.Draw(m, model, mat);
        };
        const Material wood{.texture = &atlas, .specular = 0.15f};
        if (!shadowPass) {
            lit.Draw(*terrainMesh, glm::mat4(1.0f), Material{.texture = &grass, .uvScale = glm::vec2(30.0f), .specular = 0.05f});
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(-1.0f, -2.0f);
            lit.Draw(*roadMesh, glm::mat4(1.0f), Material{.texture = &road, .specular = 0.05f});
            lit.Draw(*sideRoadMesh, glm::mat4(1.0f), Material{.texture = &road, .specular = 0.05f});
            glDisable(GL_POLYGON_OFFSET_FILL);
        }
        for (const auto& [p, yaw] : houses) draw(*houseMesh, glm::rotate(glm::translate(glm::mat4(1.0f), p), yaw, kUp), wood);
        draw(*wellMesh, glm::mat4(1.0f), wood);
        draw(*benchMesh, glm::rotate(glm::translate(glm::mat4(1.0f), {2.0f, 0.0f, -1.0f}), 1.57f, kUp), wood);
        draw(*anvilMesh, glm::rotate(glm::translate(glm::mat4(1.0f), anvil), 0.8f, kUp), Material{.texture = &atlas, .shininess = 48.0f, .specular = 0.6f});
        draw(*stallMesh, glm::rotate(glm::translate(glm::mat4(1.0f), stall), 3.14159f, kUp), wood);
        draw(*rockMesh, glm::translate(glm::mat4(1.0f), rock + glm::vec3(0.0f, Ground(rock.x, rock.z) - 0.3f, 0.0f)), wood);
        if (!state.flags.count("minereu_luat")) draw(*oreMesh, glm::translate(glm::mat4(1.0f), orePos + glm::vec3(0.0f, Ground(orePos.x, orePos.z), 0.0f)), wood);
        if (RingVisible()) draw(*ringMesh, glm::rotate(glm::translate(glm::mat4(1.0f), ringPos + glm::vec3(0.0f, Ground(ringPos.x, ringPos.z) + 0.02f, 0.0f)), t, kUp),
                                Material{.texture = &atlas, .emissive = {0.25f, 0.2f, 0.05f}, .shininess = 64.0f, .specular = 0.9f});
        // poarta: doua aripi cu balamalele la x = -2 si x = +2
        draw(*gateMesh, glm::rotate(glm::translate(glm::mat4(1.0f), {-2.0f, Ground(-2.0f, -30.0f), -30.0f}), gateAngle, kUp), wood);
        draw(*gateMesh, glm::rotate(glm::translate(glm::mat4(1.0f), {2.0f, Ground(2.0f, -30.0f), -30.0f}), 3.14159f - gateAngle, kUp), wood);
        lit.DrawInstanced(*treeMesh, treeInstances, Material{.texture = &atlas, .specular = 0.05f, .vertexColor = true});
        lit.DrawInstanced(*fenceMesh, fenceInstances, wood);
        for (const auto& p : people) DrawPerson(p, shadowPass, t);
        DrawPerson(player, shadowPass, t);
        if (!shadowPass) { // semnele de deasupra personajelor
            for (const auto& p : people) {
                const int m = QuestMarker(p.speaker);
                if (m == 0 || talk.person >= 0) continue;
                const glm::mat4 model = glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), p.pos + glm::vec3(0.0f, 2.15f + 0.08f * std::sin(t * 2.5f), 0.0f)), t * 1.5f, kUp), glm::vec3(1.5f));
                const glm::vec3 glow = m == 2 ? glm::vec3(1.2f, 1.0f, 0.2f) : glm::vec3(1.4f, 0.7f, 0.1f);
                lit.Draw(m == 2 ? *questionMesh : *exclamMesh, model, Material{.texture = &atlas, .emissive = glow, .unlit = true});
            }
        }
    }

    void OnRender() override
    {
        const float t = static_cast<float>(Time());
        const Environment env = DayNight(10.5f, 0.004f);
        frame->SetCamera(camera, AspectRatio());
        frame->SetEnvironment(env);
        frame->SetTime(t);
        frame->SetLights(LightSet{});
        // TODO (cerintele comune): umbrele (shadow mapping) caselor, copacilor, gardului si personajelor, de la
        // soare, in jurul jucatorului.
        frame->Upload();
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        DrawScene(false, t);
        sky.Draw(env, t, 0.45f);
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 2: interfata dialogului

    static ImTextureID Tex(const gl::Texture2D& t) { return (ImTextureID)(intptr_t)t.Id(); }

    // Cerinta 2: cutia de dialog.
    void DialogBox()
    {
        const Dialogue& dl = db.dialogues[static_cast<std::size_t>(talk.dialog)];
        const Node& node = dl.nodes[static_cast<std::size_t>(talk.node)];
        // TODO (cerinta 2): cutia de dialog cu grafica din assets (cutie_dialog.png, nume.png, buton.png, desenate cu
        // ImGui::GetWindowDrawList()->AddImage): numele vorbitorului pe placuta, portretul (portraits[vorbitor],
        // daca showPortrait; nu la naratiune), textul care apare litera cu litera (talk.reveal), alegerile ca
        // butoane (cu tastele 1-9) si butonul de continuare. Fonturile mari: textFont, nameFont (ImGui::PushFont).
        const float W = static_cast<float>(Width()), H = static_cast<float>(Height());
        ImGui::SetNextWindowPos(ImVec2(W * 0.5f - 300.0f, H - 220.0f));
        ImGui::SetNextWindowSize(ImVec2(600.0f, 200.0f));
        ImGui::Begin("Dialog", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);
        if (node.speaker >= 0 && node.speaker < static_cast<int>(db.speakers.size())) ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.4f, 1.0f), "%s", db.speakers[static_cast<std::size_t>(node.speaker)].name.c_str());
        ImGui::TextWrapped("%s", node.text.substr(0, static_cast<std::size_t>(std::min(talk.reveal, static_cast<float>(node.text.size())))).c_str());
        for (std::size_t k = 0; k < talk.choices.size() && talk.dialog >= 0; ++k) {
            if (ImGui::Button(node.choices[static_cast<std::size_t>(talk.choices[k])].text.c_str())) Choose(talk.choices[k]);
        }
        if (talk.dialog >= 0 && talk.choices.empty() && ImGui::Button("Continua")) Continue();
        ImGui::End();
    }

    void ShopWindow()
    {
        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) * 0.5f - 170.0f, 80.0f), ImGuiCond_Appearing);
        ImGui::SetNextWindowSize(ImVec2(340.0f, 0.0f));
        bool open = true;
        ImGui::Begin("Magazinul Anei", &open, ImGuiWindowFlags_NoCollapse);
        ImGui::Text("Bani: %d", state.gold);
        ImGui::Separator();
        for (const auto& it : db.items) {
            if (it.price <= 0 || it.id == "sabie") continue;
            ImGui::PushID(it.id.c_str());
            ImGui::Text("%-18s %3d bani  (ai %d)", it.name.c_str(), it.price, ItemCount(it.id));
            ImGui::SameLine(270.0f);
            ImGui::BeginDisabled(state.gold < it.price);
            if (ImGui::SmallButton("Cumpara")) {
                state.gold -= it.price;
                state.items[it.id]++;
                audio.Play(sounds.coins, 0.5f);
                Note("Ai cumparat: " + it.name);
                SaveGame();
            }
            ImGui::EndDisabled();
            ImGui::PopID();
        }
        if (ImGui::Button("Inchide") || !open) shop.clear();
        ImGui::End();
    }

    void JournalWindow()
    {
        ImGui::SetNextWindowPos(ImVec2(10.0f, 120.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(300.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Jurnal (J)", &showJournal);
        ImGui::Text("Nivelul %d   experienta %d   bani %d", Level(), state.xp, state.gold);
        ImGui::ProgressBar(static_cast<float>(state.xp % 100) / 100.0f, ImVec2(-1.0f, 6.0f), "");
        ImGui::SeparatorText("Sarcini");
        bool any = false;
        for (const auto& q : db.quests) {
            const int s = QuestState(q.id);
            if (s == 0) continue;
            any = true;
            ImGui::TextColored(s == 2 ? ImVec4(0.5f, 0.9f, 0.5f, 1.0f) : ImVec4(1.0f, 0.85f, 0.4f, 1.0f), "%s %s", s == 2 ? "[x]" : "[ ]", q.title.c_str());
            if (s == 1) ImGui::TextWrapped("    %s", q.description.c_str());
        }
        if (!any) ImGui::TextDisabled("(nicio sarcina)");
        ImGui::SeparatorText("Obiecte");
        if (state.items.empty()) ImGui::TextDisabled("(nimic)");
        for (const auto& [id, n] : state.items) ImGui::BulletText("%s x%d", ItemName(id).c_str(), n);
        ImGui::SeparatorText("Ultimele evenimente");
        for (const auto& j : state.journal) ImGui::TextDisabled("%s", j.c_str());
        ImGui::End();
    }

    // ---------------------------------------------------------------------------------------------
    // Cerinta 5: editorul vizual (graful de noduri)

    void SaveDb()
    {
        storage::Save("p30_dialoguri", WriteDialogs(db));
        dbSource = "modificat in editor (salvat in browser)";
        Note("Dialogurile au fost salvate (binar, in browser).");
    }

    // Cerinta 5: editorul vizual.
    void EditorWindow()
    {
        ImGui::SetNextWindowPos(ImVec2(20.0f, 20.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(500.0f, 400.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Editorul de dialog (F2)", &showEditor);
        // TODO (cerinta 5): graful de noduri: fiecare nod un dreptunghi (la node.pos) cu vorbitorul si inceputul
        // textului, legaturile spre nodul urmator si spre nodurile alegerilor (ImDrawList::AddBezierCubic),
        // intrarile dialogului; tragerea nodurilor si a grafului. Nodul ales se editeaza: vorbitorul, textul,
        // urmatorul nod, evenimentele, alegerile (textul, nodul, conditiile, evenimentele); noduri noi / sterse
        // (refaceti indicii); salvarea in binar (SaveDb, cu WriteDialogs) si descarcarea (storage::Download).
        // Deocamdata: lista nodurilor.
        ImGui::TextDisabled("sursa: %s", dbSource.c_str());
        for (const auto& d : db.dialogues) {
            if (!ImGui::TreeNode(d.title.c_str())) continue;
            for (std::size_t i = 0; i < d.nodes.size(); ++i) {
                const Node& n = d.nodes[i];
                ImGui::TextWrapped("#%d [%s] %s -> %d", static_cast<int>(i), n.speaker < 0 ? "naratiune" : db.speakers[static_cast<std::size_t>(n.speaker)].name.c_str(), n.text.c_str(), n.next);
                for (const auto& c : n.choices) ImGui::BulletText("%s -> %d", c.text.c_str(), c.next);
            }
            ImGui::TreePop();
        }
        ImGui::End();
    }

    void OnGui() override
    {
        char line[200];
        std::snprintf(line, sizeof line, "nivelul %d   bani %d   camera: %s", Level(), state.gold, rig.ModeName());
        Hud("Proiect 30 - Modul de dialog",
            {"WASD / sageti: mers (Shift: alergare)   E: vorbeste / ia   Spatiu: continua   1-9: alegerea   Esc: iese din dialog",
             "J: jurnalul   F2: editorul de dialog   C: camera", line});
        if (bannerTime > 0.0f) HudBanner(banner, {1.0f, 0.9f, 0.4f, std::min(1.0f, bannerTime)});

        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) - 290.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(280.0f, 0.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Optiuni");
        audio.Gui();
        ImGui::Checkbox("portretul in dialog", &showPortrait);
        ImGui::SetNextItemWidth(120.0f);
        ImGui::SliderFloat("viteza textului", &textSpeed, 10.0f, 120.0f, "%.0f lit/s");
        if (ImGui::Button("Editorul (F2)")) showEditor = !showEditor;
        ImGui::SameLine();
        if (ImGui::Button("Jurnalul (J)")) showJournal = !showJournal;
        // TODO (cerinta 1): salvarea si jocul nou functioneaza dupa ce scrieti WriteState / LoadState.
        if (ImGui::Button("Salveaza jocul")) SaveGame(), Note("Joc salvat.");
        ImGui::SameLine();
        if (ImGui::Button("Joc nou")) NewGame();
        ImGui::TextDisabled("alegeri retinute: %d, conversatii: %d", static_cast<int>(state.chosen.size()), static_cast<int>(state.talked.size()));
        ImGui::End();

        if (showJournal) JournalWindow();
        if (talk.dialog >= 0) {
            DialogBox();
        } else if (nearPerson >= 0 || nearPickup >= 0) {
            std::string prompt = nearPerson >= 0 ? "E: vorbeste cu " + db.speakers[static_cast<std::size_t>(people[static_cast<std::size_t>(nearPerson)].speaker)].name
                                                 : nearPickup == 0 ? "E: ia inelul" : "E: ia minereul";
            ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) * 0.5f, static_cast<float>(Height()) - 90.0f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            ImGui::Begin("##prompt", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs);
            ImGui::PushFont(textFont);
            ImGui::TextUnformatted(prompt.c_str());
            ImGui::PopFont();
            ImGui::End();
        }
        if (!shop.empty()) ShopWindow();
        if (toastTime > 0.0f && talk.dialog < 0) {
            ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Width()) * 0.5f, 120.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));
            ImGui::SetNextWindowBgAlpha(0.6f * std::min(1.0f, toastTime));
            ImGui::Begin("##toast", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs);
            ImGui::TextUnformatted(toast.c_str());
            ImGui::End();
        }
        if (showEditor) EditorWindow();
    }

    std::optional<FrameUniforms> frame;
    LitRenderer lit;
    Sky sky;
    Audio audio;
    struct { int birds = -1, wind = -1, step = -1, hammer = -1, voice = -1, page = -1, item = -1, coins = -1, quest = -1, level = -1, gate = -1, click = -1; } sounds;
    int hammerVoice = -1;
    ImFont* textFont = nullptr;
    ImFont* nameFont = nullptr;

    gl::Texture2D atlas, grass, road, boxTexture, plateTexture, buttonTexture;
    std::vector<gl::Texture2D> portraits;
    std::unique_ptr<Mesh> bodyCloth, bodyRest, hairMesh, armCloth, armRest, houseMesh, wellMesh, treeMesh, fenceMesh, gateMesh, benchMesh, anvilMesh, stallMesh, rockMesh, oreMesh, ringMesh,
        exclamMesh, questionMesh;
    std::array<std::unique_ptr<Mesh>, 4> extras;
    std::optional<Mesh> terrainMesh, roadMesh, sideRoadMesh;
    InstanceBuffer treeInstances, fenceInstances;

    Heightfield terrain;
    std::vector<std::pair<glm::vec3, float>> houses;
    std::vector<Box2> obstacles;
    glm::vec3 anvil{0.0f}, forge{0.0f}, stall{0.0f}, rock{0.0f}, orePos{0.0f}, ringPos{0.0f};
    std::vector<Person> people;
    struct PlayerState : Person {
        bool moving = false;
    } player{{.speaker = 0, .pos = {0.0f, 0.0f, 12.0f}, .clothes = {0.25f, 0.38f, 0.62f, 1.0f}}};
    float gateAngle = 0.0f, stepTimer = 0.0f, saveTimer = 0.0f;
    int nearPerson = -1, nearPickup = -1;

    DialogDB db;
    std::string dbSource;
    GameState state;
    Talk talk;
    std::string shop;
    bool showPortrait = true, showEditor = false, showJournal = true;
    float textSpeed = 45.0f;
    std::string toast, banner;
    float toastTime = 0.0f, bannerTime = 0.0f;
    std::uint32_t rng = 3030;

    Camera camera;
    CameraRig rig{camera};
};

int main()
{
    static DialogApp app;
    return app.Run();
}
