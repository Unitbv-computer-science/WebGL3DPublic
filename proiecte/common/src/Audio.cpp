#include "proiect/Audio.h"

#include <fstream>
#include <iterator>
#include <vector>

#include <imgui.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

// Partea JavaScript: un AudioContext, un nod de castig general, buffer-ele decodate si vocile.
// O voce = sursa (AudioBufferSourceNode) -> castig -> [panner 3D] -> castigul general -> difuzoare.
// Browserele nu lasa un AudioContext sa porneasca inainte de un gest al utilizatorului: contextul se
// creeaza la primul click/tasta; pana atunci fisierele si vocile (cu parametrii lor) asteapta.
// clang-format off
EM_JS(void, js_audio_init, (), {
    if (Module.proiectAudio) return;
    const a = { ctx: null, master: null, volume: 1.0, bytes: [], buffers: [], voices: [], listener: null };
    Module.proiectAudio = a;
    a.decode = (id) => {
        a.ctx.decodeAudioData(a.bytes[id], (buffer) => {
            a.buffers[id] = buffer;
            a.voices.forEach(v => { if (v && v.sound === id) a.start(v); });
        }, () => console.warn('[sunet] nu pot decoda sunetul ' + id));
        a.bytes[id] = null;
    };
    a.nodes = (v) => {
        const ctx = a.ctx;
        v.gain = ctx.createGain();
        v.gain.gain.value = v.volume;
        if (v.spatial) {
            v.panner = ctx.createPanner();
            v.panner.panningModel = 'HRTF';
            v.panner.distanceModel = 'inverse';
            v.panner.refDistance = v.distance;
            v.panner.positionX.value = v.pos[0]; v.panner.positionY.value = v.pos[1]; v.panner.positionZ.value = v.pos[2];
            v.gain.connect(v.panner);
            v.panner.connect(a.master);
        } else {
            v.gain.connect(a.master);
        }
    };
    a.start = (v) => {
        const buffer = a.buffers[v.sound];
        if (!a.ctx || !buffer || v.src || v.stopped) return;
        if (!v.gain) a.nodes(v);
        const src = a.ctx.createBufferSource();
        src.buffer = buffer;
        src.loop = v.loop;
        src.playbackRate.value = v.pitch;
        src.connect(v.gain);
        src.onended = () => { if (!v.loop) { v.stopped = true; v.gain.disconnect(); } };
        src.start();
        v.src = src;
    };
    a.wake = () => {
        if (a.ctx) { if (a.ctx.state !== 'running') a.ctx.resume(); return; }
        const Ctx = window.AudioContext || window.webkitAudioContext;
        if (!Ctx) return;
        a.ctx = new Ctx();
        a.master = a.ctx.createGain();
        a.master.gain.value = a.volume;
        a.master.connect(a.ctx.destination);
        if (a.listener) a.setListener(a.listener);
        // sunetele scurte cerute inainte de gest s-au pierdut; buclele (motor, vant) pornesc acum
        a.voices.forEach(v => { if (v && !v.loop) v.stopped = true; });
        a.bytes.forEach((b, id) => { if (b) a.decode(id); });
    };
    a.setListener = (p) => {
        a.listener = p;
        if (!a.ctx) return;
        const l = a.ctx.listener;
        if (l.positionX) {
            l.positionX.value = p[0]; l.positionY.value = p[1]; l.positionZ.value = p[2];
            l.forwardX.value = p[3]; l.forwardY.value = p[4]; l.forwardZ.value = p[5];
            l.upX.value = p[6]; l.upY.value = p[7]; l.upZ.value = p[8];
        } else {
            l.setPosition(p[0], p[1], p[2]);
            l.setOrientation(p[3], p[4], p[5], p[6], p[7], p[8]);
        }
    };
    ['pointerdown', 'keydown', 'touchstart'].forEach(e => window.addEventListener(e, a.wake, true));
});

EM_JS(int, js_audio_load, (const unsigned char* data, int size), {
    const a = Module.proiectAudio;
    if (!a) return -1;
    const id = a.bytes.length;
    a.bytes.push(HEAPU8.slice(data, data + size).buffer);
    a.buffers.push(null);
    if (a.ctx) a.decode(id);
    return id;
});

EM_JS(int, js_audio_play, (int sound, float volume, float pitch, int loop, int spatial, float x, float y, float z, float distance), {
    const a = Module.proiectAudio;
    if (!a || sound < 0 || sound >= a.buffers.length) return -1;
    if (!a.ctx && !loop) return -1; // un efect scurt inainte de primul gest nu se mai aude oricum
    const v = { sound: sound, volume: volume, pitch: pitch, loop: !!loop, spatial: !!spatial, pos: [x, y, z],
                distance: distance, gain: null, panner: null, src: null, stopped: false };
    // refolosim locurile vocilor terminate, ca tabloul sa nu creasca la nesfarsit
    let id = a.voices.findIndex(o => !o || o.stopped);
    if (id < 0) { id = a.voices.length; a.voices.push(v); } else { a.voices[id] = v; }
    a.start(v);
    return id;
});

