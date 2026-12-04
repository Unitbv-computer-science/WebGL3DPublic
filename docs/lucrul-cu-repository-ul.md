# Îndrumar general – lucrul cu repository-ul de laborator

Toate laboratoarele folosesc același repository,
[WebGL3DPublic](https://github.com/Unitbv-computer-science/WebGL3DPublic). În el găsiți engine-ul cursului
(`engine/`), resursele comune (`resources/`) și, pentru fiecare laborator, un folder `labs/labNN_nume/`
cu îndrumarul (`README.md`) și codul de pornire (`starter/`). Codul C++ se compilează în WebAssembly cu
Emscripten și rulează în browser. CMake descarcă automat GLM, stb_image și Dear ImGui, iar Emscripten aduce
porturile GLFW și WebGPU.

## 1. Ce vă trebuie

- **CMake** 3.24+, **Ninja**, **Git**, **Python 3** și **emsdk** (Emscripten). Pașii pentru Windows, Linux
  și macOS sunt în [INSTALARE.md](INSTALARE.md); la laborator sunt deja instalate.
- **Windows (opțional):** Visual Studio 2022 sau mai nou, cu „Desktop development with C++”, pentru
  soluția `WebGL3D.sln`. Merge și Visual Studio Code sau orice editor, cu linia de comandă.
- **Browser:** Chrome, Edge sau Firefox recent (WebGL2). Pentru laboratoarele 13 și 14 (WebGPU): Chrome sau
  Edge 113+, Firefox 141+ pe Windows sau Safari 26+.
- Conexiune la internet la prima configurare (CMake și Emscripten descarcă bibliotecile).

## 2. Prima dată: clonarea

Clonați repository-ul o singură dată, la primul laborator, într-un folder fără spații sau diacritice în
cale (de exemplu `D:\WebGL3D`):

- din linia de comandă: `git clone https://github.com/Unitbv-computer-science/WebGL3DPublic.git`
- sau din Visual Studio: *Clone a repository* și lipiți adresa de mai sus.

**Recomandat:** faceți un *fork* al repository-ului în contul vostru de GitHub și clonați fork-ul. Așa
vă păstrați lucrul de la o săptămână la alta, chiar dacă lucrați pe alt calculator.

## 3. Compilare și rulare

**Visual Studio (`WebGL3D.sln`)**

1. Deschideți `WebGL3D.sln`. Fiecare laborator este un proiect în folderul **Laboratoare**.
2. Click dreapta pe laborator > **Set as Startup Project**, apoi **Ctrl+F5**. Prima compilare configurează
   CMake și durează câteva minute.
3. `emrun` pornește un server local și deschide pagina în browser. Erorile de compilare apar în *Error
   List*; dublu-click duce la linia din cod.

**Linie de comandă**

```bash
cmake --preset web                               # o singură dată
cmake --build build/web --target lab01_hello     # sau fără --target, pentru toate laboratoarele
emrun build/web/bin/lab01_hello.html
```

Paginile **nu** merg deschise direct din Explorer (`file://`): browserul nu încarcă fișiere `.wasm` de pe
disc. Folosiți `emrun` sau `python -m http.server 8000` în `build/web/bin` și deschideți
`http://localhost:8000/lab01_hello.html`.

## 4. Unde lucrați

- Modificați doar fișierele din `labs/labNN_nume/starter/` (codul C++ și folderul `shaders/`).
- Locurile de completat sunt marcate în cod cu `TODO` și numărul cerinței din îndrumar.
- Shaderele sunt împachetate la compilare în fișierul `.data` al paginii. După ce modificați un shader,
  recompilați și reîncărcați pagina (F5 în browser). Erorile de compilare GLSL și WGSL apar în consola
  browserului (F12) și, cu roșu, pe pagină.
- Nu modificați `engine/` decât dacă un îndrumar vă cere explicit.

Taste comune: **Esc** oprește bucla de randare, **click dreapta + mouse** rotește camera, **W A S D / Q E**
o mișcă (cu **Shift** mai repede), **R** o resetează.

## 5. Salvarea lucrului și actualizările

Laboratoarele noi apar în repository pe parcursul semestrului. Ca să le primiți fără să vă pierdeți
modificările:

1. La primul laborator creați-vă o ramură proprie: `git switch -c lucru`.
2. La sfârșitul fiecărui laborator salvați: `git add -A` și `git commit -m "Laborator N"`. Dacă lucrați
   pe un fork, trimiteți și pe GitHub cu `git push`.
3. La începutul unui laborator nou aduceți actualizările:
   - pe clone-ul direct: `git pull origin main`;
   - pe un fork: o singură dată
     `git remote add upstream https://github.com/Unitbv-computer-science/WebGL3DPublic.git`,
     apoi de fiecare dată `git pull upstream main`.

Pentru că fiecare laborator are folderul lui, actualizările nu se suprapun cu fișierele modificate de
voi. După un `git pull` care aduce un laborator nou, Visual Studio reîncarcă soluția; din linia de comandă,
`cmake --build build/web` reconfigurează singur.

## 6. Probleme frecvente

| Problemă | Soluție |
| --- | --- |
| „variabila EMSDK nu este setată” / `emcc` nu este găsit | Rulați `emsdk activate latest --permanent`, apoi deschideți un terminal nou sau reporniți Visual Studio (vezi [INSTALARE.md](INSTALARE.md)). |
| Configurarea CMake eșuează la descărcare | Verificați conexiunea la internet și ștergeți folderul `build/web`, apoi recompilați. |
| Pagina rămâne la „Se încarcă...” | Deschideți consola browserului (F12). Pagina trebuie deschisă prin `http://localhost`, nu `file://`. |
| Ecran negru, fără erori | Consola browserului: engine-ul afișează erorile WebGL (`[eroare]`) și erorile shaderelor. |
| Shaderul modificat nu are efect | Recompilați laboratorul (shaderele sunt în `.data`) și reîncărcați pagina; la nevoie Ctrl+F5 în browser. |
| „Browserul nu suportă WebGPU” | Actualizați browserul; în Chrome verificați `chrome://gpu`. Pagina trebuie servită de pe `localhost` sau `https`. |

## 7. Resurse comune

- [WebGL2 Fundamentals](https://webgl2fundamentals.org) și [WebGPU Fundamentals](https://webgpufundamentals.org)
  – tutorialele pe care se sprijină laboratoarele.
- J. de Vries, *Learn OpenGL*, [learnopengl.com](https://learnopengl.com) – teoria din SMMG3D (lumină,
  framebuffere, instancing).
- [Documentația Emscripten](https://emscripten.org/docs/) și
  [MDN – WebGL API](https://developer.mozilla.org/en-US/docs/Web/API/WebGL_API).
- [Spector.js](https://spector.babylonjs.com) – extensia de browser care capturează un cadru WebGL: fiecare
  apel de desenare, texturile și bufferele.
