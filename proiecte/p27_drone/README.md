# Proiect 27 – Misiuni cu drone

**Scop:** o aplicație în care programați misiuni pentru un grup de drone, într-un peisaj 3D cu dealuri, un sat,
copaci și păsări. Desenați cu mouse-ul traseul pe teren, alegeți formația (linie, V, cerc, grilă) și porniți
misiunea: dronele decolează, se așază în formație și parcurg traseul împreună, păstrând distanța dintre ele.
Urcă din timp înaintea dealurilor și a clădirilor, ocolesc păsările și sunt împinse de vânt. Dacă o dronă se
lovește de ceva, este doborâtă, iar celelalte refac formația. Fiecare dronă are o cameră, iar imaginea ei apare
în panoul de control.

**Laboratoare pe care se sprijină:** lab07 (instancing, culori pe instanță), lab08 (cameră), lab09 (OBJ,
iluminare), lab10 (UBO), lab11 (particule), lab12 (FBO, render to texture, post-procesare), lab14 (WebGPU,
pentru nota 10).

**Cod de bază:** `starter/main.cpp` conține scena gata construită și un zbor simplu:

- **Terenul** (720 × 720 m, din zgomot Perlin, cu un deal mare în nord și o creastă în vest), **satul** (16 case,
  două blocuri, turnul de apă și hangarul, într-un singur mesh cu fațada repetată pe etaje), **copacii** (320,
  instanțiați, aplecați de vânt), platforma de decolare cu mâneca de vânt și cerul.
- **Obstacolele** (`obstacles`): fiecare clădire e o cutie, fiecare coroană de copac un cilindru, cu baza și
  vârful. `Distance(p)` dă distanța pe orizontală până la obstacol, `Away(p)` direcția de ieșire, iar
  `Contains(p, margin)` spune dacă punctul e în obstacol. `ClearHeight(p, r)` dă cel mai înalt teren sau obstacol
  din jurul unui punct.
- **Traseul** (`Route`): o polilinie în planul xz, cu `At(s)` și `Dir(s)` după distanța parcursă; banda
  traseului pe teren (`RebuildRouteMesh`) e galbenă, iar partea parcursă devine verde. Deocamdată traseul este
  unul de probă (`DemoRoute`).
- **16 drone** (instanțiate, culoarea pe instanță, elicele se rotesc) pe platformă. Enter le pornește: urmează
  un **lider virtual** care merge pe traseu (`leader`, `leaderS`), fiecare la locul ei din formație
  (`Slot(formation, i, n)`, în sistemul liderului: x = dreapta, z = în spate). Deocamdată zboară doar în
  linie, la altitudine constantă deasupra terenului de sub lider, și trec prin tot.
- **Două stoluri de păsări** (24) care zboară în cerc, cu aripile care bat, și **vântul** (cu rafale și direcție
  care se schimbă încet), vizibil la copaci și la mâneca de vânt.
