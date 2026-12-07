#pragma once

// WebXR din C++ (Emscripten): sesiunea "immersive-vr", pozele ochilor si ale controlerelor.
//
// WebXR este un API JavaScript, deci legatura se face prin EM_JS (WebXR.cpp):
//   1. butonul "Intra in VR" (HTML, peste canvas) cere sesiunea; browserul o da doar dupa un gest al utilizatorului
//   2. contextul WebGL al aplicatiei devine "compatibil XR" (makeXRCompatible) si se creeaza un XRWebGLLayer:
//      framebuffer-ul in care se deseneaza imaginea pentru casca (cei doi ochi, unul langa altul)
//   3. framebuffer-ul WebXR este inregistrat in tabela GL a Emscripten, ca sa poata fi legat cu glBindFramebuffer
//   4. la fiecare cadru XR (session.requestAnimationFrame, NU requestAnimationFrame-ul paginii) se scriu in
//      memoria WebAssembly matricile de vedere si proiectie ale fiecarui ochi, viewport-urile, poza capului si
//      a controlerelor (mana stanga/dreapta) si starea butoanelor, apoi se apeleaza functia C++ XrFrame()
// Toate pozele sunt in spatiul de referinta "local-floor": originea pe podea, unde a pornit utilizatorul.
// Aplicatia le inmulteste cu matricea "rig" (pozitia si orientarea utilizatorului in biserica), pe care o
// schimba teleportarea si rotirea in trepte.

#include <proiect/Common.h>

#include <functional>

namespace xr {

using namespace webgl3d;

struct View {
    glm::mat4 view{1.0f};         // spatiul de referinta -> ochi
    glm::mat4 projection{1.0f};
    glm::ivec4 viewport{0};       // x, y, latime, inaltime in framebuffer-ul XR
};

struct Hand {
    bool active = false;
    bool right = false;           // handedness
    glm::mat4 aim{1.0f};          // targetRaySpace: raza "laserului" (axa -Z locala)
    glm::mat4 grip{1.0f};         // gripSpace: unde se tine controlerul in mana
    float trigger = 0.0f;         // butonul 0 (tragaciul)
    float squeeze = 0.0f;         // butonul 1 (prinderea)
    glm::vec2 stick{0.0f};        // joystick-ul (axele 2 si 3; sus = y negativ)
    bool buttonA = false;         // butonul 4 (A / X)
};

struct Frame {
    double time = 0.0;            // milisecunde
    int framebuffer = 0;          // id-ul GL al framebuffer-ului XR (pentru glBindFramebuffer)
    int width = 0, height = 0;    // dimensiunea lui
    int viewCount = 0;
    View views[2];
    glm::mat4 head{1.0f};         // poza capului (viewer)
    Hand hands[2];
};

enum class Status { Unknown, Supported, Unsupported };

// Verifica daca browserul are WebXR (cu casca sau emulator) si adauga butonul HTML "Intra in VR".
// onFrame se apeleaza la fiecare cadru al sesiunii, cu datele cadrului.
void Init(std::function<void(const Frame&)> onFrame);
Status GetStatus();
bool Active();       // o sesiune immersive-vr este pornita
void RequestSession(); // ca butonul (trebuie apelat la scurt timp dupa un click al utilizatorului)
void EndSession();
void ShowButton(bool visible); // butonul HTML (ascuns cu interfata, H)

} // namespace xr
