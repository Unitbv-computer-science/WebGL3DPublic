#include "WebXR.h"

#include <glm/gtc/type_ptr.hpp>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <cstring>

namespace xr {

namespace {

// Memoria comuna JavaScript <-> C++ (in float-uri):
//   0 sesiune activa, 1 suport (0 necunoscut, 1 da, 2 nu), 2 numarul de ochi, 3-4 dimensiunea framebuffer-ului,
//   5 id-ul framebuffer-ului, 6 timpul (ms); 8 + 36 * i ochiul i: view (16), projection (16), viewport (4);
//   80 capul (16); 96 + 40 * m mana m (0 stanga, 1 dreapta): activa, dreapta, tragaci, prindere, joystick x, y,
//   buton A, -, aim (16), grip (16)
constexpr int kFloats = 176;
float shared[kFloats] = {};
std::function<void(const Frame&)> callback;

glm::mat4 Mat(int offset) { return glm::make_mat4(shared + offset); }

} // namespace

#ifdef __EMSCRIPTEN__

EM_JS(void, JsXrInit, (float* buffer), {
    var S = Module.xrState = {buf: buffer, session: null, ref: null, layer: null, fb: 0, button: null};
    var F = function(i, v) { HEAPF32[(S.buf >> 2) + i] = v; };
    S.set = F;
    F(0, 0);
    F(1, 0);

    var button = document.createElement('button');
    button.style.cssText = 'position:fixed;right:16px;bottom:16px;padding:10px 18px;font:15px sans-serif;' +
                           'border:1px solid #c9a24a;border-radius:6px;background:#2a1f16;color:#f0dca0;z-index:10;';
    button.textContent = 'Se verifica WebXR...';
    button.disabled = true;
    button.onclick = function() { Module.xrRequest(); };
    document.body.appendChild(button);
    S.button = button;
    var supported = function(ok) {
        F(1, ok ? 1 : 2);
        button.disabled = !ok;
        button.textContent = ok ? 'Intra in VR' : 'WebXR indisponibil (casca sau emulator)';
        if (!ok) button.style.opacity = '0.6';
    };
    if (!navigator.xr) {
        supported(false);
    } else {
        navigator.xr.isSessionSupported('immersive-vr').then(supported).catch(function() { supported(false); });
    }

    // Cadrul XR: pozele ochilor, ale capului si ale controlerelor -> memoria WebAssembly -> XrFrame() din C++.
    S.onFrame = function(t, frame) {
        var session = frame.session;
        session.requestAnimationFrame(S.onFrame);
        var pose = frame.getViewerPose(S.ref);
        if (!pose) return;
        var H = HEAPF32, b = S.buf >> 2, layer = S.layer;
        var count = Math.min(pose.views.length, 2);
        H[b + 2] = count;
        H[b + 3] = layer.framebufferWidth;
        H[b + 4] = layer.framebufferHeight;
        H[b + 5] = S.fb;
        H[b + 6] = t;
        for (var i = 0; i < count; i++) {
            var view = pose.views[i], o = b + 8 + i * 36;
            H.set(view.transform.inverse.matrix, o);
            H.set(view.projectionMatrix, o + 16);
            var vp = layer.getViewport(view);
            H[o + 32] = vp.x;
            H[o + 33] = vp.y;
            H[o + 34] = vp.width;
            H[o + 35] = vp.height;
        }
        H.set(pose.transform.matrix, b + 80);
        H[b + 96] = 0;
        H[b + 136] = 0;
        for (var k = 0; k < session.inputSources.length; k++) {
            var src = session.inputSources[k];
            var slot = src.handedness === 'right' ? 1 : 0, h = b + 96 + slot * 40;
            var aim = frame.getPose(src.targetRaySpace, S.ref);
            if (!aim) continue;
            var grip = src.gripSpace ? frame.getPose(src.gripSpace, S.ref) : null;
            H[h] = 1;
            H[h + 1] = slot;
            H[h + 2] = H[h + 3] = H[h + 4] = H[h + 5] = H[h + 6] = 0;
            var gp = src.gamepad;
            if (gp) {
                if (gp.buttons.length > 0) H[h + 2] = gp.buttons[0].value;
                if (gp.buttons.length > 1) H[h + 3] = gp.buttons[1].value;
                if (gp.axes.length >= 4) { H[h + 4] = gp.axes[2]; H[h + 5] = gp.axes[3]; }
                if (gp.buttons.length > 4) H[h + 6] = gp.buttons[4].pressed ? 1 : 0;
            }
            H.set(aim.transform.matrix, h + 8);
            H.set((grip || aim).transform.matrix, h + 24);
        }
        Module['_XrFrame']();
    };

    Module.xrRequest = function() {
        if (S.session) { S.session.end(); return; }
        if (!navigator.xr) return;
        navigator.xr.requestSession('immersive-vr', {optionalFeatures: ['local-floor']}).then(function(session) {
            S.session = session;
            session.addEventListener('end', function() {
                S.session = null;
                F(0, 0);
                if (S.fb) GL.framebuffers[S.fb] = null;
                S.fb = 0;
                button.textContent = 'Intra in VR';
            });
            // Contextul WebGL al aplicatiei trebuie sa fie compatibil cu dispozitivul XR.
            return GLctx.makeXRCompatible().then(function() {
                S.layer = new XRWebGLLayer(session, GLctx);
                session.updateRenderState({baseLayer: S.layer, depthNear: 0.05, depthFar: 300.0});
                return session.requestReferenceSpace('local-floor').catch(function() {
                    return session.requestReferenceSpace('local');
                });
            }).then(function(ref) {
                S.ref = ref;
                // Framebuffer-ul WebXR intra in tabela Emscripten: din C++ se leaga cu glBindFramebuffer(id).
                S.fb = GL.getNewId(GL.framebuffers);
                GL.framebuffers[S.fb] = S.layer.framebuffer;
                F(0, 1);
                button.textContent = 'Iesi din VR';
                session.requestAnimationFrame(S.onFrame);
            });
        }).catch(function(e) { console.error('[eroare] WebXR: ' + e); });
    };
});

EM_JS(void, JsXrShowButton, (int visible), {
    if (Module.xrState && Module.xrState.button) Module.xrState.button.style.display = visible ? "block" : "none";
});
EM_JS(void, JsXrRequest, (), { if (Module.xrRequest) Module.xrRequest(); });
EM_JS(void, JsXrEnd, (), {
    if (Module.xrState && Module.xrState.session) Module.xrState.session.end();
});

extern "C" EMSCRIPTEN_KEEPALIVE void XrFrame()
{
    if (!callback) return;
    Frame f;
    f.viewCount = static_cast<int>(shared[2]);
    f.width = static_cast<int>(shared[3]);
    f.height = static_cast<int>(shared[4]);
    f.framebuffer = static_cast<int>(shared[5]);
    f.time = shared[6];
    for (int i = 0; i < f.viewCount; ++i) {
        const int o = 8 + i * 36;
        f.views[i].view = Mat(o);
        f.views[i].projection = Mat(o + 16);
        f.views[i].viewport = glm::ivec4(shared[o + 32], shared[o + 33], shared[o + 34], shared[o + 35]);
    }
    f.head = Mat(80);
    for (int m = 0; m < 2; ++m) {
        const int h = 96 + m * 40;
        Hand& hand = f.hands[m];
        hand.active = shared[h] > 0.5f;
        hand.right = m == 1;
        hand.trigger = shared[h + 2];
        hand.squeeze = shared[h + 3];
        hand.stick = glm::vec2(shared[h + 4], shared[h + 5]);
        hand.buttonA = shared[h + 6] > 0.5f;
        hand.aim = Mat(h + 8);
        hand.grip = Mat(h + 24);
    }
    callback(f);
}

#else

void JsXrInit(float*) { shared[1] = 2.0f; }
void JsXrShowButton(int) {}
void JsXrRequest() {}
void JsXrEnd() {}

#endif

void Init(std::function<void(const Frame&)> onFrame)
{
    callback = std::move(onFrame);
    JsXrInit(shared);
}

Status GetStatus()
{
    const int s = static_cast<int>(shared[1]);
    return s == 1 ? Status::Supported : s == 2 ? Status::Unsupported : Status::Unknown;
}

bool Active() { return shared[0] > 0.5f; }
void RequestSession() { JsXrRequest(); }
void EndSession() { JsXrEnd(); }
void ShowButton(bool visible) { JsXrShowButton(visible ? 1 : 0); }

} // namespace xr
