#pragma once

// Sunetul proiectelor: Web Audio API (din C++, prin EM_JS), fara biblioteci in plus.
//   - Load: un fisier WAV/OGG/MP3 din assets (decodat asincron de browser) -> id-ul sunetului
//   - Play / Play3D: o "voce" (o redare); cu loop = true ramane pornita (motor, vant, ploaie)
//   - vocea se poate modifica in fiecare cadru: volum, pitch (viteza de redare), pozitie 3D
//   - SetListener: ascultatorul = camera (sunetele 3D se aud din stanga/dreapta, mai incet de departe)
// Browserele pornesc sunetul abia dupa primul click sau prima tasta: pana atunci vocile asteapta.

#include <webgl3d/webgl3d.h>

#include <string>

namespace webgl3d::proiect {

class Audio {
public:
    void Init();
    int Load(const std::string& path);
    // Intoarce id-ul vocii (>= 0), sau -1 daca sunetul nu exista.
    int Play(int sound, float volume = 1.0f, float pitch = 1.0f, bool loop = false) const;
    // Sunet pozitionat in lume: 'distance' = distanta la care volumul incepe sa scada.
    int Play3D(int sound, const glm::vec3& position, float volume = 1.0f, float pitch = 1.0f, bool loop = false,
               float distance = 10.0f) const;
    void SetVolume(int voice, float volume) const;
    void SetPitch(int voice, float pitch) const;
    void SetPosition(int voice, const glm::vec3& position) const;
    void Stop(int voice) const;
    void SetListener(const Camera& camera) const;

    void SetMasterVolume(float volume);
    float MasterVolume() const { return master; }
    void SetMuted(bool muted);
    bool Muted() const { return muted; }
    // Fereastra ImGui mica: volumul general si "fara sunet" (tasta din aplicatie, de obicei M sau O).
    void Gui();

private:
    float master = 0.8f;
    bool muted = false;
};

} // namespace webgl3d::proiect
