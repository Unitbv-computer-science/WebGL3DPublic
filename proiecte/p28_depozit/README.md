# Proiect 28 – Depozit inteligent

**Scop:** simularea unui depozit automat. Roboții autonomi transportă cutii între rafturi și stațiile de
primire și de expediere, fără să se ciocnească, iar sarcinile li se alocă cât mai eficient. Utilizatorul
configurează planul depozitului, gestionează inventarul, generează comenzi, urmărește activitatea roboților și
analizează performanța din statistici.

**Laboratoare pe care se sprijină:** lab07 (instancing, culori pe instanță), lab08 (cameră), lab09 (OBJ,
iluminare), lab10 (UBO, lumini punctuale), lab12 (FBO, post-procesare), lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` conține depozitul construit și o simulare care merge, dar fără reguli:

- **Planul** e o grilă de 36 × 26 celule de 1,5 m (`grid`: podea, raft, perete, primire, expediere,
  încărcare): **260 de rafturi** cu câte 3 niveluri (perechi de rânduri spate în spate, cu pasaje de 2 celule
  între ele și două pasaje transversale), **2 stații de primire** (sud, cu benzi care aduc cutiile), **2 stații
  de expediere** (nord), **4 stații de încărcare** (vest) și locurile de parcare ale roboților (est).
  `Walkable(c)`, `Neighbors(c)`, `AccessCell(raft)` (celula din pasaj de unde se ajunge la raft), `CellCenter(c)`.
- **Inventarul** (`products`): ~200 de produse, fiecare cu id, nume, cantitate și locație (raft, nivel); cutia se
  vede pe raft. `FreeSlot` găsește locul liber cel mai apropiat de o celulă.
- **Comenzile** (`orders`) se generează automat (8 pe minut): *primire* (o cutie nouă sosește pe bandă și trebuie
  dusă pe un raft) și *expediere* (cutia unui produs se duce la stația de expediere; operatorul ia bucățile, iar
  cutia se întoarce pe raft sau pleacă pe bandă dacă s-a golit). `PlanOrder` transformă o comandă în pașii
  robotului (`Goto`, `LoadRack`, `LoadConveyor`, `UnloadRack`, `UnloadConveyor`, `Pick`, `Complete`).
- **10 roboți** (instanțiați, cu furca pe catarg și becul de stare). Primesc comenzile (cea mai veche, la primul
  robot liber) și execută pașii, dar merg pe un drum în „L” prin rafturi și unii prin alții, iar cutiile sar
  direct pe furcă.
- Camera: liberă (WASD + click dreapta), click pe un robot și C (din spatele lui / din robot), O (ansamblul).

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (modele proprii, simple): `robot.obj`
(AGV de 1 × 1 m, fața spre −Z, catargul în spate; carcasa ia culoarea instanței), `furca.obj` (urcă pe catarg),
`raft.obj` (1,4 × 1,4 m, polițe la 0,1 / 1,15 / 2,2 m), `cutie.obj` (0,8 m), `banda.obj`, `incarcator.obj`,
atlasul `depozit.png`, `beton.png` și `perete.png`. Sunetele din `assets/sunete/` (hala, motorul, liftul, banda,
bip-ul, click-ul) sunt generate de `python tools/sound_kit.py p28_depozit`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p28_depozit`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p28_depozit` și `emrun build/web/bin/p28_depozit.html`.
3. Lucrați în `proiecte/p28_depozit/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Depozitul ca graf.** Fiecare celulă de podea e un nod, legat de cele 4 celule vecine pe care se poate merge.
*BFS* găsește drumul cu cele mai puține celule, *Dijkstra* drumul de cost minim (când costurile diferă, de
exemplu un viraj costă mai mult), iar *A\** face același lucru ca Dijkstra, dar explorează mai puține noduri
datorită euristicii (distanța Manhattan până la țintă, care nu supraestimează pe o grilă cu 4 vecini).

**Evitarea coliziunilor prin rezervare.** Fiecare celulă are un „proprietar”. Un robot intră în celula următoare
doar după ce a rezervat-o; cât timp trece dintr-o celulă în alta le ține pe amândouă. Dacă celula e a altcuiva,
robotul așteaptă. Așteptarea simplă poate duce la blocaje (doi roboți față în față, fiecare așteptându-l pe
celălalt), așa că după un timp robotul *replanifică* tratând roboții din jur ca obstacole, iar un robot liber
care stă în drum se dă la o parte. Variante mai avansate: rezervarea în spațiu și timp (*cooperative A\**),
reguli de trafic (pasaje cu sens unic).

