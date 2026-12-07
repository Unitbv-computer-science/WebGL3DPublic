# Proiect 25 – Simulator de trafic

**Scop:** un oraș cu o rețea de drumuri prin care circulă vehicule autonome. Fiecare vehicul apare la o
poartă a orașului, își alege o destinație, își calculează ruta pe graful drumurilor și ajunge acolo
respectând regulile de circulație: păstrează banda, oprește la roșu, pleacă la verde, acordă prioritate
de dreapta, frânează la timp și păstrează distanța față de vehiculul din față. Accentul cade pe
corectitudinea și realismul simulării. Simularea se poate porni, opri, reseta și accelera, iar un panou
arată statisticile în timp real.

**Laboratoare pe care se sprijină:** lab07 (instancing, culori pe instanță), lab08 (cameră), lab09 (OBJ,
iluminare), lab10 (UBO, lumini punctuale și spot), lab12 (FBO, picking, post-procesare), lab14 (WebGPU,
pentru nota 10).

**Cod de bază:** `starter/main.cpp` conține rețeaua de drumuri gata construită și orașul desenat:

- **12 drumuri** (8 drepte și 4 curbe) și **5 intersecții**: Centru, Nord și Sud cu semafoare, Vest și Est
  fără semafor (prioritate de dreapta). Pe margini sunt **4 porți** (Vest, Est, Nord, Sud), pe unde intră și
  ies vehiculele. De la o poartă la alta sunt mai multe rute (de exemplu de la Vest la Est: prin centru, pe
  inelul de nord sau pe cel de sud).
- **Graful:** nodurile (`nodes`), benzile (`lanes`, câte una pe sens, la 1,9 m în dreapta axului, tăiate la
  liniile de oprire), conexiunile prin intersecții (`connectors`, curbe Bezier de pe o bandă pe alta, cu
  tipul virajului și viteza maximă) și matricea conflictelor (`Conflict(c1, c2)`: două conexiuni din
  aceeași intersecție care se intersectează sau intră pe aceeași bandă).
- **Vehiculele** apar la porți, primesc o destinație și o rută (deocamdată la întâmplare), merg cu viteză
  constantă și dispar la destinație. Ruta e o listă de „piese”: bandă, conexiune, bandă... (`route`,
  `idx`, `s` = poziția pe piesa curentă). Deocamdată trec unele prin altele și pe roșu.
- **Semafoarele** își schimbă fazele (verde 10 s, galben 3 s, roșu peste tot 1,5 s; câte o intrare pe rând)
  și se văd becurile aprinse.
- **Orașul:** drumurile, trotuarele, intersecțiile cu treceri de pietoni, clădirile (un singur mesh, cu
  textura fațadei repetată pe etaje), copacii, felinarele și semafoarele (instanțiate), cerul.
