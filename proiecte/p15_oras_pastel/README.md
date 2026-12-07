# Proiect 15 – Oraș de jucărie în stil pastel

**Scop:** un oraș de jucărie, generat pe o grilă: case de trei tipuri în culori pastel, grădini, străzi cu
treceri de pietoni, un parc cu fântână și roată mare, mașinuțe care circulă și un personaj pe care îl
plimbați prin oraș. Extinderile îi dau aspectul de desen animat (toon shading și contur), sclipici care
strălucește cu bloom, aspectul de machetă (tilt-shift, văzut de sus) și un editor în care schimbați casele
cu un click.

**Laboratoare pe care se sprijină:** lab06 (atlas de texturi), lab07 (instancing, culori pe instanță), lab08
(cameră, ierarhii), lab09 (OBJ, iluminare), lab10 (UBO, lumini punctuale), lab11 (particule), lab12 (FBO,
post-procesare), lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` desenează iarba, străzile, gazonul celor 60 de cvartale (grila de 8 × 8,
fără cele 4 din mijloc, unde e parcul), parcul cu fântâna și suportul roții mari, cerul și personajul
(deocamdată doar corpul, nemișcat). Toate modelele sunt încărcate. Camera are trei moduri (C): din spate,
din ochii personajului și liberă.

Grila: cvartalul (i, j) are centrul la ((i − 3,5) · 22, (j − 3,5) · 22) m; gazonul are 14 m și 0,25 m
înălțime, iar străzile (8 m) sunt pe liniile x, z = 22·k. Modelele, în `assets/` (atlasul `oras.png`, aproape
alb: culoarea vine din culoarea instanței sau a materialului):
- `casa1.obj`, `casa2.obj`, `casa3.obj` (pereții) și `casa1_acoperis.obj` … (acoperișurile): căsuța cu
  acoperiș piramidal, vila cu etaj și turnuleț, casa rotundă; originea pe sol, ușa spre +Z, cel mult 9 × 9 m;
- `copac.obj`, `banca.obj`, `felinar.obj` (globul la 3,6 m), `fantana.obj` (jetul la 2,4 m);
- `masina.obj` (fața spre −Z); `roata_suport.obj` (axul la 13 m), `roata.obj` (în planul XY, raza 10),
  `cabina.obj` (originea în punctul de agățare);
- personajul: `papusa_corp.obj` (1,75 m, fața spre −Z), `papusa_brat.obj` (originea în umăr, se prinde la
  (±0,25; 1,33; 0)), `papusa_picior.obj` (originea în șold, la (±0,1; 0,86; 0));
- `iarba.png` (8 m), `strada.png` (o celulă de 22 m a grilei, cu strada pe mijloc);
- `sunete/`: melodia (cutie muzicală), păsările, clopoțelul, click-ul, sclipirea.

Toate sunt generate de `make_assets.py` (modele proprii, simple), iar sunetele de
`python tools/sound_kit.py p15_oras_pastel`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p15_oras_pastel`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p15_oras_pastel` și `emrun build/web/bin/p15_oras_pastel.html`.
3. Lucrați în `proiecte/p15_oras_pastel/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Culoare pe instanță.** Toate casele de același tip sunt un singur apel de desenare (instancing); pe lângă
matricea fiecărei instanțe, un al doilea buffer dă o culoare pe instanță (`aInstanceColor`), înmulțită cu
textura. Cu un atlas aproape alb, aceeași casă devine roz, bleu sau mentă. Pereții și acoperișul sunt mesh-uri
separate, ca să aibă culori diferite.

**Toon shading.** În loc de lumina continuă (`max(dot(n, l), 0)`), umbrirea are câteva trepte (de exemplu 0,45 /
0,75 / 1); luciul este o pată cu margine tăiată (`smoothstep` îngust peste `pow(dot(n, h), s)`), iar o margine
luminoasă (rim) apare unde normala e aproape perpendiculară pe direcția privirii. Tranzițiile se fac cu
`smoothstep` foarte îngust, ca marginile treptelor să nu fie zimțate.

**Conturul din adâncime.** În post-procesare, pentru fiecare pixel comparăm adâncimea liniară cu a vecinilor:
unde diferența relativă e mare, suntem pe silueta unui obiect și desenăm o linie închisă la culoare. Așa
apare conturul de desen animat fără să desenăm obiectele de două ori.

