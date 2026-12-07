# Proiect 21 – Galaxie cu 1 milion de stele în WebGPU

**Scop:** o galaxie spirală cu un milion de stele, simulată pe placa video într-un compute shader WebGPU (WGSL) și
desenată din același buffer, fără să treacă vreodată prin procesor. Stelele se rotesc în jurul centrului, iar
brațele spirale apar ca în galaxiile reale, dintr-o undă de densitate. În prim-plan, o planetă cu inele, luminată de
galaxie, cu umbrele ei. Ca extinderi: ciocnirea a două galaxii (cu cozile de maree), comparația de viteză cu aceeași
simulare în WebGL2 (transform feedback), bloom și parametrii simulării modificați în timp real din interfață.

**Laboratoare pe care se sprijină:** lab07 (instancing), lab11 (particule pe GPU, transform feedback), lab12 (FBO,
post-procesare), lab13–14 (WebGPU: device, pipeline, buffere, bind group-uri).

**Cod de bază:** `starter/` conține:

- **Aplicația WebGPU** (`GalaxyWebGPU.cpp`, clasa de bază `WebGPUApplication` din laboratoarele 13–14, acum cu
  interfață ImGui): cele două buffere de stele (32 de octeți pe stea: poziția, temperatura, viteza, tipul), folosite
  „ping-pong” (un pas citește din unul și scrie în celălalt), pipeline-ul de calcul și bind group-urile lui,
  uniformele fiecărui pas (cu offset dinamic, până la 8 pași pe cadru), pipeline-ul care desenează stelele direct din
  storage buffer (6 vârfuri pe stea, `instance_index` = steaua), textura HDR (`rgba16float`) și compunerea pe ecran
  (tone mapping ACES).
- **Modelul galaxiei** (`Galaxy.h`, `Galaxy.cpp`): parametrii (bulbul, haloul, discul, brațele), pozițiile inițiale ale
  stelelor (bulbul sferic, discul exponențial, stelele tinere și nebuloasele concentrate în brațe), nucleul pe GPU.
- **Scena**: camera orbitală (mouse, rotiță, WASD) cu două vederi (orbita galaxiei, de lângă planetă), fundalul
  înstelat (textură echirectangulară), planeta gigant gazos cu inele (sferă și coroană circulară texturate, luminate
  de galaxie), sunetul (ambianța, zborul camerei, interfața).

Texturile din `assets/` sunt generate de `make_assets.py`: culoarea stelelor după temperatură (`stele.png`, din
spectrul corpului negru), planeta, inelele, cerul. Sunetele din `assets/sunete/` sunt generate de
`python tools/sound_kit.py p21_galaxie`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p21_galaxie`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p21_galaxie` și `emrun build/web/bin/p21_galaxie.html`.
3. Browserul trebuie să aibă WebGPU (Chrome sau Edge recent; Firefox 141+ pe Windows; Safari 26+), iar pagina să fie
   deschisă de pe `localhost` sau `https`, ca la laboratoarele 13–14. Proiectul folosește automat biblioteca WebGPU a
   engine-ului pentru că în `shaders/` există fișiere `.wgsl`.
4. Lucrați în `proiecte/p21_galaxie/starter/` (`Galaxy.cpp`, `GalaxyWebGPU.cpp`, `shaders/*.wgsl`). Locurile de
   completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**De ce nu N-body direct pentru un milion de stele.** Dacă fiecare stea ar simți toate celelalte, un pas ar avea
10<sup>12</sup> interacțiuni: prea mult chiar și pentru o placă video. Galaxiile reale sunt dominate de materia
întunecată din halo și de bulbul central, așa că o aproximare bună este ca fiecare stea să se miște în câmpul
gravitațional al acestor componente (o formulă), independent de celelalte stele. Așa, fiecare stea e un fir de
execuție separat, iar pasul are N operații. Pentru câteva zeci de mii de stele, N-body direct e posibil pe GPU.

**Câmpul galaxiei.** Bulbul: potențialul Plummer, cu accelerația **a** = −M·**d** / (r² + b²)<sup>3/2</sup>.
Haloul: potențialul logaritmic, cu **a** = −v₀²·**d** / (r² + r<sub>c</sub>²): departe de centru, viteza de rotație
tinde spre v₀, oricât de departe (curba de rotație „plată” observată la galaxiile reale, dovada materiei întunecate).

**Viteza circulară.** O stea la raza R rămâne pe un cerc dacă forța centripetă egalează atracția: v²/R = |**a**(R)|,
deci v = √(R·|**a**|), tangent la cerc. Stelele bulbului au viteze aproape aleatoare (sunt „fierbinți”), cele ale
discului aproape circulare, cu o mică dispersie.

**Integrarea.** Pasul Euler semi-implicit (simplectic): întâi viteza cu accelerația (**v** += **a**·Δt), apoi
poziția cu viteza nouă (**p** += **v**·Δt). Spre deosebire de Euler explicit, energia nu crește în timp, deci
orbitele nu se desfac. Un cadru poate avea mai mulți pași mici.

