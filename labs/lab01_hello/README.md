# Laborator 1 – Toolchain-ul și primul punct în WebGL2

**Scop:** instalarea toolchain-ului (emsdk, CMake, Ninja), compilarea primului program C++ în
WebAssembly și desenarea unui punct cu pipeline-ul programabil WebGL2: vertex shader, fragment shader,
variabile uniforme.

**Curs asociat:** Săptămâna 1 – Grafica în browser (WebAssembly, Emscripten) și C2 – De la OpenGL 3.3 la WebGL2.

**Cod de bază:** `starter/main.cpp` desenează un punct roșu de 150 px în centrul canvas-ului, fără niciun
buffer: poziția și dimensiunea sunt scrise direct în vertex shader. Shaderele sunt în `starter/shaders`.
După o modificare în shadere recompilați (`cmake --build build/web`) și reîncărcați pagina (F5 în browser).


## Pregătire

1. Instalați toolchain-ul (CMake, Ninja, emsdk) după [docs/INSTALARE.md](../../docs/INSTALARE.md).
2. Clonați repository-ul [WebGL3DPublic](https://github.com/Unitbv-computer-science/WebGL3DPublic) și creați-vă o ramură proprie de lucru (`git switch -c lucru`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
3. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab01_hello`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab01_hello` și `emrun build/web/bin/lab01_hello.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
4. Lucrați în `labs/lab01_hello/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**De la C++ la browser.** Browserul nu rulează programe native, dar rulează **WebAssembly** (Wasm), un
format binar compact, aproape la fel de rapid ca codul nativ. **Emscripten** (`emcc`, din *emsdk*) este un
compilator bazat pe clang care transformă codul C++ în trei fișiere: `.wasm` (codul compilat), `.js`
(„lipiciul” care încarcă modulul și leagă apelurile OpenGL de WebGL) și `.html` (pagina). Fișierele
preîncărcate (shadere, texturi) sunt împachetate într-un al patrulea fișier, `.data`, și apar în program ca
un sistem de fișiere virtual. CMake + Ninja organizează compilarea, exact ca la un proiect desktop.

**WebGL2** este OpenGL ES 3.0 pentru browser: aceleași funcții `gl*` pe care le știți din SMMG3D, fără
partea de compatibilitate și fără câteva funcționalități (geometry shader, `glPolygonMode`). Contextul se creează pe
un element `<canvas>`; în cod îl obținem prin portul Emscripten al bibliotecii GLFW.

**Bucla de randare.** Pe desktop, `while (!glfwWindowShouldClose(...))` rulează la nesfârșit. În browser
funcția nu are voie să blocheze pagina, așa că engine-ul înregistrează o funcție de cadru cu
`emscripten_set_main_loop`, pe care browserul o apelează la fiecare `requestAnimationFrame` (de obicei de 60
de ori pe secundă). Din acest motiv obiectul aplicației este `static`.

**Shaderele** se scriu în GLSL ES 3.00: prima linie este `#version 300 es`, iar fragment shader-ul trebuie
să declare precizia (`precision mediump float;`). Un punct se poate desena fără niciun buffer: vertex
shader-ul scrie `gl_Position` și `gl_PointSize`, iar `glDrawArrays(GL_POINTS, 0, 1)` îl rulează o dată.

**De ce un server local?** Din motive de securitate, browserul nu încarcă `.wasm` de pe disc (`file://`).
Pagina se deschide prin `http://localhost`, cu `emrun` sau `python -m http.server`.

## Rezultatul așteptat

![Laborator 1 – Toolchain-ul și primul punct în WebGL2 – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Toolchain (2 p).** Instalați CMake, Ninja și emsdk după pașii din
   [docs/INSTALARE.md](../../docs/INSTALARE.md) și verificați cu `cmake --version`, `ninja --version` și
   `emcc --version`. Compilați proiectul cu preset-ul `web` și deschideți `lab01_hello.html` în browser
   cu `emrun`. Deschideți consola browserului (F12) și
   identificați mesajele afișate la pornire: versiunea WebGL, versiunea GLSL ES și placa video.
2. **Culoarea fundalului (1 p).** Adăugați în fereastra ImGui un `ImGui::ColorEdit3` care modifică
   `clearColor`.
3. **Uniforme (3 p).** Înlocuiți valorile fixe din shadere cu variabile uniforme: `uniform float uPointSize`
   în vertex shader și `uniform vec3 uColor` în fragment shader. Valorile vin din ImGui
   (`ImGui::SliderFloat` între 1 și dimensiunea maximă afișată, `ImGui::ColorEdit3`) și se trimit cu
   `shader.Set(...)` sau cu `glGetUniformLocation` + `glUniform1f`/`glUniform3f`.
4. **X din 5 puncte (2 p).** Fără niciun buffer, desenați un „X” din 5 puncte cu
   `glDrawArrays(GL_POINTS, 0, 5)`. Pozițiile stau într-un tablou constant din vertex shader și se aleg cu
   `gl_VertexID`. Scena (un punct / X) se alege cu `ImGui::RadioButton`.
5. **Animație (2 p).** Adăugați `uniform float uTime` și mișcați figura pe un cerc de rază 0.3
   (`position += 0.3 * vec2(cos(uTime), sin(uTime))`). Animația se pornește și se oprește dintr-un
   `ImGui::Checkbox`.

## Bonus

- Introduceți intenționat o greșeală într-un shader (de exemplu ștergeți un `;`) și observați mesajul de
  eroare din caseta roșie a paginii și din consolă. Explicați ce linie indică mesajul.
- Instalați extensia [Spector.js](https://spector.babylonjs.com/) și capturați un cadru: identificați
  apelurile `useProgram`, `uniform*` și `drawArrays`.

## Indicații

- Shaderele WebGL2 încep cu `#version 300 es`. În fragment shader precizia trebuie declarată
  (`precision mediump float;`).
- În OpenGL ES nu există `glEnable(GL_PROGRAM_POINT_SIZE)`: `gl_PointSize` se scrie mereu în vertex shader
  când desenăm `GL_POINTS`, iar dimensiunea maximă depinde de placă (`GL_ALIASED_POINT_SIZE_RANGE`).
- În coordonatele normalizate (NDC) canvas-ul este de la −1 la 1 pe X și pe Y, indiferent de dimensiunea
  ferestrei.
- Fișierele `.wasm` nu pot fi deschise din `file://`; folosiți `emrun` sau `python -m http.server`.

## Resurse

- [Emscripten – Getting started](https://emscripten.org/docs/getting_started/index.html)
- [WebGL2 Fundamentals – Fundamentals](https://webgl2fundamentals.org/webgl/lessons/webgl-fundamentals.html)
- [MDN – WebGL2RenderingContext](https://developer.mozilla.org/en-US/docs/Web/API/WebGL2RenderingContext)
- [Instalarea toolchain-ului](../../docs/INSTALARE.md)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
