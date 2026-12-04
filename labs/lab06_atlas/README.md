# Laborator 6 – Atlase de texturi și texture arrays

**Scop:** mai multe imagini într-o singură textură (atlas), sprite-uri animate, problemele de filtrare la
marginea celulelor și alternativa din WebGL2: `GL_TEXTURE_2D_ARRAY`.

**Curs asociat:** C4 – Texturi și sampleri.

**Cod de bază:** `starter/main.cpp` afișează în stânga jos tot atlasul `resources/textures/atlas.png`
(256×256, 4×4 celule de 64×64: 8 cadre ale unei monede care se rotește și 8 dale) și, în dreapta, o hartă
de 8×6 dale desenată cu un singur `glDrawArrays`. Fiecare dală are atributul `aLayer` (numărul celulei), iar
fragment shader-ul calculează din el coordonatele în atlas. Observați liniile subțiri dintre dale.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab06_atlas`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab06_atlas` și `emrun build/web/bin/lab06_atlas.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab06_atlas/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Atlasul de texturi.** Mai multe imagini mici (cadrele unei animații, dalele unei hărți) se pun într-o
singură imagine mare, așezate pe o grilă. Avantajul: o singură textură legată pentru toate obiectele, deci
mai puține schimbări de stare și mai multe obiecte desenate dintr-un apel. Coordonatele de textură ale unei
celule se calculează din numărul ei: coloana `i % N`, rândul `i / N`, apoi `uv = (celula + uvLocal) / N`.

**Sprite-uri animate.** O animație este o succesiune de celule: la fiecare cadru se alege celula
`floor(timp × fps) % numarCadre`. Doar coordonatele de textură se schimbă, geometria rămâne aceeași.

**Problema marginilor.** Cu filtrarea `GL_LINEAR`, un pixel de la marginea unei celule amestecă texeli
din celula vecină, iar mipmap-urile amestecă celule întregi. Apar linii subțiri între dale. Remedii:
marginea celulei repetată de câțiva pixeli (*padding*), coordonate trase cu o jumătate de texel spre
interior sau filtrarea `GL_NEAREST`.

**Texture arrays.** WebGL2 are `GL_TEXTURE_2D_ARRAY`: mai multe imagini de aceeași dimensiune, numite
straturi (*layers*), într-o singură textură. Se creează cu `glTexStorage3D` (sau `glTexImage3D`) și se
umplu strat cu strat cu `glTexSubImage3D`. În shader se citesc cu `texture(uArray, vec3(uv, strat))`.
Fiecare strat are mipmap-urile lui, deci marginile nu se mai amestecă, iar `GL_REPEAT` funcționează pe
fiecare strat.

## Rezultatul așteptat

![Laborator 6 – Atlase de texturi și texture arrays – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **O celulă din atlas (2 p).** Scrieți `glm::vec4 CellRect(int index)` care întoarce colțul din stânga jos
   și mărimea celulei `index` în coordonate de textură (celulele sunt numerotate pe rânduri, de sus în jos;
   în coordonatele de textură `v = 0` este jos). Desenați, mai mare, celula aleasă cu
   `ImGui::SliderInt("Celula", ...)`, folosind uniforma `uUvRect` din `sprite.vert`.
2. **Sprite animat (2 p).** Cu un checkbox „Animație”, alegeți cadrul monedei (celulele 0–7) după timp:
   `cadru = (int)(Time() * cadrePeSecunda) % 8`, cu un slider pentru numărul de cadre pe secundă.
3. **Scurgerea dintre celule (2 p).** Explicați liniile dintre dale: la marginea unei celule, filtrul liniar
   (și mipmap-urile) amestecă pixeli din celula vecină. În `tilemap.frag`, limitați coordonatele locale la
   `[uInset / 64, 1 − uInset / 64]`, cu `uInset` (în texeli) dintr-un slider. Ce valoare elimină liniile la
   mărimea normală? Ce se întâmplă când micșorați harta (slider-ul „Mărime dale”)?
4. **Texture array (3 p).** Creați un `GL_TEXTURE_2D_ARRAY` de 64×64 cu 16 straturi (`glTexStorage3D`) și
   copiați fiecare celulă din atlas în stratul ei cu `glTexSubImage3D`. Citiți atlasul cu
   `webgl3d::gl::ReadImage(..., 4)` și folosiți `glPixelStorei(GL_UNPACK_ROW_LENGTH, 256)` ca să trimiteți
   direct celula din imagine. Generați mipmap-urile. În shader folosiți `sampler2DArray` și
   `texture(uTiles, vec3(uv, strat))`; un checkbox alege între atlas și texture array.
5. **Repetare pe strat (1 p).** Înmulțiți coordonatele cu `uTiling` (1–4) doar pentru texture array.
   De ce nu se poate face același lucru cu `GL_REPEAT` pe atlas?

## Bonus

- Animați apa și lava: alternați stratul dalelor între două variante (de exemplu cu `uTime` în shader).
- Puneți câteva monede animate pe hartă, desenate tot din texture array (straturile 0–7).

## Indicații

- `glTexStorage3D` alocă toate nivelurile o singură dată (textură *imutabilă*); `glTexSubImage3D` scrie
  în ea. Al treilea offset (`zoffset`) este stratul, iar `depth = 1` scrie un singur strat.
- `GL_UNPACK_ROW_LENGTH` spune câți pixeli are un rând al imaginii din memorie. Cu el, pointer-ul către
  primul pixel al celulei este suficient pentru a citi o celulă din mijlocul atlasului. Starea de
  despachetare este globală: readuceți-o la 0 după încărcare.
- `ReadImage` întoarce imaginea pe verticală (originea WebGL este jos), deci rândul de sus al atlasului
  se află la sfârșitul tabloului de pixeli.
- Pentru `sampler2DArray` nu există precizie implicită în GLSL ES: declarați
  `precision mediump sampler2DArray;` (sau `uniform mediump sampler2DArray ...`).
- Un atribut întreg ca `aLayer` se poate trimite ca `float`; `flat` oprește interpolarea între vârfuri.

## Resurse

- [WebGL2 Fundamentals – Data textures](https://webgl2fundamentals.org/webgl/lessons/webgl-data-textures.html)
- [WebGL2 Fundamentals – Texture bleeding with a texture atlas](https://webgl2fundamentals.org/webgl/lessons/webgl-qna-how-to-prevent-texture-bleeding-with-a-texture-atlas.html)
- [Khronos wiki – Array Texture](https://www.khronos.org/opengl/wiki/Array_Texture)
- [MDN – texStorage3D](https://developer.mozilla.org/en-US/docs/Web/API/WebGL2RenderingContext/texStorage3D)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
