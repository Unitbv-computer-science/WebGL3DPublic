# Laborator 5 – Texturi

**Scop:** crearea texturilor din cod și din fișiere imagine, unitățile de texturare, amestecul a două
texturi, modurile de repetare (*wrap*) și filtrarea (inclusiv mipmap-uri).

**Curs asociat:** C4 – Texturi și sampleri.

**Cod de bază:** `starter/main.cpp` desenează un pătrat indexat (poziție, coordonate de textură, culoare)
cu o textură de 4×4 pixeli creată direct din cod cu `glTexImage2D`. Slider-ul „Mărime” micșorează pătratul.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab05_textures`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab05_textures` și `emrun build/web/bin/lab05_textures.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab05_textures/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Coordonate de textură.** Fiecare vârf primește o pereche (u, v), de obicei între 0 și 1, care spune ce
punct din imagine îi corespunde. Rasterizatorul interpolează (u, v) pe suprafață, iar fragment shader-ul
citește culoarea cu `texture(uTexture, vTexCoords)`.

**Crearea unei texturi.** `glGenTextures`, `glBindTexture(GL_TEXTURE_2D, ...)` și `glTexImage2D`, care
primește dimensiunea, formatul (`GL_RGBA8`) și pixelii. În browser imaginile se încarcă din fișierele
preîncărcate cu *stb_image* (clasa `webgl3d::gl::Texture2D`). Imaginile au originea sus, OpenGL o are jos,
de aceea imaginea se întoarce vertical la încărcare.

**Unități de texturare.** Un shader poate citi mai multe texturi deodată. Fiecare se leagă la altă
unitate (`glActiveTexture(GL_TEXTURE0 + i)`), iar sampler-ul din shader primește numărul unității
(`glUniform1i`). Două texturi se amestecă cu `mix(a, b, factor)`.

**Repetare (wrap).** Pentru coordonate în afara intervalului [0, 1]: `GL_REPEAT` repetă imaginea,
`GL_MIRRORED_REPEAT` o repetă în oglindă, `GL_CLAMP_TO_EDGE` întinde marginea. WebGL2 nu are
`GL_CLAMP_TO_BORDER`.

**Filtrare și mipmap-uri.** La mărire, `GL_NEAREST` dă pătrățele vizibile, iar `GL_LINEAR` interpolează
între texelii vecini. La micșorare, mulți texeli intră într-un pixel și apare zgomot. Soluția sunt
**mipmap-urile** (`glGenerateMipmap`): imaginea redusă succesiv la jumătate, nivelul fiind ales după
distanță. `GL_LINEAR_MIPMAP_LINEAR` este filtrarea triliniară.

## Rezultatul așteptat

![Laborator 5 – Texturi – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Textură din fișier (2 p).** Încărcați `webgl3d::paths::Resource("textures/bricks.png")` într-un
   `webgl3d::gl::Texture2D` și afișați-o în locul texturii de 4×4. Alegeți textura afișată dintr-un
   `ImGui::Combo`.
2. **Două texturi (2 p).** Încărcați și `textures/stones.png`. Legați-o la unitatea de texturare 1
   (`glActiveTexture(GL_TEXTURE1)`), adăugați în shader `uTexture1` și amestecați cele două texturi cu
   `mix(..., uMix)`, cu `uMix` dintr-un slider.
3. **Repetare (2 p).** Înmulțiți coordonatele de textură cu `uTiling` (slider între 0.25 și 8) și alegeți
   modul de wrap: `GL_REPEAT`, `GL_MIRRORED_REPEAT`, `GL_CLAMP_TO_EDGE`. Ce se vede în afara intervalului
   [0, 1] în fiecare caz?
4. **Filtrare (2 p).** Alegeți din ImGui filtrul de mărire (`GL_NEAREST`, `GL_LINEAR`) și pe cel de
   micșorare (cele 6 variante, cu și fără mipmap). Comparați textura de 4×4 mărită și cărămizile micșorate
   (pătrat mic, repetare mare). Ce se întâmplă cu textura de 4×4 dacă alegeți un filtru cu mipmap fără să
   apelați `glGenerateMipmap`?
5. **Culoarea vârfurilor (2 p).** Cu un checkbox, înmulțiți culoarea din textură cu culoarea
   interpolată din vârfuri (`uUseVertexColor`).

## Bonus

- Afișați dimensiunea texturii cu `textureSize(uTexture0, 0)` și citiți un texel exact cu `texelFetch`
  (de exemplu, pixelul roșu al texturii de 4×4).
- Încărcați o textură cu dimensiuni care nu sunt puteri ale lui 2 (în WebGL2 merge și cu mipmap-uri și
  cu `GL_REPEAT`, spre deosebire de WebGL1).

## Indicații

- Un `sampler2D` primește **numărul unității de texturare** (`shader.Set("uTexture1", 1)`), nu id-ul
  texturii. Textura se leagă la unitate cu `glActiveTexture` + `glBindTexture` (sau `Texture2D::Bind(unit)`).
- Imaginile au originea în stânga sus, iar OpenGL/WebGL o are în stânga jos; `Texture2D` le întoarce pe
  verticală (`TextureOptions::flipVertically`). În tabloul din `CreatePixelTexture`, primul rând este cel
  de jos.
- Parametrii de wrap și filtrare aparțin obiectului textură: se aplică texturii legate în momentul
  apelului `glTexParameteri`.
- O textură cu filtru de micșorare cu mipmap, dar fără mipmap-uri, este *incompletă* și se citește ca
  negru (0, 0, 0, 1).
- Imaginile sunt încărcate din sistemul de fișiere virtual al Emscripten (`--preload-file`), nu de pe disc:
  fișierele din `resources/` sunt împachetate în `.data` la compilare.

## Resurse

- [WebGL2 Fundamentals – Textures](https://webgl2fundamentals.org/webgl/lessons/webgl-3d-textures.html)
- [Learn OpenGL – Textures](https://learnopengl.com/Getting-started/Textures)
- [MDN – texImage2D](https://developer.mozilla.org/en-US/docs/Web/API/WebGLRenderingContext/texImage2D)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
