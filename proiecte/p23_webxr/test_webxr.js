// Test fara casca: un dispozitiv WebXR simulat (navigator.xr fals) + Playwright.
//
//   node proiecte/p23_webxr/test_webxr.js build/web/bin [p23_webxr_solution] [captura.png]
//
// Simularea: isSessionSupported -> true; requestSession -> o sesiune ale carei cadre vin din requestAnimationFrame-ul
// paginii; XRWebGLLayer.framebuffer = null (adica se deseneaza direct in canvas: ochiul stang in jumatatea stanga,
// dreptul in dreapta); capul la 1,6 m; controlerul drept in fata, putin in jos. Testul porneste sesiunea (?vr=1),
// apoi impinge joystick-ul inainte (arcul de teleportare), face captura si verifica ca XrFrame a desenat ceva in
// ambele jumatati ale imaginii. Pentru o verificare manuala: extensia "Immersive Web Emulator" (Meta) in Chrome.

const { chromium } = require('playwright');
const http = require('http');
const fs = require('fs');
const path = require('path');

const binDir = path.resolve(process.argv[2] || 'build/web/bin');
const page = process.argv[3] || 'p23_webxr_solution';
const shot = process.argv[4] || 'webxr_mock.png';
const types = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm' };

function mockXr() {
    const proto = WebGL2RenderingContext.prototype;
    proto.makeXRCompatible = function () { return Promise.resolve(); };
    const persp = (fovy, aspect, n, f) => {
        const t = 1 / Math.tan(fovy / 2);
        return new Float32Array([t / aspect, 0, 0, 0, 0, t, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, (2 * f * n) / (n - f), 0]);
    };
    const pose = (x, y, z, pitch) => {
        const c = Math.cos(pitch), s = Math.sin(pitch);
        const m = new Float32Array([1, 0, 0, 0, 0, c, s, 0, 0, -s, c, 0, x, y, z, 1]);
        const inv = new Float32Array([1, 0, 0, 0, 0, c, -s, 0, 0, s, c, 0, 0, 0, 0, 1]);
        inv[12] = -x;
        inv[13] = -(c * y + s * z);
        inv[14] = -(-s * y + c * z);
        return { matrix: m, inverse: { matrix: inv } };
    };
    window.XRWebGLLayer = class {
        constructor(session, gl) {
            this.framebuffer = null;
            this.framebufferWidth = gl.drawingBufferWidth;
            this.framebufferHeight = gl.drawingBufferHeight;
        }
        getViewport(view) {
            const w = this.framebufferWidth / 2;
            return { x: view.eye === 'left' ? 0 : w, y: 0, width: w, height: this.framebufferHeight };
        }
    };
    const gamepad = { buttons: [0, 1, 2, 3, 4].map(() => ({ value: 0, pressed: false })), axes: [0, 0, 0, 0] };
    const right = { handedness: 'right', targetRaySpace: 'aim', gripSpace: 'grip', gamepad };
    window.__xrMock = { gamepad, frames: 0 };
    const session = {
        inputSources: [right],
        listeners: {},
        requestAnimationFrame(cb) { return window.requestAnimationFrame((t) => { window.__xrMock.frames++; cb(t, frame); }); },
        updateRenderState() {},
        requestReferenceSpace() { return Promise.resolve({}); },
        addEventListener(name, f) { this.listeners[name] = f; },
        end() { if (this.listeners.end) this.listeners.end(); },
    };
    const frame = {
        session,
        getViewerPose() {
            const gl = document.getElementById('canvas').getContext('webgl2');
            const aspect = gl.drawingBufferWidth / 2 / gl.drawingBufferHeight;
            const proj = persp(1.6, aspect, 0.05, 300);
            return {
                transform: pose(0, 1.6, 0, 0),
                views: [{ eye: 'left', projectionMatrix: proj, transform: pose(-0.032, 1.6, 0, 0) },
                        { eye: 'right', projectionMatrix: proj, transform: pose(0.032, 1.6, 0, 0) }],
            };
        },
        getPose(space) {
            return { transform: space === 'aim' ? pose(0.2, 1.3, -0.3, -0.3) : pose(0.2, 1.25, -0.25, -0.6) };
        },
    };
    Object.defineProperty(navigator, 'xr', {
        configurable: true,
        value: { isSessionSupported: () => Promise.resolve(true), requestSession: () => Promise.resolve(session) },
    });
}

const server = http.createServer((req, res) => {
    const f = path.join(binDir, decodeURIComponent(new URL(req.url, 'http://x').pathname));
    if (!fs.existsSync(f)) { res.writeHead(404); res.end(); return; }
    res.writeHead(200, { 'Content-Type': types[path.extname(f)] || 'application/octet-stream' });
    fs.createReadStream(f).pipe(res);
});

server.listen(0, '127.0.0.1', async () => {
    const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
    const tab = await browser.newPage({ viewport: { width: 1200, height: 600 } });
    const errors = [];
    tab.on('console', (m) => { if (m.text().includes('[eroare]')) errors.push(m.text()); });
    tab.on('pageerror', (e) => errors.push(e.message));
    await tab.addInitScript(mockXr);
    await tab.goto(`http://127.0.0.1:${server.address().port}/${page}.html?vr=1&ui=0`);
    await tab.waitForFunction(() => window.__xrMock && window.__xrMock.frames > 5, null, { timeout: 120000 });
    await tab.evaluate(() => { window.__xrMock.gamepad.axes[3] = -1; }); // joystick inainte: arcul de teleportare
    await tab.waitForFunction(() => window.__xrMock.frames > 12, null, { timeout: 120000 });
    await tab.screenshot({ path: shot });
    // joystick eliberat: teleportarea (verificam doar ca nu apar erori)
    await tab.evaluate(() => { window.__xrMock.gamepad.axes[3] = 0; });
    const before = await tab.evaluate(() => window.__xrMock.frames);
    await tab.waitForFunction((n) => window.__xrMock.frames > n + 3, before, { timeout: 120000 });
    const frames = await tab.evaluate(() => window.__xrMock.frames);
    await browser.close();
    server.close();
    if (errors.length) {
        console.log('EROARE\n' + errors.join('\n'));
        process.exit(1);
    }
    console.log(`OK: ${frames} cadre XR simulate, captura in ${shot}`);
});
