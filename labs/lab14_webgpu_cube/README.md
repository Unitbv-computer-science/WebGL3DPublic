# Laborator 14 – WebGPU 2: cub 3D texturat

**Scop:** o scenă 3D completă în WebGPU: matrici MVP și cameră, *depth buffer*, textură și *sampler*,
mipmaps calculate pe CPU, iluminare și mai multe obiecte. Este ultimul laborator; în aceeași ședință se
predă proiectul.

**Curs asociat:** C13 – Scene 3D în WebGPU.

**Cod de bază:** `starter/main.cpp` încarcă cubul din `geometry::Box()` într-un vertex buffer și un index
buffer (`GpuMesh`) și îl desenează cu un pipeline fără uniforme și fără depth buffer: se vede doar fața din
față, colorată cu normala. Camera (`webgl3d::Camera` + `CameraController`, ca în Lab 8) este deja creată.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab14_webgpu_cube`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab14_webgpu_cube` și `emrun build/web/bin/lab14_webgpu_cube.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Folosiți un browser cu WebGPU: Chrome sau Edge 113+, Firefox 141+ pe Windows sau Safari 26+.
4. Lucrați în `labs/lab14_webgpu_cube/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Spațiul de clip în WebGPU.** Ca în Vulkan și DirectX, coordonata z din NDC este în intervalul [0, 1],
nu [−1, 1] ca în OpenGL. Matricile produse de `glm::perspective` trebuie corectate:
`proj_webgpu = DepthZeroToOne() · proj_opengl` (z' = 0,5·z + 0,5·w). Axa y a NDC este în sus, la fel ca în
OpenGL, dar coordonatele texturilor și ale framebuffer-ului au originea sus.

**Depth buffer.** Nu există un depth buffer implicit: creăm o textură `Depth24Plus` de dimensiunea
canvas-ului, o atașăm render pass-ului (cu `depthLoadOp = Clear` și valoarea 1) și descriem testul în
pipeline (`depthCompare = Less`, `depthWriteEnabled`). La redimensionarea canvas-ului textura se recreează.

**Texturi și samplere.** Textura (pixelii) și sampler-ul (filtrarea, repetarea) sunt obiecte separate,
legate separat în bind group. Pixelii se copiază cu `queue.WriteTexture`. În WGSL:
`textureSample(textura, sampler, uv)`.

**Mipmaps.** WebGPU nu are echivalentul lui `glGenerateMipmap`. Nivelurile se calculează pe CPU (media
blocurilor de 2×2 pixeli) sau pe GPU, cu un render pass pentru fiecare nivel. Textura se creează de la
început cu `mipLevelCount = ⌊log₂(max(w, h))⌋ + 1`.

**Grupuri de resurse.** Datele se împart după cât de des se schimbă: grupul 0 o dată pe cadru (camera,
lumina, textura), grupul 1 o dată pe obiect (matricea model), cu offset dinamic. La fiecare obiect se
schimbă doar grupul 1.

**Alinierea în WGSL.** `mat4x4f` ocupă 64 de octeți, iar `vec3f` este aliniat la 16 octeți, ca la
std140. Structurile C++ folosesc `glm::vec4`, ca dimensiunile să coincidă.

## Rezultatul așteptat

![Laborator 14 – WebGPU 2: cub 3D texturat – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Matrici MVP și cameră (2 p).** Două uniform buffer-e: `FrameUniforms` (`viewProjection`, apoi datele
   luminii) în grupul 0 și `ObjectUniforms` (`model`, apoi normala, culoarea și scara texturii) în grupul 1,
   cu offset dinamic ca în Lab 13. Creați explicit cele două `BindGroupLayout`-uri și un `PipelineLayout`.
   Proiecția: `webgpu::DepthZeroToOne() * camera.ProjectionMatrix(AspectRatio())`, apoi `ViewMatrix()`.
   Cubul se rotește în timp; camera se mișcă din tastatură și mouse.
2. **Depth buffer (2 p).** O textură `Depth24Plus` cu `TextureUsage::RenderAttachment`, recreată în
   `OnResize`. În pipeline: `DepthStencilState` cu `depthWriteEnabled = OptionalBool::True` și
   `depthCompare = Less`. În render pass: `RenderPassDepthStencilAttachment` cu `depthLoadOp = Clear` și
   `depthClearValue = 1`. Verificați că fețele din spate nu mai apar peste cele din față.
3. **Textură și sampler (2 p).** Încărcați `resources/textures/bricks.png` cu
   `webgl3d::gl::ReadImage(path, 4)` (pixeli RGBA pe CPU), creați o textură `RGBA8Unorm`
   (`TextureBinding | CopyDst`) și copiați pixelii cu `Queue().WriteTexture`. Un `Sampler` cu
   `AddressMode::Repeat` și filtrare `Linear`. Legați sampler-ul și `texture.CreateView()` în grupul 0
   (`binding` 1 și 2) și citiți culoarea cu `textureSample` în fragment shader.
4. **Mipmaps (2 p).** WebGPU nu are `glGenerateMipmap`. Creați textura cu
   `mipLevelCount = floor(log2(max(w, h))) + 1`, calculați fiecare nivel pe CPU (media blocurilor de 2×2
   pixeli) și copiați-l cu `WriteTexture` la `mipLevel`-ul lui. Un al doilea sampler, cu
   `mipmapFilter = Linear` (și `maxAnisotropy = 8`); tasta M comută între cele două. Diferența se vede pe
   podea, în depărtare.
5. **Lumină și mai multe obiecte (2 p).** Adăugați o podea (`geometry::Grid(20, 20, 1, 1)`, textura
   repetată de 20 de ori prin `uvScale`) și cel puțin 8 cuburi pe un cerc, fiecare cu culoarea lui. Lumină
   direcțională: ambientală + difuză (Lambert), cu normala transformată de `transpose(inverse(model))`.

## Bonus

- Specular Blinn-Phong (trimiteți și poziția camerei în `FrameUniforms`).
- Mipmaps generate pe GPU: un pipeline care desenează nivelul `n` citind nivelul `n - 1` (câte un render
  pass pentru fiecare nivel, `TextureUsage::RenderAttachment`).
- Un compute shader (`@compute @workgroup_size(64)`) care animă pozițiile cuburilor într-un storage buffer.

## Indicații

- În WebGPU, coordonata z din NDC este în [0, 1], nu în [-1, 1] ca în OpenGL. Fără corecția
  `DepthZeroToOne()`, obiectele apropiate de cameră sunt tăiate de planul near.
- Ordinea câmpurilor contează: un `mat4x4f` are 64 de octeți, `vec4f` are 16. Structurile din C++ și din
  WGSL trebuie să aibă aceeași dimensiune, altfel apare o eroare de validare (`minBindingSize`).
- `WriteTexture` primește `bytesPerRow = lățime × 4` pentru fiecare nivel (nivelurile au dimensiuni
  diferite).
- `depthStoreOp = Discard`: nu avem nevoie de adâncime după cadru, iar GPU-urile mobile economisesc astfel
  memorie.
- Imaginea este întoarsă vertical la încărcare (ca în laboratoarele WebGL), ca aceleași coordonate de textură
  din `geometry::Box()` să dea aceeași imagine.

## Resurse

- [WebGPU Fundamentals – Textures](https://webgpufundamentals.org/webgpu/lessons/webgpu-textures.html)
- [WebGPU Fundamentals – Perspective projection](https://webgpufundamentals.org/webgpu/lessons/webgpu-perspective-projection.html)
- [Learn WebGPU for C++ – Depth buffer](https://eliemichel.github.io/LearnWebGPU/basic-3d-rendering/3d-meshes/depth-buffer.html)
- [WebGPU Fundamentals – Memory layout](https://webgpufundamentals.org/webgpu/lessons/webgpu-memory-layout.html)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
