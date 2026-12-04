# Laborator 13 – WebGPU 1: primul triunghi

**Scop:** primii pași cu WebGPU din C++: modul de shader WGSL, *render pipeline*, *vertex buffer*,
*index buffer*, *uniform buffer* și *bind group*. Comparăm la fiecare pas cu ce am făcut în WebGL2.

**Curs asociat:** C11 – Arhitectura WebGPU și C12 – Pipeline-uri WebGPU și WGSL.

**Cod de bază:** `starter/main.cpp` moștenește din `webgl3d::WebGPUApplication`. Clasa cere adapter-ul și
device-ul (asincron), configurează canvas-ul și apelează la fiecare cadru `OnRender(encoder, target)`, unde
`target` este imaginea canvas-ului. Codul de bază deschide un *render pass* care doar șterge ecranul.
`shaders/first.wgsl` este complet; `shaders/scene.wgsl` are câteva `TODO`.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab13_webgpu_triangle`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab13_webgpu_triangle` și `emrun build/web/bin/lab13_webgpu_triangle.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Folosiți un browser cu WebGPU: Chrome sau Edge 113+, Firefox 141+ pe Windows sau Safari 26+.
4. Lucrați în `labs/lab13_webgpu_triangle/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**WebGPU** este noul API grafic al browserelor, construit după modelul Vulkan, Metal și DirectX 12. În
loc de un context cu stare globală, lucrăm cu obiecte explicite. Din C++ folosim `webgpu_cpp.h`, implementarea
Dawn pentru Emscripten (portul `emdawnwebgpu`).

**Adapter, device, queue.** *Adapter*-ul reprezintă placa video, *device*-ul este conexiunea noastră
logică la ea (toate resursele se creează din device), iar *queue*-ul primește comenzile. Adapter-ul și
device-ul se obțin asincron (promisiuni în JavaScript); `WebGPUApplication` le cere și apelează `OnInit()`
abia când sunt gata. Canvas-ul devine o *surface*, configurată cu formatul imaginii (de obicei
`BGRA8Unorm`).

**Render pipeline.** Shaderele, formatul vârfurilor, topologia și formatul imaginii în care desenăm se
fixează împreună, la creare, într-un `RenderPipeline`. Totul se validează o singură dată, deci la desenare
nu mai există verificări costisitoare. Pentru altă combinație de stări se creează alt pipeline.

**Comenzi.** Fiecare cadru înregistrează comenzi într-un `CommandEncoder`: un *render pass* (cu ce
șterge și unde desenează), apoi `SetPipeline`, `SetVertexBuffer`, `SetBindGroup`, `Draw`. Lista se închide cu
`Finish()` și se trimite cu `queue.Submit()`.

**Resurse și bind groups.** Shaderele WGSL declară resursele cu `@group(g) @binding(b)`. Un *bind group*
leagă buffere concrete la aceste numere, după un *bind group layout*. Offset-urile dinamice permit ca mai
multe obiecte să folosească același bind group, la poziții diferite (multipli de 256 de octeți) în același
buffer.

| WebGL2 | WebGPU |
|---|---|
| context curent și stare globală (`glBindBuffer`, `glUseProgram`) | obiecte explicite: `device`, `queue`, `pipeline`, `bindGroup` |
| program = vertex + fragment shader, legat la rulare | *render pipeline*: shadere + formatul vârfurilor + formatul imaginii, validate o singură dată |
| `glVertexAttribPointer` + VAO | `VertexBufferLayout` în descrierea pipeline-ului |
| `glUniform*`, UBO | *uniform buffer* + *bind group* (`@group(0) @binding(0)` în WGSL) |
| desenarea se execută imediat | comenzile se înregistrează într-un `CommandEncoder` și se trimit cu `queue.Submit` |
| GLSL ES 3.00 | WGSL |

## Rezultatul așteptat

