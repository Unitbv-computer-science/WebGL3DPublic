// Testare automata a laboratoarelor in Chrome headless (echivalentul SMMG_MAX_FRAMES/SMMG_SCREENSHOT).
//
// Deschide fiecare pagina din build/<preset>/bin, asteapta cateva cadre, salveaza o captura
// si esueaza daca in consola apare vreo eroare ([eroare], erori WebGL, exceptii).
//
// Utilizare:
//   npm install playwright   (o singura data; sau folositi un Playwright deja instalat)
//   node tools/test_labs.js build/web/bin [folder-capturi]
//
// Nu folositi emrun aici: scriptul porneste singur un server HTTP local.

const { chromium } = require('playwright');
const http = require('http');
const fs = require('fs');
const path = require('path');

const binDir = path.resolve(process.argv[2] || 'build/web/bin');
const outDir = path.resolve(process.argv[3] || path.join(binDir, '..', 'screenshots'));
const types = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm',
                '.data': 'application/octet-stream', '.map': 'application/json' };

function serve(root) {
  return new Promise((resolve) => {
    const server = http.createServer((req, res) => {
      const file = path.join(root, decodeURIComponent(new URL(req.url, 'http://x').pathname));
      if (!file.startsWith(root) || !fs.existsSync(file) || fs.statSync(file).isDirectory()) {
        res.writeHead(404); res.end(); return;
      }
      res.writeHead(200, { 'Content-Type': types[path.extname(file)] || 'application/octet-stream' });
      fs.createReadStream(file).pipe(res);
    });
    server.listen(0, '127.0.0.1', () => resolve(server));
  });
}

(async () => {
  const pages = fs.readdirSync(binDir).filter((f) => f.endsWith('.html')).sort();
  if (pages.length === 0) {
    console.error(`Nu am gasit pagini .html in ${binDir}`);
    process.exit(1);
  }
  fs.mkdirSync(outDir, { recursive: true });
  const server = await serve(binDir);
  const port = server.address().port;
  // SwiftShader (Vulkan pe CPU) pentru WebGL2 (prin ANGLE) si WebGPU, ca testele sa mearga si fara
  // placa video (CI). Cu --use-angle=swiftshader, WebGPU nu poate citi imaginea canvas-ului in headless.
  const browser = await chromium.launch({ args: [
    '--enable-unsafe-webgpu', '--enable-features=Vulkan', '--use-angle=vulkan', '--use-vulkan=swiftshader',
    '--use-webgpu-adapter=swiftshader', '--enable-unsafe-swiftshader'] });
  let failed = 0;

  for (const page of pages) {
    const tab = await browser.newPage({ viewport: { width: 960, height: 600 } });
    const errors = [];
    tab.on('console', (msg) => {
      const text = msg.text();
      if (msg.type() === 'error' && !text.includes('favicon')) errors.push(text);
    });
    tab.on('pageerror', (err) => errors.push(err.message));
    const shot = path.join(outDir, page.replace('.html', '.png'));
    try {
      await tab.goto(`http://127.0.0.1:${port}/${page}`);
      await tab.waitForTimeout(2500);
      // Pe CI (SwiftShader, fara placa video) un cadru al scenelor mari poate dura cateva secunde:
      // captura asteapta mai mult, iar o pagina care tot nu raspunde e raportata, fara sa opreasca testul.
      await tab.screenshot({ path: shot, timeout: 120000 });
    } catch (err) {
      errors.push(`captura: ${err.message.split('\n')[0]}`);
    }
    if (errors.length) {
      failed++;
      console.log(`ESEC  ${page}\n      ${errors.join('\n      ')}`);
    } else {
      console.log(`OK    ${page}  ->  ${path.relative(process.cwd(), shot)}`);
    }
    await tab.close().catch(() => {});
  }

  await browser.close();
  server.close();
  process.exit(failed ? 1 : 0);
})();