- Tasta G arată graful (benzile cu albastru, conexiunile cu portocaliu); F urmărește un vehicul, C schimbă
  camera (din spate, din mașină, liberă).

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (modele proprii, simple):
`masina.obj`, `duba.obj` (fața spre −Z; culoarea caroseriei vine din culoarea instanței), `semafor.obj`
(becurile se desenează separat, la (0,3; 4,95 / 4,55 / 4,15; 2,9)), `felinar.obj`, `copac.obj`, atlasul
`vehicule.png`, `asfalt.png` (o bandă de 7,6 m pe 8 m), `intersectie.png` (22 m, cu trecerile de pietoni),
`iarba.png`, `fatada.png` (o travee de 3 m pe un etaj de 3 m). Sunetele din `assets/sunete/` (zumzetul
orașului, motorul, claxonul, semnalul semaforului, păsările, click-ul) sunt generate de
`python tools/sound_kit.py p25_trafic`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p25_trafic`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p25_trafic` și `emrun build/web/bin/p25_trafic.html`.
3. Lucrați în `proiecte/p25_trafic/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Graful drumurilor.** Nodurile sunt intersecțiile și porțile, iar muchiile sunt benzile (orientate: o bandă
duce de la un nod la altul). Prin fiecare intersecție, o *conexiune* leagă capătul unei benzi care intră de
începutul unei benzi care iese. Un vehicul parcurge o listă de piese (bandă, conexiune, bandă...) și ține
minte doar piesa curentă și distanța parcursă pe ea.

**Planificarea rutei.** *BFS* găsește ruta cu cele mai puține intersecții (fără costuri). *Dijkstra* găsește
ruta de cost minim, scoțând mereu din coadă nodul cu costul cel mai mic. *A\** adaugă la cost o estimare a
restului drumului (euristica): distanța în linie dreapta până la destinație, împărțită la viteza maximă. Cât
timp euristica nu supraestimează (este *admisibilă*), A\* găsește aceeași rută ca Dijkstra, dar explorează mai
puține noduri. Costul unei benzi poate fi lungimea, timpul de parcurgere sau timpul ajustat după aglomerație.

**Modelul IDM (Intelligent Driver Model).** Accelerația unui vehicul cu viteza v, care urmează un vehicul cu
viteza v₁ aflat la distanța liberă s:

a = a_max · [1 − (v / v₀)⁴ − (s\* / s)²], unde s\* = s₀ + v·T + v·(v − v₁) / (2·√(a_max · b))

v₀ este viteza dorită, s₀ distanța minimă când stau pe loc, T timpul de urmărire (distanța regulamentară
crește cu viteza), iar b frânarea confortabilă. Pe drum liber primul termen duce la v₀; în spatele unui vehicul
sau al unei linii de oprire (un „obstacol” cu viteza 0), al doilea termen frânează lin. Modelul nu produce
coliziuni dacă pasul de timp e mic (cel mult 50 ms).

**Intersecțiile.** La semafor, o bandă intră doar pe verde. Fără semafor, un vehicul cedează trecerea celor
care vin din dreapta pe o traiectorie care o intersectează pe a lui. Ca două vehicule să nu fie niciodată în
același timp pe traiectorii care se intersectează, cel care intră *rezervă* conexiunea; ceilalți așteaptă cât
timp e rezervată o conexiune în conflict cu a lor. Un vehicul nu intră nici dacă pe banda de ieșire nu e loc
pentru el (altfel ar rămâne în intersecție și ar bloca-o).

## Rezultatul așteptat

![Proiect 25 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: ora de vârf de dimineață, cu harta de căldură a aglomerației (cozile la semafoare
sunt cu roșu) și panoul de statistici.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Planificarea rutei.** Ruta de la poarta de plecare la destinație se calculează cu A\*, Dijkstra sau BFS
   (la alegere din interfață), cu costul benzilor = timpul de parcurgere. Afișați câte noduri a explorat
   algoritmul.
2. **Urmărirea și frâna.** Fiecare vehicul își găsește vehiculul din față de-a lungul rutei (și pe piesele
   următoare) și accelerează sau frânează după IDM: păstrează distanța regulamentară, nu intră în cel din
   față, încetinește înainte de viraje. Stopurile se aprind la frânare.
3. **Semafoarele.** Vehiculele opresc la linia de oprire pe roșu, pleacă pe verde, iar pe galben opresc doar
   dacă mai pot frâna.
4. **Intersecțiile.** Prioritatea de dreapta în intersecțiile fără semafor; rezervarea intersecției (nu intră
   doi pe traiectorii în conflict); nu se intră în intersecție fără loc pe banda de ieșire.
5. **Controlul simulării și statisticile.** Start, pauză, reset, slider pentru viteza simulării, numărul de
   vehicule; panoul de statistici: numărul de vehicule, cursele terminate, timpul mediu pe cursă, așteptarea
   medie în intersecții, viteza medie. Pentru 20 de vehicule, simularea rulează la cel puțin 60 FPS.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele clădirilor, copacilor, semafoarelor,
felinarelor și vehiculelor; sunetele: zumzetul orașului, motoarele vehiculelor apropiate (3D, după viteză),
claxoanele celor care așteaptă mult, semnalul semaforului la schimbarea fazei, păsările ziua.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Orele de vârf: ceasul simulării merge, iar numărul de vehicule crește dimineața și seara; rutele ocolesc
  aglomerația (costul benzii crește cu numărul de vehicule de pe ea).
- Noaptea cu faruri: spot-urile celor mai apropiate vehicule în UBO, felinarele ca lumini punctuale (*avansată*).
- Camera din mașină: click pe un vehicul (picking), urmărirea lui din spate sau de pe locul șoferului, cu ruta
  desenată pe drum și panoul vehiculului (viteză, stare, rută).
- Harta de căldură a aglomerației, randată într-o textură (FBO) și desenată peste oraș (*avansată*).
- Pietoni la trecerile de pietoni (cu semafor pentru pietoni, iar vehiculele care virează le cedează trecerea);
  semafoare adaptive (verde doar pentru intrările cu vehicule în așteptare).

**Nota 10:** simularea (IDM și deciziile din intersecții) într-un compute shader WebGPU, pentru sute de
vehicule, sau desenarea orașului și a vehiculelor (instanțiate) în WebGPU, pe lângă varianta WebGL2.

## Indicații

- Lucrați în pași ficși (cel mult 50 ms simulați): viteza simulării înseamnă mai mulți pași pe cadru, nu un pas
  mai mare. Calculați întâi accelerațiile tuturor vehiculelor, apoi mutați-le pe toate.
- `occupants[piesă]` (calculat la fiecare pas) vă dă vehiculele de pe fiecare piesă: pentru vehiculul din față
  parcurgeți piesele rutei de la `idx` înainte, adunând lungimile, până la ~150 m.
- Linia de oprire este capătul benzii: dacă vehiculul nu are voie să intre pe conexiunea următoare, tratați-o
  ca pe un vehicul oprit aflat acolo.
- „Din dreapta”: pentru direcția mea d, dreapta este (−d.z, d.x); un vehicul vine din dreapta dacă direcția lui
  este aproape opusă dreptei mele (produs scalar > 0,7).
- Dacă patru vehicule ajung deodată în cele patru intrări ale unei intersecții fără semafor, fiecare îl așteaptă
  pe cel din dreapta: lăsați să treacă vehiculul care așteaptă de cel mai mult timp.
- Pentru culoarea vehiculelor pe instanță, desenați cu `Material{.vertexColor = true}`.

## Resurse

- [Red Blob Games – Introduction to A\*](https://www.redblobgames.com/pathfinding/a-star/introduction.html)
- [Intelligent driver model (Wikipedia)](https://en.wikipedia.org/wiki/Intelligent_driver_model) și
  [traffic-simulation.de](https://traffic-simulation.de/) (simulatorul autorilor modelului)
- [Learn OpenGL – Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing) și [Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
