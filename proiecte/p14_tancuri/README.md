# Proiect 14 – Poligon de tancuri și elicoptere

**Scop:** un poligon de tragere pe un teren deluros, cu un tanc condus de voi: șasiul, turela, țeava,
șenilele și roțile formează o ierarhie de transformări, iar șenilele „se derulează” în jurul roților.
Deasupra patrulează un elicopter cu rotoarele animate. Trageți în ținte cu proiectile balistice; pe extinderi,
urmele șenilelor și craterele rămân pe teren (desenate într-o textură care nu se șterge), apar exploziile cu
particule, vederea termică și cea de noapte, iar ținta se alege cu un click.

**Laboratoare pe care se sprijină:** lab06 (atlas de texturi), lab07 (instancing), lab08 (cameră, ierarhii),
lab09 (OBJ, iluminare), lab10 (UBO, lumini spot), lab11 (particule, transform feedback), lab12 (FBO,
post-procesare), lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` construiește terenul (`Heightfield::FromNoise`, 257 × 257 puncte la 2 m,
cu dealuri pe margini și o platformă plată pentru bază), cerul, cele 10 ținte (pe un arc în fața bazei, cu
fața spre ea) și obstacolele instanțiate: blocuri de beton, arici antitanc în linii, ziduri în ruină, butoaie.
Toate modelele sunt încărcate; deocamdată se desenează doar șasiul tancului, la bază, și elicopterul, oprit
deasupra ei. Camera are trei moduri (C): din spate, din cabină și liberă.

Modelele, în `assets/` (fiecare piesă mobilă are originea în articulația ei; fața spre −Z):
- `tanc_corp.obj` (șasiul, originea pe sol), `tanc_turela.obj` (se așază la (0; 2,05; 0,3) pe șasiu),
  `tanc_teava.obj` (la (0; 0,45; −1,6) pe turelă, gura la z = −4,9), toate cu `tanc.png`;
- `senila.obj`: bucla unei șenile (0,9 m înălțime, 6,7 m lungime, în jurul axei X), cu `senila.png`;
  coordonata v crește de-a lungul buclei: v = metri / 1,36 (o textură = 8 zale); se pune la x = ±1,45;
- `roata_rulare.obj`: raza 0,42 m, axa X; 6 pe fiecare parte, la y = 0,45, între z = −2,9 și 2,9;
- `elicopter.obj`, `rotor.obj` (la (0; 2,9; 0,2)), `rotor_coada.obj` (axa X, la (0,35; 2,3; 8,6)), cu
  `elicopter.png`;
- `tinta.obj` (panou de 3 × 2 m cu centrul la 2 m înălțime, fața spre +Z), `bloc.obj`, `arici.obj`,
  `zid.obj`, `butoi.obj`, cu `tinta.png` și `obstacole.png`; `iarba.png` (16 m);
- `sunete/`: motorul tancului, șenilele, tunul, explozia, elicopterul, vântul.

Modelele sunt proprii și simplificate (un tanc și un elicopter generici, fără însemne reale);
`make_assets.py` le regenerează, iar `python tools/sound_kit.py p14_tancuri` regenerează sunetele.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p14_tancuri`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p14_tancuri` și `emrun build/web/bin/p14_tancuri.html`.
3. Lucrați în `proiecte/p14_tancuri/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Ierarhia de transformări.** Fiecare piesă se desenează cu matricea părintelui înmulțită cu transformarea
ei locală: `turelă = șasiu · T(0; 2,05; 0,3) · Ry(unghiTurelă)`, `țeavă = turelă · T(0; 0,45; −1,6) ·
Rx(elevație)`. Rotind turela, țeava o urmează; înclinând șasiul pe pantă, toate piesele se înclină. Gura
țevii, în lume, este `țeavă · (0, 0, −4,9, 1)`: de acolo pleacă proiectilul, pe direcția `țeavă · (0, 0, −1, 0)`.

**Direcția diferențială.** Un tanc nu are roți care bracează: virează rulând șenilele cu viteze diferite. Cu
viteza de înaintare v și viteza unghiulară ω, șenila din stânga merge cu v − ω·b, iar cea din dreapta cu
v + ω·b (b = 1,45 m, jumătate din ecartament); cu v = 0 tancul se rotește pe loc. Fiecare șenilă își adună
distanța parcursă: cu ea se deplasează coordonata de textură (zalele „curg” în jurul roților) și se rotesc
roțile (unghiul = distanța / rază).

**Balistica.** Proiectilul are viteza inițială v₀ pe direcția țevii și cade sub gravitație: la fiecare pas,
`viteza.y −= g·dt; poziția += viteza·dt`. Pentru a lovi un punct aflat la distanța orizontală x și înălțimea y
față de țeavă, unghiul este θ = atan((v² − √(v⁴ − g(g·x² + 2·y·v²))) / (g·x)) (traiectoria joasă).

