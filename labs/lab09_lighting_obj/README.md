# Laborator 9 – Lumină difuză și modele OBJ

**Scop:** iluminarea difuză (Lambert) cu o lumină direcțională, matricea normalelor și un parser propriu
pentru fișiere Wavefront OBJ (fără Assimp, care este prea mare pentru WebAssembly).

**Curs asociat:** C6 – Iluminare (recapitulare SMMG3D) și formate de modele.

**Cod de bază:** `starter/main.cpp` afișează o cutie sau o sferă din engine, care se rotește, colorată
uniform (fără lumină). Camera se mișcă la fel ca în Lab 8 (W/A/S/D, click dreapta + mouse). În
`resources/models` sunt trei modele OBJ, fiecare cu alt format al fețelor:

| Fișier | Conține | Fețe |
| --- | --- | --- |
| `torus.obj` | `v`, `vt`, `vn` | patrulatere `f v/vt/vn` |
| `gem.obj` | `v`, `vn` (o normală pe față) | triunghiuri și un octogon, `f v//vn` |
| `hill.obj` | doar `v` | patrulatere `f v` |


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab09_lighting_obj`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab09_lighting_obj` și `emrun build/web/bin/lab09_lighting_obj.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab09_lighting_obj/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Lumina difuză (Lambert).** O suprafață mată primește cu atât mai multă lumină cu cât este orientată mai
direct spre sursă: intensitatea este `max(dot(N, L), 0)`, unde N este normala unitară a suprafeței, iar L
direcția unitară spre lumină. Pentru o lumină direcțională (Soarele), L este aceeași în toată scena. Se
adaugă o componentă ambientală mică, ca fețele din umbră să nu fie complet negre.

**Matricea normalelor.** Normalele nu se transformă cu matricea model dacă aceasta conține o scalare
neuniformă: ar înceta să fie perpendiculare pe suprafață. Se folosește transpusa inversei părții 3×3:
`mat3(transpose(inverse(model)))`, calculată o dată pe obiect, pe CPU.

**Normale pe față și normale pe vârf.** O normală pe față dă un aspect fațetat (cristal); normale medii
pe vârf (media normalelor triunghiurilor vecine) dau o suprafață netedă. Aceeași poziție poate avea deci
mai multe vârfuri, cu normale diferite.

**Formatul Wavefront OBJ** este text: `v x y z` (poziții), `vt u v` (coordonate de textură), `vn x y z`
(normale) și `f` (fețe). O față enumeră vârfuri ca `poziție/textură/normală`, cu indici care încep de la 1;
părțile lipsă se lasă goale (`f 1//3`). Fețele cu mai mult de trei vârfuri se împart în triunghiuri „în
evantai” (0, k, k+1). Combinațiile identice de indici devin același vârf în buffer. În browser nu folosim
Assimp: biblioteca este prea mare pentru un modul WebAssembly.

## Rezultatul așteptat

![Laborator 9 – Lumină difuză și modele OBJ – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Lumina difuză (2 p).** În `lit.frag`, calculați `max(dot(N, L), 0)`, unde `N` este normala
   normalizată și `L` direcția spre lumină (`uToLight`). Culoarea finală este
   `uObjectColor * (uAmbient + difuz * uLightColor)`. Din ImGui: azimutul și elevația luminii, culoarea ei
   și termenul ambiental.
2. **Matricea normalelor (2 p).** Scalați obiectul neuniform (slider-ul „Scalare”) și comparați
   `mat3(uModel) * aNormal` cu `uNormalMatrix * aNormal`, unde `uNormalMatrix` este transpusa inversei
   (`webgl3d::Transform::NormalMatrix(model)`, calculată pe CPU). Explicați diferența pe sferă.
3. **Parser OBJ (3 p).** Scrieți `webgl3d::MeshData LoadObj(const std::string& path)`: citiți fișierul cu
   `std::ifstream` și liniile `v`, `vt`, `vn`, `f`. Colțurile pot fi `v`, `v/vt`, `v//vn` sau `v/vt/vn`
   (indicii încep de la 1). Împărțiți fețele cu `n` colțuri în `n − 2` triunghiuri (*fan*). Adăugați cele
   trei modele în lista din ImGui.
4. **Vârfuri comune și normale lipsă (2 p).** Folosiți un `std::unordered_map` de la tripletul
   `(v, vt, vn)` la indicele vârfului, ca fiecare combinație să apară o singură dată în bufferul de vârfuri.
   Afișați numărul de vârfuri cu și fără această optimizare. Pentru `hill.obj`, care nu are normale,
   apelați `MeshData::ComputeNormals()`.
5. **Normalele ca RGB (1 p).** Cu un checkbox, afișați normala ca și culoare: `n * 0.5 + 0.5`.

## Bonus

- Iluminare *half-Lambert*: `difuz = (dot(N, L) * 0.5 + 0.5)²`. Comparați partea umbrită.
- Indici negativi (relativi la sfârșitul listei) și liniile `usemtl` / `mtllib` cu culoarea `Kd` din
  fișierul `.mtl` (modelele `tank` din SMMG3D au astfel de fișiere).

## Indicații

- Fișierele din `resources/` sunt în sistemul de fișiere virtual Emscripten (`--preload-file`), deci
  `std::ifstream("/resources/models/torus.obj")` funcționează la fel ca pe desktop. Folosiți
  `webgl3d::paths::Resource("models/torus.obj")`.
- Normalele interpolate între vârfuri nu mai au lungimea 1: normalizați-le în fragment shader.
- La `gem.obj`, fiecare față are normala ei, deci un vârf de pe muchie apare de mai multe ori (o dată
  pentru fiecare față): de aceea muchiile se văd ascuțite.
- `std::istringstream` citește ușor o linie pe cuvinte (`in >> command >> x >> y >> z`).

## Resurse

- [WebGL2 Fundamentals – Directional lighting](https://webgl2fundamentals.org/webgl/lessons/webgl-3d-lighting-directional.html)
- [Learn OpenGL – Basic Lighting](https://learnopengl.com/Lighting/Basic-Lighting)
- [WebGL2 Fundamentals – Loading .obj files](https://webgl2fundamentals.org/webgl/lessons/webgl-load-obj.html)
- [Wavefront OBJ (specificația formatului)](https://paulbourke.net/dataformats/obj/)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