**Compute shader în WebGPU.** Un `@compute @workgroup_size(256)` rulează câte un fir pentru fiecare stea
(`global_invocation_id`); `DispatchWorkgroups(⌈N / 256⌉)` pornește grupurile. Stelele sunt într-un storage buffer
(`var<storage, read_write>`); același buffer e citit apoi de vertex shaderul care desenează (`var<storage, read>`),
deci datele nu ies din memoria plăcii video.

**Stele ca puncte luminoase.** Fiecare stea e un pătrat mic orientat spre cameră, cu intensitatea gaussiană (mai
luminoasă în centru); lumina stelelor se adună (blending aditiv), într-o textură HDR (valori peste 1), care se
comprimă la sfârșit pentru ecran (tone mapping). O stea mai mică decât un pixel ar pâlpâi când camera se mișcă:
se desenează la raza minimă, cu intensitatea micșorată.

**Brațele spirale** (extindere). Nu sunt aceleași stele mereu: sunt o undă de densitate, un model care se rotește mai
încet decât stelele. Stelele încetinesc când trec prin brațe (ca mașinile într-un ambuteiaj), deci acolo sunt mai
dese. În simulare: o mică perturbație a potențialului, în spirală logaritmică, care se rotește.

## Rezultatul așteptat

![Proiect 21 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: galaxia spirală (cu brațele pline de stele tinere albastre și nebuloase), privită de lângă
planeta cu inele; inelele aruncă umbra pe planetă, planeta pe inele.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Câmpul gravitațional și vitezele inițiale** (în `Galaxy.cpp`): accelerația dată de bulb și de halo, viteza
   circulară a stelelor din disc (cu dispersie) și vitezele aleatoare din bulb; galaxia rămâne stabilă.
2. **Simularea în compute shader** (`galaxie.wgsl`): aceeași accelerație în WGSL, pasul de integrare pentru fiecare
   stea, 1 milion de stele în timp real.
3. **Desenarea ca puncte luminoase**: culoarea după temperatură (din `stele.png`), intensitatea gaussiană, blending
   aditiv, raza minimă cu intensitatea scăzută.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbra inelelor pe planetă și a planetei pe inele,
din lumina galaxiei (harta de umbre văzută dinspre galaxie); cerul e cel al spațiului (stele îndepărtate, galaxii
departe), fără nori; sunetele: ambianța, zborul camerei între vederi, interfața (și ciocnirea, la extindere).

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Ciocnirea a două galaxii: a doua galaxie cu nucleul ei, nucleele mișcate de atracția reciprocă, cozile de maree
  (*avansată*).
- Comparația de FPS cu aceeași simulare în WebGL2, cu transform feedback (*avansată*).
- Bloom (stelele strălucitoare și centrul galaxiei).
- Parametrii live din ImGui: masa bulbului, viteza haloului, brațele, viteza timpului, numărul de stele.
- Altele: brațele spirale ca undă de densitate, N-body direct cu memoria partajată a grupului, culoarea după viteză.

**Nota 10:** tema e deja WebGPU; nota 10 cere, în plus, una dintre extinderile avansate de mai sus.

## Indicații

- Un milion de stele × 32 de octeți = 32 MB pe buffer: încap fără probleme (limita implicită a unui storage buffer
  în WebGPU e 128 MB).
- Un pas nu poate scrie în bufferul din care citesc alte fire (ar citi poziții deja mutate): de aceea sunt două
  buffere, iar aplicația le alternează la fiecare pas.
- În vertex shader nu există derivate: textura se citește cu `textureSampleLevel` (nivelul 0), nu cu `textureSample`.
- Matricele de proiecție din `Camera` sunt în convenția OpenGL (z în [−1, 1]); în WebGPU z este în [0, 1]: înmulțiți
  cu `webgpu::DepthZeroToOne()`, ca la lab14 (și pentru matricea luminii).
- Erorile de validare WebGPU (un binding greșit, un buffer prea mic) apar în consolă, cu numele obiectului (`label`).
- Pe un calculator fără placă video (adapter software), aplicația pornește cu mai puține stele.

## Resurse

- [WebGPU Fundamentals – Compute Shaders](https://webgpufundamentals.org/webgpu/lessons/webgpu-compute-shaders.html) și [Storage Buffers](https://webgpufundamentals.org/webgpu/lessons/webgpu-storage-buffers.html)
- [WGSL – specificația](https://www.w3.org/TR/WGSL/)
- [Toomre & Toomre (1972): Galactic Bridges and Tails](https://ui.adsabs.harvard.edu/abs/1972ApJ...178..623T/abstract)
- [Density wave theory – Wikipedia](https://en.wikipedia.org/wiki/Density_wave_theory)
- [GPU Gems 3, cap. 31: Fast N-Body Simulation with CUDA](https://developer.nvidia.com/gpugems/gpugems3/part-v-physics-simulation/chapter-31-fast-n-body-simulation-cuda)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