**Textura persistentă (FBO acumulativ).** Un framebuffer care nu se șterge la fiecare cadru păstrează tot ce
s-a desenat în el. Desenând de sus (proiecție ortografică peste tot terenul) câte un dreptunghi pentru
fiecare bucată nouă de urmă și un disc pentru fiecare crater, textura adună istoria poligonului; shaderul
terenului o citește după poziția în lume (`uv = xz / latură + 0,5`).

**Vederea termică.** O cameră termică arată temperatura, nu lumina. Imitație: post-procesarea transformă
luminozitatea în paleta albastru → roșu → galben, iar scena se desenează cu mediul întunecat și cu „lumină
proprie” (emisie) pe obiectele calde: motorul, șenilele, țeava după tragere, elicopterul.

## Rezultatul așteptat

![Proiect 14 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: tancul trage spre ținte (fumul la gura țevii, explozia în depărtare, praful de sub
șenile); în colț, vederea termică.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Tancul articulat.** Șasiul, turela, țeava, șenilele și roțile de rulare, ca ierarhie de transformări;
   turela se rotește (Q/E) și țeava se ridică sau coboară (R/F, între −6° și +20°).
2. **Conducerea.** Înainte și înapoi (W/S), virajul cu direcție diferențială (A/D, și pe loc); tancul urmează
   înălțimea și înclinarea terenului; textura șenilelor se derulează și roțile se învârt după distanța
   fiecărei șenile; tancul nu trece prin obstacole și ținte și nu iese din poligon.
3. **Elicopterul.** Patrulează pe o traiectorie închisă (spline) la ~45 m deasupra terenului, orientat pe
   direcția de mers și înclinat în viraje; rotorul principal și cel de coadă se învârt.
4. **Tragerea.** Spațiu trage (reîncărcare 2,5 s); proiectilul zboară balistic din gura țevii; la impact cu
   terenul, un obstacol sau o țintă apare o explozie, iar ținta lovită se răstoarnă (și se ridică după un timp).
5. **Ziua, noaptea și HUD-ul.** N comută ziua și noaptea; noaptea, farurile tancului (spoturi). HUD-ul arată
   viteza, unghiurile turelei și țevii, starea reîncărcării și loviturile.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele tancului (cu turela și șenilele),
ale elicopterului, obstacolelor și țintelor, iar noaptea cele date de lună; sunetele: motorul (tonul după
viteză și viraj), zgomotul șenilelor (după viteză), tunul, exploziile (3D, mai încet în depărtare), elicopterul
(3D) și vântul.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Urmele șenilelor și craterele exploziilor desenate într-o textură persistentă (FBO acumulativ), citită de
  shaderul terenului (*avansată*).
- Exploziile, fumul de la gura țevii și praful de sub șenile, cu particule pe GPU (transform feedback).
- Vederea termică și cea de noapte, în post-procesare, plus vederea prin ochitor, cu reticul (*avansată*).
- Ochirea automată: click pe o țintă (picking) → turela și țeava se rotesc singure spre ea, cu unghiul balistic.
- Farul de căutare al elicopterului, care urmărește tancul noaptea; butoaiele care explodează în lanț; reculul
  țevii.

**Nota 10:** terenul (cu urmele) și tancul desenate în WebGPU, pe lângă varianta WebGL2.

## Indicații

- Înălțimea și înclinarea șasiului: luați terenul în cele patru colțuri ale șenilelor (x = ±1,45, z = ±3);
  media dă poziția, diferența față–spate dă axa −Z, iar stânga–dreapta axa X (ca la mașina din tema 13).
- Pentru derularea șenilei nu modificați geometria: e suficient `vTexCoords.y − uScroll` în vertex shader,
  cu `uScroll` = distanța parcursă / 1,36.
- La 250 m/s proiectilul parcurge ~4 m pe cadru: împărțiți pasul în 4 și testați impactul după fiecare, altfel
  trece prin panourile subțiri.
- Lovirea unei ținte: aduceți punctul în coordonatele ei (`inverse(matriceaȚintei) · p`) și verificați cutia
  panoului (|x| < 1,5, y între 1 și 3, |z| mic).
- Textura urmelor: un FBO de 2048² pe 512 m (25 cm pe texel), golit o singură dată; desenați cu amestecul
  `glBlendEquation(GL_MAX)`, ca o urmă desenată de două ori să nu se închidă la culoare. Zalele individuale
  (17 cm) nu încap: desenați grupuri de zale.
- Rotirea turelei spre o direcție: aduceți direcția în coordonatele șasiului (`inverse(șasiu)`), luați
  unghiul cu `atan2(−x, −z)` și apropiați-vă de el cu o viteză maximă (de exemplu 40°/s), pe drumul cel mai
  scurt (unghiul diferenței adus în [−π, π]).

## Resurse

- [Learn OpenGL – Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers)
- [WebGL2 Fundamentals – Scene Graph](https://webgl2fundamentals.org/webgl/lessons/webgl-scene-graph.html)
- [Projectile motion (Wikipedia) – unghiul necesar pentru a atinge o țintă](https://en.wikipedia.org/wiki/Projectile_motion#Angle_%CE%B8_required_to_hit_coordinate_(x,_y))
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
