# WebGL3D – Grafică 3D pentru Web cu WebGL2 și WebGPU în C++

Engine-ul și laboratoarele cursului opțional de grafică 3D pentru web de la Universitatea Transilvania
din Brașov, Facultatea de Matematică și Informatică. Cursul continuă *Sisteme moderne de modelare
grafică 3D* (SMMG3D): același stil de engine și de laboratoare, dar codul C++ este compilat în
**WebAssembly** cu **Emscripten** și rulează în browser, cu **WebGL2** (OpenGL ES 3.0) și, la final, **WebGPU**.

## Ce conține

| Folder | Conținut |
| --- | --- |
| `engine/` | Biblioteca `webgl3d::engine` (portul web al `smmg::engine`): aplicație, input, shadere, buffere, texturi, framebuffer, mesh, cameră |
| `labs/` | Câte un folder per laborator: `README.md` cu cerințele și `starter/` cu scheletul de cod |
| `resources/` | Shadere, texturi și modele comune (împachetate în pagină la build) |
| `web/shell.html` | Pagina HTML în care rulează fiecare laborator |
| `tools/test_labs.js` | Testare automată în Chrome headless (captură + verificarea erorilor) |

## Cerințe

- **Browser:** Chrome, Edge sau Firefox recent (WebGL2); pentru laboratoarele WebGPU (13, 14): Chrome/Edge 113+,
  Firefox 141+ pe Windows sau Safari 26+.
- **Git**, **CMake 3.24+**, **Ninja** și **Python 3**.
- **emsdk** (Emscripten), instalat cu variabila de mediu `EMSDK` setată.

Pașii detaliați pentru Windows, Linux și macOS, plus problemele frecvente, sunt în
[docs/INSTALARE.md](docs/INSTALARE.md). Îndrumarele de laborator sunt în `README.md` din folderul fiecărui
laborator (lista în [docs/README.md](docs/README.md)); începeți cu
[lucrul cu repository-ul](docs/lucrul-cu-repository-ul.md).
- Conexiune la internet la prima configurare: CMake descarcă GLM, stb și Dear ImGui, iar Emscripten
  descarcă porturile GLFW și emdawnwebgpu (WebGPU).

## Compilare și rulare

### Visual Studio (soluția WebGL3D.sln)

1. Deschideți `WebGL3D.sln` (Visual Studio 2022 sau mai nou, cu workload-ul *Desktop development with C++*).
   Fiecare laborator este un proiect separat în folderul **Laboratoare**.
2. Click dreapta pe laborator > **Set as Startup Project**, apoi **Ctrl+F5** (sau F5). Proiectul se
   compilează cu CMake + Ninja + Emscripten (`tools/vs_build.ps1`), iar `emrun` deschide pagina în browser.
3. Erorile de compilare apar în *Error List*; dublu-click duce la linia din cod. Configurația **Debug**
   folosește preset-ul `web`, **Release** preset-ul `web-release`.

Prima compilare configurează CMake și durează câteva minute. IntelliSense găsește headerele după prima
compilare (GLM și ImGui se descarcă în `build/`). Serverul `emrun` rămâne pornit până închideți fereastra
lui (sau **Shift+F5**). Proiectele sunt generate de `tools/generate_vs.py`.

### Visual Studio, „Open Folder” (CMake)

1. `File > Open > Folder...` și alegeți folderul repository-ului.
2. Alegeți configurația **Web (Emscripten, Ninja, Debug)** și așteptați configurarea CMake.
3. `Build > Build All`. Paginile apar în `build/web/bin`.
4. Porniți un server local (vezi mai jos) și deschideți laboratorul în browser.

### Linie de comandă

```bash
cmake --preset web
cmake --build build/web
emrun build/web/bin/lab01_hello.html
```

`emrun` pornește un server local și deschide browserul. Alternativ: `python -m http.server 8000` în
`build/web/bin` și deschideți `http://localhost:8000/lab01_hello.html`. Paginile **nu** merg deschise
direct din Explorer (`file://`), pentru că browserul nu încarcă fișiere `.wasm` de pe disc.

## Taste comune

| Tastă | Efect |
| --- | --- |
| Esc | Oprește bucla de randare (reîncărcați pagina pentru a reporni) |
| Click dreapta + mouse | Rotește camera (în laboratoarele cu cameră) |
| W A S D, Q E, Shift | Mișcă camera, mai repede cu Shift |
| R | Resetează camera |

## Cum arată un laborator

```cpp
#include <webgl3d/webgl3d.h>

class MyLab : public webgl3d::Application {
    void OnInit() override { /* o singură dată: shadere, mesh-uri, texturi */ }
    void OnUpdate(float dt) override { /* logică și input */ }
    void OnRender() override { /* desenare */ }
    void OnGui() override { /* ferestre ImGui */ }
};

int main() { static MyLab app; return app.Run(); }
```

În browser bucla principală este condusă de `requestAnimationFrame`, deci `Run()` nu se întoarce:
obiectul aplicației trebuie să fie `static`.

Laboratoarele WebGPU (13, 14) moștenesc din `webgl3d::WebGPUApplication` (`#include <webgl3d/webgpu.h>`), cu
aceeași structură; `OnRender(encoder, target)` primește `CommandEncoder`-ul cadrului și imaginea canvas-ului.
API-ul este `webgpu_cpp.h` din portul Emscripten `emdawnwebgpu`, descărcat automat la prima compilare.

Shaderele unui laborator stau în `labs/<lab>/<starter|solution>/shaders` și se citesc cu
`webgl3d::paths::Lab("shaders/x.vert")`. Resursele comune se citesc cu
`webgl3d::paths::Resource("textures/x.png")`. Ambele sunt împachetate la build în fișierul `.data` al paginii,
deci după modificarea unui shader recompilați și reîncărcați pagina.

### Diferențe față de SMMG3D

| SMMG3D (desktop) | WebGL3D (browser) |
| --- | --- |
| OpenGL 4.6 core, `#version 460 core` | WebGL2 = OpenGL ES 3.0, `#version 300 es` + `precision mediump float;` |
| glad + GLFW | `<GLES3/gl3.h>` + portul Emscripten al GLFW (`contrib.glfw3`) |
| F5 reîncarcă shaderele de pe disc | shaderele sunt împachetate la build: recompilare + reîncărcarea paginii |
| `glDebugMessageCallback` | `glGetError` verificat la fiecare cadru în Debug, Spector.js |
| geometry shader, `GL_CLAMP_TO_BORDER`, `glProgramUniform*` | nu există în WebGL2 |
| Assimp | modele OBJ cu parser propriu (laboratorul de modele) |

## Testare automată

```bash
npm install playwright
node tools/test_labs.js build/web/bin
```

Scriptul deschide fiecare pagină în Chrome headless, salvează o captură în `build/web/screenshots` și
eșuează dacă în consolă apare vreo eroare (shader necompilat, eroare WebGL, excepție).