**Alocarea sarcinilor.** Când o comandă așteaptă și mai mulți roboți sunt liberi, alegerea robotului schimbă
performanța: *cel mai apropiat* reduce drumul gol, *primul liber* e cel mai simplu, *coada de priorități*
servește întâi comenzile urgente, iar *cea mai scurtă estimare* compară toate perechile robot – comandă după
timpul estimat de terminare (o variantă lacomă a problemei de atribuire).

## Rezultatul așteptat

![Proiect 28 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: după trei minute simulate, cu harta traseelor pe podea și ca minimapă și panoul de
statistici.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Navigarea.** Roboții merg doar pe pasaje, pe drumul găsit cu A\*, Dijkstra sau BFS (la alegere); afișați
   câte noduri explorează căutarea.
2. **Robotul autonom.** La raft și la bandă robotul se întoarce spre ele, ridică furca la nivelul cutiei și o
   ia sau o lasă; la expediere așteaptă operatorul, iar cutia se întoarce pe raft dacă mai are bucăți; la final
   robotul revine la parcare, gata pentru alte sarcini.
3. **Alocarea sarcinilor.** Cel puțin două strategii, la alegere: cel mai apropiat robot, primul robot liber,
   coada de priorități, cea mai scurtă estimare a timpului de terminare.
4. **Evitarea coliziunilor.** Roboții nu intră unii în alții (rezervare, așteptare, replanificare sau reguli de
   trafic) și nu rămân blocați.
5. **Interfața, inventarul și statisticile.** Start, pauză, reset, slider pentru viteza simulării; inventarul
   (tabel cu id, nume, cantitate și locație; adăugare, ștergere, comenzi de primire și de expediere); statisticile
   în timp real: roboții activi, comenzile terminate și cele în așteptare, timpul mediu de livrare, distanța
   parcursă de fiecare robot. Pentru 10 roboți, 200 de produse și comenzi continue, simularea rulează fluent.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele rafturilor, cutiilor, roboților și
benzilor (lumina prin luminatoare); sunetele: hala, motoarele roboților apropiați (3D), liftul, benzile, un bip la
fiecare comandă terminată.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Strategiile de alocare comparate în statistici (comenzi terminate, timp mediu pe strategie).
- Harta traseelor (de câte ori a trecut un robot prin fiecare celulă) randată într-o textură și afișată ca
  minimapă sau pe podea (*avansată*).
- Camera dintr-un robot (click pe robot) și drumul lui desenat pe podea.
- Bateriile: se descarcă, iar robotul merge singur la încărcat; editorul planului (click pune / scoate rafturi).
- Rezervarea în spațiu și timp (*cooperative A\**) în loc de așteptare și replanificare (*avansată*).

**Nota 10:** desenarea depozitului și a roboților (instanțiați) în WebGPU, sau căutarea drumurilor pentru toți
roboții într-un compute shader (de exemplu câmpuri de distanță BFS pe GPU), pe lângă varianta WebGL2.

## Indicații

- Lucrați în pași ficși (`kStep` = 50 ms): viteza simulării înseamnă mai mulți pași pe cadru, nu un pas mai mare.
- Pentru A\* cu `std::priority_queue`, puneți perechi (cost estimat, celulă) cu `std::greater` (cel mai mic
  primul) și ignorați celulele deja închise când le scoateți din coadă.
- La replanificare, celula-țintă nu se tratează ca obstacol, chiar dacă e ocupată (robotul va aștepta acolo).
- Produsele se pot șterge din vector (cutiile expediate): păstrați în comenzi și pe roboți id-ul produsului, nu
  indicele lui (`FindProduct(id)`).
- Pe banda de primire, cutiile stau la coadă: trimiteți un singur robot o dată, pentru prima cutie, altfel un
  robot sosit primul poate aștepta o cutie din spatele alteia, al cărei robot nu mai poate ajunge.
- Pentru culorile pe instanță (cutii, roboți), desenați cu `Material{.vertexColor = true}`.

## Resurse

- [Red Blob Games – Introduction to A\*](https://www.redblobgames.com/pathfinding/a-star/introduction.html)
- [David Silver – Cooperative Pathfinding (2005)](https://ojs.aaai.org/index.php/AIIDE/article/view/18726)
- [Learn OpenGL – Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
