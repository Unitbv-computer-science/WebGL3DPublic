# Laborator 7 – Instancing și matrici ca atribute

**Scop:** desenarea a mii de obiecte cu un singur draw call (`glDrawArraysInstanced`), atribute pe
instanță (`glVertexAttribDivisor`), matrici `mat4` trimise ca atribute și `gl_InstanceID`.

**Curs asociat:** C5 – Transformări și instancing.

**Cod de bază:** `starter/main.cpp` mișcă până la 50 000 de săgeți (poziție, viteză, mărime, culoare) și le
desenează pe rând: pentru fiecare setează uniformele `uModel` și `uColor` și face un `glDrawArrays`.
Fereastra ImGui arată numărul de cadre pe secundă și de draw calls. Shader-ul `instanced.vert` este un
schelet pe care îl completați.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab07_instancing`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab07_instancing` și `emrun build/web/bin/lab07_instancing.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab07_instancing/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Costul unui draw call.** Fiecare apel `glDrawArrays` trece prin JavaScript, prin validarea WebGL și
prin driver. Pentru câteva sute de obiecte nu contează, dar la zeci de mii de obiecte timpul se duce pe
apeluri, nu pe desenare. În browser costul este mai mare decât pe desktop, din cauza validării.

**Instancing.** `glDrawArraysInstanced(mod, primul, numar, instante)` desenează aceeași geometrie de
mai multe ori dintr-un singur apel. Fiecare copie (instanță) are numărul ei, `gl_InstanceID`, disponibil în
vertex shader.

**Atribute pe instanță.** Datele care diferă între instanțe (poziție, culoare, mărime) stau într-un buffer
separat. `glVertexAttribDivisor(locatie, 1)` spune că atributul avansează o dată pe instanță, nu o dată pe
vârf. Bufferul se actualizează la fiecare cadru cu `glBufferSubData`.

**Matrici ca atribute.** Un atribut are cel mult 4 componente, deci un `mat4` ocupă 4 locații
consecutive (câte o coloană). În shader: `layout(location = 3) in mat4 aModel;`. În C++ se configurează
patru atribute, cu offset-urile 0, 16, 32 și 48 de octeți, fiecare cu divizorul 1.

**Unde se calculează?** Matricea pe CPU (cu GLM) înseamnă 64 de octeți pe instanță. Varianta mai ieftină
este să trimitem doar poziția, unghiul și mărimea (16 octeți) și să construim matricea în vertex shader.

## Rezultatul așteptat

![Laborator 7 – Instancing și matrici ca atribute – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Poziția pe instanță (2 p).** Creați un buffer cu câte un `vec2` (poziția) pentru fiecare săgeată,
   legat la atributul 1 cu `glVertexAttribDivisor(1, 1)`. În `instanced.vert` adunați `aOffset` la vârful
   formei și desenați toate săgețile cu `glDrawArraysInstanced(GL_TRIANGLES, 0, 6, count)`. Actualizați
   bufferul la fiecare cadru cu `glBufferSubData`.
2. **Culoarea pe instanță (2 p).** Trimiteți culoarea fiecărei săgeți ca 4 octeți normalizați
   (`GL_UNSIGNED_BYTE`, `normalized = GL_TRUE`) la atributul 2, cu divisor 1. Culorile nu se schimbă:
   trimiteți-le o singură dată.
3. **Matricea pe instanță (3 p).** Înlocuiți poziția cu matricea de modelare (`ModelMatrix`, calculată cu
   GLM: translație, rotație după direcția de deplasare, scalare). Un `mat4` ocupă 4 locații consecutive
   (3, 4, 5, 6), câte o coloană `vec4`: apelați `glVertexAttribPointer` și `glVertexAttribDivisor` pentru
   fiecare, cu `stride = sizeof(glm::mat4)` și `offset = coloana * sizeof(glm::vec4)`.
4. **Comparație (2 p).** Cu un checkbox „Instancing”, alegeți între desenarea cu bucla din codul de bază și
   cea instanțiată. Completați în raport un tabel cu cadrele pe secundă pentru 1 000, 10 000 și 50 000 de
   săgeți, în ambele variante, și explicați diferența.
5. **gl_InstanceID (1 p).** Cu un checkbox, colorați săgețile în shader după `gl_InstanceID` (de exemplu,
   o nuanță din cercul cromatic, `gl_InstanceID / uInstanceCount`), fără bufferul de culori.

## Bonus

- Mutați animația pe GPU: trimiteți o singură dată poziția inițială și viteza fiecărei săgeți și calculați
  poziția în vertex shader din `uTime` (ricoșeul cu `abs(mod(...))`). Ce se întâmplă cu timpul pe cadru?
- Folosiți `glVertexAttribDivisor(2, 10)`: ce culoare primesc instanțele și de ce?

## Indicații

- Divisor 0 (implicit): atributul avansează la fiecare vârf. Divisor 1: avansează la fiecare instanță.
  Starea divisor-ului se salvează în VAO, ca și restul formatului atributelor.
- Alocați bufferul de matrici o singură dată, pentru numărul maxim de instanțe (`glBufferData` cu
  `nullptr` și `GL_DYNAMIC_DRAW`), și trimiteți la fiecare cadru doar `count` matrici cu `glBufferSubData`.
- GLM păstrează matricile pe coloane, ca GLSL: coloana `i` a lui `glm::mat4` începe la octetul `16 * i`.
- Măsurați în build-ul Release (`cmake --preset web-release`): în Debug, aserțiunile Emscripten
  (`-sASSERTIONS=2`) încetinesc fiecare apel WebGL, deci mai ales bucla cu un draw call pe săgeată.

## Resurse

- [WebGL2 Fundamentals – Instanced drawing](https://webgl2fundamentals.org/webgl/lessons/webgl-instanced-drawing.html)
- [Learn OpenGL – Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing)
- [MDN – vertexAttribDivisor](https://developer.mozilla.org/en-US/docs/Web/API/WebGL2RenderingContext/vertexAttribDivisor)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
