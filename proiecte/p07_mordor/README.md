# Proiect 7 – Drumul spre Mordor

**Scop:** o călătorie inspirată din *Stăpânul Inelelor*: de la satul cu case îngropate în deal, prin
pădure și peste dealuri, printr-o trecătoare între munți, până în Mordor, la vulcanul cu lavă și la
turnul cu „ochiul” care te urmărește. Relieful nu e un fișier, ci o funcție de zgomot calculată în vertex
shader. Proiectul exersează terenul procedural, instancing-ul, personajul third-person animat și
post-procesarea cu adâncimea scenei (ceață, color grading).

**Laboratoare pe care se sprijină:** lab07 (instancing), lab08 (cameră, skybox), lab09 (OBJ, iluminare),
lab10 (UBO, lumini), lab11 (particule cu transform feedback), lab12 (FBO, post-procesare), lab14 (WebGPU,
pentru nota 10).

**Cod de bază:** `starter/main.cpp` desenează o lume plată de 2,8 × 2 km (o grilă ale cărei înălțimi le
calculează `starter/shaders/terrain.vert`), drumul (o spline de la vest la est, ca bandă pe teren), satul
(`assets/casa_hobbit.obj`, case orientate spre drum, și copacul mare din mijloc), turnul (`assets/turn.obj`)
cu ochiul și personajul, un hobbit din forme simple (trunchi, picioare și brațe ca mesh-uri separate),
urmărit de cameră. `C` schimbă camera (din spate, din ochii personajului, liberă), iar `1/2/3` îl duc în
sat, la trecătoare sau în Mordor.

