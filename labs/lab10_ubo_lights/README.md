# Laborator 10 – Uniform Buffer Objects și lumini multiple

**Scop:** date comune mai multor shadere într-un *uniform buffer* (UBO), regulile de așezare `std140`,
tablouri de structuri în GLSL, lumini punctuale cu atenuare, reflexie speculară și o lanternă (spot light).

**Curs asociat:** C7 – Iluminare avansată și UBO.

**Cod de bază:** `starter/main.cpp` desenează o podea, 5 sfere și 4 cutii, luminate de o singură lumină
punctuală albă care se rotește deasupra scenei (sfera mică albă). Fiecare shader (`scene`, `marker`)
primește separat matricile `uView` și `uProjection`. Camera se mișcă la fel ca în Lab 8.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab10_ubo_lights`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab10_ubo_lights` și `emrun build/web/bin/lab10_ubo_lights.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab10_ubo_lights/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Uniform Buffer Objects.** Matricile camerei și datele luminilor sunt aceleași pentru toate shaderele
unui cadru. În loc să le setăm separat pentru fiecare program, le punem într-un buffer (`GL_UNIFORM_BUFFER`)
legat la un punct de legare (`glBindBufferBase(GL_UNIFORM_BUFFER, punct, buffer)`). În shader, un bloc
`layout(std140) uniform Camera { mat4 uView; mat4 uProjection; };` este asociat aceluiași punct cu
`glUniformBlockBinding`. Bufferul se actualizează o singură dată pe cadru.

**Regulile std140.** Câmpurile unui bloc nu sunt lipite unul de altul: `vec3` și `vec4` sunt aliniate la
16 octeți, iar fiecare element al unui tablou ocupă un multiplu de 16 octeți. Structura C++ trebuie să aibă
exact aceeași așezare, de obicei cu `glm::vec4` în loc de `vec3` și câmpuri de completare. Offset-urile reale
se pot verifica cu `glGetActiveUniformsiv(..., GL_UNIFORM_OFFSET, ...)`.

**Lumina punctuală.** Direcția spre lumină diferă pentru fiecare fragment: `L = normalize(pozLumina −
pozFragment)`. Intensitatea scade cu distanța d: `1 / (1 + k₁·d + k₂·d²)`.

**Reflexia speculară (Blinn-Phong).** Pata strălucitoare depinde și de poziția camerei: cu vectorul
median `H = normalize(L + V)`, componenta speculară este `pow(max(dot(N, H), 0), shininess)`.

**Lanterna (spot light).** O lumină punctuală care luminează doar într-un con: unghiul dintre direcția
lanternei și direcția spre fragment se compară cu două unghiuri (interior și exterior), cu o trecere lină
între ele (`smoothstep`).

## Rezultatul așteptat

![Laborator 10 – Uniform Buffer Objects și lumini multiple – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Blocul Camera (2 p).** Înlocuiți `uView` și `uProjection` din ambele vertex shadere cu
   `layout(std140) uniform Camera { mat4 uView; mat4 uProjection; vec3 uCameraPosition; };`. În C++:
   o structură cu aceeași așezare, un buffer `GL_UNIFORM_BUFFER` legat la binding point-ul 0 cu
   `glBindBufferBase`, iar pentru fiecare program `glUniformBlockBinding(program,
   glGetUniformBlockIndex(program, "Camera"), 0)`. Actualizați bufferul o singură dată pe cadru.
2. **Lumină punctuală (2 p).** Adăugați atenuarea cu distanța (de exemplu
   `(1 − (d / raza)²)² / (1 + d²)`, limitată la [0, 1]) și reflexia speculară Blinn-Phong
   (`pow(max(dot(N, H), 0), stralucire)`, cu `H = normalize(L + V)`). Raza, intensitatea și strălucirea
   se aleg din ImGui.
3. **Mai multe lumini (2 p).** Declarați `struct PointLight { vec3 position; float radius; vec3 color;
   float intensity; };` și `uniform PointLight uPoint[8]; uniform int uPointCount;`, setați fiecare câmp
   (`"uPoint[3].color"`) și adunați contribuțiile într-un `for`. Desenați o sferă mică, de culoarea ei,
   pentru fiecare lumină.
4. **Blocul Lights (2 p).** Mutați luminile într-un `layout(std140) uniform Lights { ... }` la binding
   point-ul 1 și trimiteți-le cu un singur `glBufferSubData`. Scrieți structura C++ corespunzătoare
   (`static_assert` pe mărime) și afișați în ImGui offset-urile date de
   `glGetUniformIndices` + `glGetActiveUniformsiv(..., GL_UNIFORM_OFFSET, ...)` lângă cele din C++
   (`offsetof`).
5. **Lanterna (2 p).** O lumină spot în poziția camerei, pe direcția în care privește
   (`camera.Forward()`). Intensitatea scade între conul interior și cel exterior cu
   `smoothstep(cos(exterior), cos(interior), dot(-L, directie))`. Din ImGui: on/off și cele două unghiuri.

## Bonus

- Câte lumini încap într-un bloc? Afișați `GL_MAX_UNIFORM_BLOCK_SIZE` și
  `GL_MAX_FRAGMENT_UNIFORM_VECTORS` și creșteți numărul maxim de lumini.
- Adăugați o lumină direcțională (soarele) în același bloc.

## Indicații

- `std140`: `float`/`int` ocupă 4 octeți, `vec2` 8, `vec3` și `vec4` sunt aliniate la 16; un `vec3` urmat
  de un `float` încap împreună în 16 octeți. Elementele tablourilor și structurile încep la multipli de 16,
  iar `mat4` ocupă 64 de octeți. `bool` din bloc ocupă 4 octeți: folosiți `int` și în C++.
- În GLSL ES 3.00 nu există `layout(binding = N)`; legătura bloc → binding point se face din C++.
- Un bloc folosit în vertex și fragment shader trebuie să fie identic în ambele, inclusiv ca precizie:
  de aceea fragment shader-ul are `precision highp float;`.
- `glBufferSubData` scrie în bufferul legat **acum** la `GL_UNIFORM_BUFFER`, nu în cel de la binding
  point: legați bufferul potrivit înainte (altfel: `INVALID_VALUE: bufferSubData: buffer overflow`).

## Resurse

- [WebGL2 Fundamentals – Point lighting](https://webgl2fundamentals.org/webgl/lessons/webgl-3d-lighting-point.html)
- [WebGL2 Fundamentals – Spot lighting](https://webgl2fundamentals.org/webgl/lessons/webgl-3d-lighting-spot.html)
- [Learn OpenGL – Advanced GLSL (Uniform buffer objects)](https://learnopengl.com/Advanced-OpenGL/Advanced-GLSL)
- [Learn OpenGL – Multiple lights](https://learnopengl.com/Lighting/Multiple-lights)
- [Learn OpenGL – Light casters](https://learnopengl.com/Lighting/Light-casters)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