EM_JS(void, js_audio_set, (int voice, int what, float x, float y, float z), {
    const a = Module.proiectAudio;
    const v = a && a.voices[voice];
    if (!v || v.stopped) return;
    const t = a.ctx ? a.ctx.currentTime : 0;
    if (what === 0) { v.volume = x; if (v.gain) v.gain.gain.setTargetAtTime(x, t, 0.03); }
    else if (what === 1) { v.pitch = x; if (v.src) v.src.playbackRate.setTargetAtTime(x, t, 0.03); }
    else if (what === 2) {
        v.pos = [x, y, z];
        if (v.panner) { v.panner.positionX.value = x; v.panner.positionY.value = y; v.panner.positionZ.value = z; }
    }
    else if (what === 3) { v.stopped = true; if (v.src) v.src.stop(); if (v.gain) v.gain.disconnect(); }
});

EM_JS(void, js_audio_listener, (float px, float py, float pz, float fx, float fy, float fz, float ux, float uy, float uz), {
    const a = Module.proiectAudio;
    if (a) a.setListener([px, py, pz, fx, fy, fz, ux, uy, uz]);
});

EM_JS(void, js_audio_master, (float volume), {
    const a = Module.proiectAudio;
    if (!a) return;
    a.volume = volume;
    if (a.ctx) a.master.gain.setTargetAtTime(volume, a.ctx.currentTime, 0.05);
});
// clang-format on
#endif

namespace webgl3d::proiect {

void Audio::Init()
{
#ifdef __EMSCRIPTEN__
    js_audio_init();
    js_audio_master(master);
#endif
}

int Audio::Load(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        log::Warn("[sunet] lipseste {}", path);
        return -1;
    }
    const std::vector<unsigned char> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
#ifdef __EMSCRIPTEN__
    return js_audio_load(data.data(), static_cast<int>(data.size()));
#else
    return -1;
#endif
}

int Audio::Play(int sound, float volume, float pitch, bool loop) const
{
#ifdef __EMSCRIPTEN__
    return js_audio_play(sound, volume, pitch, loop ? 1 : 0, 0, 0.0f, 0.0f, 0.0f, 1.0f);
#else
    (void)sound, (void)volume, (void)pitch, (void)loop;
    return -1;
#endif
}

int Audio::Play3D(int sound, const glm::vec3& p, float volume, float pitch, bool loop, float distance) const
{
#ifdef __EMSCRIPTEN__
    return js_audio_play(sound, volume, pitch, loop ? 1 : 0, 1, p.x, p.y, p.z, distance);
#else
    (void)sound, (void)p, (void)volume, (void)pitch, (void)loop, (void)distance;
    return -1;
#endif
}

#ifdef __EMSCRIPTEN__
void Audio::SetVolume(int voice, float volume) const { if (voice >= 0) js_audio_set(voice, 0, volume, 0.0f, 0.0f); }
void Audio::SetPitch(int voice, float pitch) const { if (voice >= 0) js_audio_set(voice, 1, pitch, 0.0f, 0.0f); }
void Audio::SetPosition(int voice, const glm::vec3& p) const { if (voice >= 0) js_audio_set(voice, 2, p.x, p.y, p.z); }
void Audio::Stop(int voice) const { if (voice >= 0) js_audio_set(voice, 3, 0.0f, 0.0f, 0.0f); }
void Audio::SetListener(const Camera& c) const
{
    const glm::vec3 p = c.Position(), f = c.Forward(), u = c.Up();
    js_audio_listener(p.x, p.y, p.z, f.x, f.y, f.z, u.x, u.y, u.z);
}
#else
void Audio::SetVolume(int, float) const {}
void Audio::SetPitch(int, float) const {}
void Audio::SetPosition(int, const glm::vec3&) const {}
void Audio::Stop(int) const {}
void Audio::SetListener(const Camera&) const {}
#endif

void Audio::SetMasterVolume(float volume)
{
    master = volume;
#ifdef __EMSCRIPTEN__
    js_audio_master(muted ? 0.0f : master);
#endif
}

void Audio::SetMuted(bool m)
{
    muted = m;
    SetMasterVolume(master);
}

void Audio::Gui()
{
    bool m = muted;
    if (ImGui::Checkbox("Fara sunet", &m)) SetMuted(m);
    ImGui::SameLine();
    float v = master;
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::SliderFloat("Volum", &v, 0.0f, 1.0f, "%.2f")) SetMasterVolume(v);
}

} // namespace webgl3d::proiect