`starter/shaders/relief.glsl` are deja zgomotul (`Noise`, `Fbm`) și harta lumii (centrul Mordorului,
vulcanul, `MordorFactor`); aceleași funcții sunt și în `main.cpp`. Modelele din `assets/` (copacii, casa,
turnul) sunt generate de `make_assets.py`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p07_mordor`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p07_mordor` și `emrun build/web/bin/p07_mordor.html`.
3. Lucrați în `proiecte/p07_mordor/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Zgomot și fBm.** *Value noise*: în fiecare colț al unei grile se ia o valoare aleatoare (un hash al
coordonatelor întregi), iar între colțuri se interpolează neted. Suma mai multor „octave” (frecvența dublă,
amplitudinea pe jumătate) dă *fractal Brownian motion*: dealuri mari cu detalii mici. Zgomotul „ridged”
(`1 − |2n − 1|`) are creste ascuțite, ca munții.

**Relieful în vertex shader.** Grila e plată; shaderul calculează înălțimea fiecărui vârf din `Height(x, z)`,
iar normala din diferențe finite (încă două evaluări, la x + e și la z + e). Avantaje: nimic de încărcat,
relief infinit și ușor de modificat. Dezavantaj: CPU-ul are nevoie și el de înălțime (personajul, copacii,
casele, camera), deci funcția se scrie de două ori, identic. De aceea hash-ul folosește operații pe întregi
fără semn: dau exact același rezultat în C++ și în GLSL (`sin` și `fract` cu numere mari nu).

**Funcții compuse.** Lumea se construiește adunând termeni: dealurile (fBm), câmpia Mordorului (un cerc în
care relieful coboară), creasta munților (o gaussiană în distanța față de cerc, cu o trecătoare unde unghiul
e aproape de 180°) și vulcanul (un con cu un crater scăzut în vârf). Termenii care sunt zero departe de
munte nu se mai calculează: zgomotul e scump când e evaluat de trei ori pe vârf.

**Ceața din adâncime.** După ce scena e desenată într-un FBO, un shader pe tot ecranul citește adâncimea
fiecărui pixel, reconstruiește poziția lui în lume (cu inversa matricei vedere–proiecție) și calculează cât
de multă ceață e între cameră și punct. Pentru o ceață care scade exponențial cu altitudinea, integrala de-a
lungul razei are formulă închisă; un zgomot care se mișcă în timp face fâșii de ceață.

## Rezultatul așteptat

![Proiect 7 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: Mordorul văzut de sus (vulcanul cu lavă, turnul, munții) și hobbitul pe drum, lângă sat.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Relieful procedural.** `Height` în `relief.glsl` (fBm, dealuri, munții din jurul Mordorului cu o
   trecătoare, vulcanul) și normala din diferențe finite în `terrain.vert`; aceeași funcție în C++ (`Relief`),
   astfel încât personajul și obiectele stau exact pe teren.
2. **Zonele.** Culoarea terenului în `terrain.frag` după zonă (Comitatul verde, ținuturile sălbatice, cenușa
   Mordorului), pantă și altitudine (stâncă pe pante și pe vârfuri), cu detalii din zgomot.
3. **Pădurea și satul.** Cel puțin 2000 de copaci instanțiați, de cel puțin două tipuri, în pâlcuri (după
   zgomot), nu pe drum și nu în sat; casele satului așezate pe teren, cu ușa spre drum.
4. **Personajul.** Hobbitul merge pe teren (W/S, A/D, Shift = alergare), cu accelerare lină și animația
   picioarelor și a brațelor; camera din spate nu intră în teren.
5. **Atmosfera și HUD-ul.** Mediul (soare, cer, ceață) se schimbă lin după zona în care e personajul; HUD cu
   zona curentă și distanța până la vulcan.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele personajului, copacilor, caselor și
turnului, și ale reliefului calculat în vertex shader (desenat și în harta de umbre); sunetele: păsările în
Comitat, vântul și vuietul vulcanului (3D) spre Mordor, pașii după mers.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Vulcanul cu lavă animată (râuri care „curg”, lacul din crater, emisie și lumini punctuale) și particule:
  fum, scântei, cenușă care cade în jurul camerei (*avansată*, transform feedback).
- Ceață volumetrică falsă ca post-procesare cu adâncimea scenei (*avansată*).
- Turnul cu ochiul care se rotește încet spre personaj și îl luminează cu o lumină spot.
- Color grading în FBO, diferit pe zone (saturație, nuanță, vignetă), cu tranziție lină.
- Mers automat pe drum (personajul urmează spline-ul) și o vedere de ansamblu.

**Nota 10:** relieful calculat într-un compute shader WebGPU (o hartă de înălțimi și normale scrisă într-o
textură de stocare, citită apoi de randare), sau tot terenul desenat în WebGPU (WGSL), pe lângă varianta WebGL2.

## Indicații

- Lumea are x între −1400 și 1400 m (vest → est) și z între −1000 și 1000 m. Satul e în jurul (−980, 40),
  Mordorul în jurul (850, 0) cu raza 480 m, vulcanul la (1000, −180), turnul la (1160, 230).
- Unghiul față de centrul Mordorului: `atan(dz, dx)`; trecătoarea e spre vest, unde `|unghi|` e aproape de π.
- În GLSL, `pow(x, y)` este nedefinit pentru x < 0: pentru pătrat scrieți `x * x`.
- O grilă de 240 × 170 de celule (~12 m) e suficientă; cu cât relieful e mai abrupt (vulcanul), cu atât
  diferența dintre funcția exactă (CPU) și triunghiurile grilei se vede mai mult: drumul nu trebuie să urce
  pe pante foarte abrupte.
- Membrele se rotesc în jurul articulației: `translate(șold) × rotate(unghi, X)` aplicat peste matricea
  personajului; mesh-ul piciorului are originea sus, la șold.
- La post-procesare, dezlegați texturile FBO-ului după ce le-ați citit, altfel cadrul următor scrie în
  ele în timp ce sunt legate („feedback loop”).

## Resurse

- [Inigo Quilez – fBm](https://iquilezles.org/articles/fbm/) și [Better fog](https://iquilezles.org/articles/fog/)
- [The Book of Shaders – Noise](https://thebookofshaders.com/11/)
- [GPU Gems 3, cap. 1 – Generating Complex Procedural Terrains Using the GPU](https://developer.nvidia.com/gpugems/gpugems3/part-i-geometry/chapter-1-generating-complex-procedural-terrains-using-gpu)
- [Learn OpenGL – Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