![Laborator 13 – WebGPU 1: primul triunghi – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Pipeline și primul triunghi (2 p).** Scrieți `LoadShaderModule` (`wgpu::ShaderSourceWGSL` legat în
   `nextInChain` al `wgpu::ShaderModuleDescriptor`). Creați un `wgpu::RenderPipeline` cu `first.wgsl`
   (`vs_main`, `fs_main`), un `ColorTargetState` cu formatul `SurfaceFormat()` și topologia `TriangleList`.
   În `OnRender`: `pass.SetPipeline(...)` și `pass.Draw(3)`. Vârfurile sunt chiar în shader
   (`@builtin(vertex_index)`), deci nu este nevoie de niciun buffer.
2. **Vertex buffer (2 p).** Mutați pozițiile și culorile într-un buffer `BufferUsage::Vertex | CopyDst`
   cu vârfuri `Vertex2D` (x, y, r, g, b), umplut cu `Queue().WriteBuffer`. Creați un al doilea pipeline cu
   `scene.wgsl` și un `VertexBufferLayout` (`arrayStride = sizeof(Vertex2D)`, atributele `Float32x2` la
   `shaderLocation` 0 și `Float32x3` la 1, cu `offsetof`). Desenați cu `SetVertexBuffer(0, ...)`.
3. **Index buffer (2 p).** Adăugați în același vertex buffer 4 vârfuri pentru un pătrat și creați un
   index buffer cu 6 indici `uint16_t`. Desenați pătratul cu `SetIndexBuffer(..., IndexFormat::Uint16)` și
   `DrawIndexed(6)`, lângă triunghi.
4. **Uniform buffer și bind group (2 p).** În `scene.wgsl`: structura `ObjectUniforms { transform: mat4x4f,
   tint: vec4f }` la `@group(0) @binding(0)`. În C++: un buffer `Uniform | CopyDst` de
   `sizeof(ObjectUniforms)` și un `wgpu::BindGroup` cu layout-ul `pipeline.GetBindGroupLayout(0)`. La fiecare
   cadru, rotiți triunghiul în timp și corectați raportul de aspect (`AspectRatio()`), apoi
   `Queue().WriteBuffer`. Nu uitați `pass.SetBindGroup(0, ...)`.
5. **Mai multe obiecte (2 p).** Desenați cel puțin 5 obiecte (triunghiuri și pătrate), fiecare cu poziția,
   viteza de rotație și culoarea lui. Datele lor stau în **același** uniform buffer, la offset-uri multiple de
   256 de octeți. Folosiți un `BindGroupLayout` explicit cu `buffer.hasDynamicOffset = true`, un
   `PipelineLayout` și `pass.SetBindGroup(0, bindGroup, 1, &offset)` înainte de fiecare desenare.
   Space oprește și pornește animația.

## Bonus

- Desenați toate pătratele cu un singur apel `DrawIndexed(6, numarObiecte)`, cu datele obiectelor într-un
  *storage buffer* (`var<storage, read>`) indexat cu `@builtin(instance_index)`.
- Animați culoarea în fragment shader, folosind timpul trimis în uniforme.

## Indicații

- Erorile WebGPU (pipeline greșit, buffer prea mic, binding lipsă) nu opresc programul: apar în consolă și
  pe pagină ca `[eroare] WebGPU (eroare validare): ...`, cu numele (`label`) obiectului vinovat. Dați
  `label` fiecărui obiect creat.
- Alinierea în WGSL: `vec3f` ocupă 16 octeți, la fel ca `vec4f`. De aceea folosim `vec4f tint`, ca structura
  din C++ să aibă exact aceeași dimensiune (80 de octeți).
- `WriteBuffer` cere dimensiuni multiple de 4 octeți; offset-urile dinamice din uniform buffer trebuie să fie
  multiple de `minUniformBufferOffsetAlignment` (256). Funcția `webgl3d::webgpu::AlignTo` rotunjește în sus.
- `webgpu_cpp.h` eliberează singur obiectele (ca `std::shared_ptr`): păstrați-le ca membri ai clasei.
- WebGPU are nevoie de Chrome/Edge 113+, Firefox 141+ (Windows) sau Safari 26+ și de o pagină servită de pe
  `localhost` sau `https`, ca la `emrun`.

## Resurse

- [WebGPU Fundamentals – Fundamentals](https://webgpufundamentals.org/webgpu/lessons/webgpu-fundamentals.html)
- [WebGPU Fundamentals – WebGPU from WebGL](https://webgpufundamentals.org/webgpu/lessons/webgpu-from-webgl.html)
- [WebGPU Fundamentals – Vertex buffers](https://webgpufundamentals.org/webgpu/lessons/webgpu-vertex-buffers.html)
- [WebGPU Fundamentals – Uniforms](https://webgpufundamentals.org/webgpu/lessons/webgpu-uniforms.html)
- [Learn WebGPU for C++](https://eliemichel.github.io/LearnWebGPU/)
- [W3C – WGSL (specificația)](https://www.w3.org/TR/WGSL/)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