- Camera: liberă (WASD + click dreapta), din spatele grupului sau din drona selectată (C), vederea de sus (T).

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (modele proprii, simple): `drona.obj`
(0,9 m între motoare, fața spre −Z, camera sub bot; culoarea carcasei vine din culoarea instanței), `elice.obj`,
`pasare.obj` și `aripa.obj` (cealaltă aripă e oglindită), `copac.obj`, `brad.obj`, atlasul `drone.png`,
`iarba.png`, `fatada.png` (un etaj de 3 m cu o fereastră) și `platforma.png`. Sunetele din `assets/sunete/`
(rotoarele, vântul, păsările, explozia, click-ul, semnalul de misiune îndeplinită) sunt generate de
`python tools/sound_kit.py p27_drone`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p27_drone`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p27_drone` și `emrun build/web/bin/p27_drone.html`.
3. Lucrați în `proiecte/p27_drone/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Liderul virtual și formația.** Grupul nu are o dronă-șef: un punct imaginar (liderul) parcurge traseul, iar
fiecare dronă are un loc fix în sistemul lui de coordonate (în dreapta, în spate, deasupra). Poziția-țintă a
dronei este `lider + dreapta·x + sus·y − înainte·z`. Schimbarea formației înseamnă alte locuri; ca trecerea să
fie treptată, locul curent al fiecărei drone se deplasează spre noul loc cu o viteză limitată. Locurile se
atribuie doar dronelor active, în ordine: când una lipsește, celelalte primesc locuri noi și formația se
reface.

**Comportamente de pilotare (steering).** Fiecare dronă își calculează o *viteză dorită* ca sumă de
contribuții: spre locul ei (proporțional cu distanța, plus viteza liderului), departe de celelalte drone prea
apropiate (separare), departe de păsări, în lateral de lângă obstacole. Diferența dintre viteza dorită și cea
actuală dă accelerația, limitată la ce pot motoarele. Astfel mișcarea rămâne lină, iar contribuțiile se combină
fără reguli speciale pentru fiecare situație.

**Privitul înainte.** O dronă care reacționează doar la terenul de sub ea lovește panta unui deal abrupt. Ca să
urce din timp, verificați și pozițiile în care va fi peste 1–3 secunde (poziția + viteza · t) și luați cea mai
mare altitudine minimă dintre ele. La fel liderul: se uită zeci de metri înainte pe traseu.

**Stolul (boids).** Fiecare pasăre urmează trei reguli simple față de vecinii apropiați: *coeziune* (spre centrul
vecinilor), *aliniere* (aceeași direcție ca ei) și *separare* (nu prea aproape). Din ele apare comportamentul de
stol, fără ca vreo pasăre să conducă.

**Camera fiecărei drone.** Scena se poate randa într-o textură: un framebuffer (`gl::Framebuffer`) cu o textură
de culoare și una de adâncime. Pentru fiecare dronă se desenează scena din camera ei într-un framebuffer mic,
apoi textura lui se afișează în panou cu `ImGui::Image`. Ca să nu desenați scena de 17 ori pe cadru, actualizați
câteva camere pe cadru, pe rând.

## Rezultatul așteptat

![Proiect 27 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: grupul de 16 drone în formație V, din spatele grupului, cu tabla dronelor (imaginea
camerei, viteza, altitudinea) și imaginea mare a dronei 1.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Misiunea.** Traseul se desenează cu mouse-ul pe teren (click și tragere) și se vede pe teren (cu un toggle
   pentru ascundere). Misiunea pornește doar după ce traseul e desenat și se încheie când grupul l-a parcurs.
2. **Formațiile.** Linie, V, cerc și grilă, la alegere oricând în timpul zborului; dronele trec treptat în noua
   formație, iar când o dronă e doborâtă celelalte refac formația aleasă.
3. **Terenul și obstacolele.** Dronele păstrează o altitudine minimă deasupra terenului, urcă din timp înaintea
   dealurilor și ocolesc clădirile și copacii; păstrează distanța între ele. O coliziune (deal, clădire, copac,
   altă dronă) doboară drona: cade la sol.
4. **Păsările și vântul.** Dronele încearcă să evite păsările, iar o coliziune cu o pasăre le doboară. Vântul bate
   dintr-o direcție (reglabilă) și le modifică viteza.
5. **Panoul de control.** Butoanele „Misiune nouă” și „Start”, butoanele formațiilor, toggle-ul traseului și
   tabla dronelor: pentru fiecare, starea (activă / inactivă), viteza și imaginea camerei ei.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele dronelor, păsărilor, clădirilor și
copacilor pe teren; sunetele: rotoarele (3D, după numărul de drone și viteză), vântul, păsările, explozia la
doborâre și semnalul de misiune îndeplinită.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Imaginea fiecărei drone randată în textură (render to texture), cu imaginea mare a dronei selectate (*avansată*).
- Stolurile de păsări „boids” (coeziune, aliniere, separare), care ocolesc terenul.
- Vânt variabil (rafale, direcția care se schimbă) vizibil în copaci și în iarbă (de exemplu în vertex shader).
- Reluarea misiunii: înregistrarea pozițiilor și redarea, cu o cronologie.
- Prăbușirea cu particule (explozie, fum) și lumina exploziei; camera din dronă.

**Nota 10:** simularea dronelor și a păsărilor (steering, boids) într-un compute shader WebGPU, pentru sute de
obiecte, sau desenarea scenei și a camerelor dronelor în WebGPU, pe lângă varianta WebGL2.

## Indicații

- `ScreenRay(camera, AspectRatio(), mouse, dimensiunea ferestrei, origin, dir)` și `terrain.Raycast(origin,
  dir, distanța)` vă dau punctul de pe teren de sub mouse (ca în proiectele 2 și 8).
- Simulați în pași mici (cel mult 25 ms) ca dronele rapide să nu „sară” peste un obstacol subțire între două
  cadre.
- Limitați viteza și accelerația (`ClampLength`): fără limite, suma contribuțiilor produce oscilații.
- Decolarea: cât timp drona e mult sub lider, lăsați-o să urce pe verticală, altfel se lovește de vecinele de pe
  platformă.
- Viteza afișată în panou e cea față de sol: viteza proprie plus deplasarea din vânt.
- Imaginea din framebuffer e întoarsă față de ImGui: `ImGui::Image(id, mărime, ImVec2(0, 1), ImVec2(1, 0))`, cu
  `id = (ImTextureID)(intptr_t)framebuffer.Color()->Id()`.
- Pentru culoarea dronelor pe instanță, desenați cu `Material{.vertexColor = true}`.

## Resurse

- [Craig Reynolds – Flocks, Herds, and Schools (1987)](https://www.cs.princeton.edu/courses/archive/spr01/cs598b/papers/reynolds87.pdf) și [Boids (Wikipedia)](https://en.wikipedia.org/wiki/Boids)
- [Craig Reynolds – Steering Behaviors for Autonomous Characters](https://www.cs.princeton.edu/courses/archive/spr01/cs598b/papers/reynolds00.pdf)
- [Learn OpenGL – Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers) și [Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