**Bloom și sclipici.** Bloom-ul extrage pixelii mai luminoși decât un prag, îi încețoșează și îi adună peste
imagine. Sclipiciul: pe suprafață, câteva celule mici (după un hash al poziției) se aprind pe rând (după timp)
cu o luminozitate mult peste 1; bloom-ul le transformă în steluțe.

**Tilt-shift.** Fotografiile cu tilt-shift fac orașele reale să pară machete: doar o bandă orizontală e clară,
iar deasupra și dedesubt imaginea se încețoșează tot mai tare. Efectul merge cel mai bine privind de sus, cu
saturația mărită.

**Picking.** Pentru a afla pe ce cvartal ați dat click, desenăm cvartalele într-un framebuffer ascuns, fiecare
cu un id codificat în culoare (instanța i → i + 1), și citim pixelul de sub mouse (`glReadPixels`).

## Rezultatul așteptat

![Proiect 15 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: orașul văzut de sus, cu toon shading, sclipici pe acoperișuri și tilt-shift.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Orașul pe grilă.** Pe fiecare cvartal o casă (trei tipuri, cu fața spre stradă) sau o grădină; pereții și
   acoperișurile instanțiate, în culori pastel diferite pe instanță; felinare la colțurile cvartalelor; parcul cu
   fântâna, copaci și bănci.
2. **Personajul.** Mers (W/S, A/D), alergare (Shift) și săritură (Spațiu); brațele și picioarele se balansează în
   opoziție (ierarhie: corp → umăr / șold); urcă pe gazon și nu trece prin case, fântână și copaci.
3. **Mașinuțele.** Cel puțin 6 mașinuțe circulă pe inelele de străzi (spline închise), pe banda din dreapta,
   orientate pe direcția de mers; opresc când personajul e în fața lor.
4. **Roata mare.** Se rotește încet; cele 8 cabine sunt agățate la capetele spițelor și rămân verticale.
5. **Ziua, noaptea și HUD-ul.** N comută; noaptea, felinarele (lumini punctuale) și globurile lor aprinse.
   HUD-ul arată comenzile și modul camerei.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele caselor, copacilor, roții mari,
mașinuțelor și ale personajului; sunetele: melodia de fundal (care se poate opri), păsările (ziua),
clopoțelul mașinuțelor care așteaptă personajul (3D), click-ul editorului, sclipirile.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Toon shading într-un shader propriu: lumina în trepte, luciul și marginea luminoasă tăiate, umbrele cu
  margine netă (*avansată*).
- Conturul obiectelor din adâncime, în post-procesare.
- Editorul de oraș: click pe un cvartal (picking) pune o grădină sau unul din cele trei tipuri de case; click pe
  același tip îl rotește (*avansată*).
- Sclipiciul pe acoperișuri, roată și personaj, cu bloom.
- Tilt-shift și o vedere de sus care se rotește în jurul orașului (aspect de machetă); apa fântânii din
  particule.

**Nota 10:** orașul (instanțele cu culori) și toon shading-ul desenate în WebGPU, pe lângă varianta WebGL2.

## Indicații

- Inelele de străzi nu se intersectează între ele (sunt dreptunghiuri concentrice), deci mașinuțele de pe inele
  diferite nu se pot ciocni. Banda din dreapta: poziția pe spline plus `dreapta · 2 m`, unde `dreapta =
  cross(tangentă, sus)`; mergând în sens invers (tangenta negată), aceeași formulă dă cealaltă bandă.
- Cabinele roții: poziția de agățare este `roată · (10 sin a, 10 cos a, 0, 1)`, dar matricea cabinei este doar
  o translație în acel punct (fără rotația roții), ca să rămână verticală.
- Coliziunea personajului cu un obstacol rotund: dacă e mai aproape decât raza, îl împingeți pe direcția de la
  centru, la distanța razei.
- Pentru toon shading porniți de la `lit.frag` din `proiecte/common/shaders` și înlocuiți `Lighting` cu propria
  funcție, care folosește tot `ShadowFactor`.
- Pentru culoarea pe instanță, desenați cu `Material{.vertexColor = true}` (în `lit.vert`, `vColor` primește
  culoarea instanței).

## Resurse

- [Learn OpenGL – Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing) și [Bloom](https://learnopengl.com/Advanced-Lighting/Bloom)
- [Roystan – Toon Shader](https://roystan.net/articles/toon-shader/)
- [Tilt-shift photography (Wikipedia)](https://en.wikipedia.org/wiki/Tilt%E2%80%93shift_photography)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
