# Proiect 26 – Generator de planete

**Scop:** o aplicație care generează din cod planete explorabile. Fiecare planetă pornește de la un număr
(seed-ul): același seed dă mereu aceeași planetă, un seed diferit dă alta. Planeta are continente și oceane,
munți, văi și câmpii, biomuri (pădure, câmpie, ocean, deșert, junglă, tundră) și vegetație. Din orbită o
rotiți și o priviți de aproape; apoi aterizați și mergeți pe ea, iar terenul din jurul vostru se încarcă
dinamic, tot mai detaliat pe măsură ce vă apropiați.

**Laboratoare pe care se sprijină:** lab04 (indici), lab07 (instancing), lab08 (cameră), lab09 (iluminare),
lab10 (UBO), lab12 (FBO, post-procesare), lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` desenează o planetă simplă: o sferă obținută dintr-un cub (6 fețe, fiecare
cu 4 × 4 bucăți de 16 × 16 celule), cu continentele dintr-un zgomot fBm, colorată doar după înălțime, cu oceanul
ca o sferă transparentă și stelele în fundal. Planeta se rotește cu mouse-ul (click + mouse, sau WASD), rotița
apropie camera, N trece la seed-ul următor. Sunt gata:

- `Noise3`: zgomotul Perlin 3D cu permutarea amestecată după seed, `Fbm` (sumă de octave) și `Ridged`
  (creste ascuțite);
- `CubeToSphere(face, u, v)`: punctul (u, v) ∈ [−1, 1]² al unei fețe a cubului, dus pe sferă cu celule aproape
  egale;
- `BuildChunk`: grila unei bucăți (fața, nivelul, poziția în quadtree), cu înălțimea și culoarea din
  `Planet::Sample`.

Raza planetei e de 2 km (nivelul mării), iar munții au cel mult câteva sute de metri. Modelele și texturile din
`assets/` sunt generate de `make_assets.py` (modele proprii, simple): `brad.obj`, `foios.obj`, `palmier.obj`,
`cactus.obj`, `tufis.obj`, `piatra.obj` (originea la bază; culoarea frunzelor vine din culoarea instanței),
atlasul `vegetatie.png`, `detaliu.png` (zgomot gri care se repetă, pentru detaliul terenului) și `roca.png`.
Sunetele din `assets/sunete/` (spațiul, vântul, valurile, păsările, pașii, aterizarea, click-ul) sunt generate
de `python tools/sound_kit.py p26_planete`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p26_planete`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p26_planete` și `emrun build/web/bin/p26_planete.html`.
3. Lucrați în `proiecte/p26_planete/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Sfera din cub.** O sferă UV (meridiane și paralele) are celulele înghesuite la poli. Dacă împărțim fețele unui
cub într-o grilă și ducem fiecare punct pe sferă, celulele sunt aproape egale peste tot, iar fiecare față e o
grilă pătrată, ușor de împărțit în bucăți (și de împărțit mai departe, pentru detaliu).

**Zgomotul și determinismul.** Zgomotul Perlin dă valori netede, pseudo-aleatoare, pentru orice punct 3D; o
permutare amestecată după seed schimbă tot zgomotul. Suma de octave (fBm: frecvența se dublează, amplitudinea se
înjumătățește) dă relief natural; varianta „ridged” (1 − |zgomot|, la pătrat) dă creste ascuțite de munți.
Evaluăm zgomotul în direcția punctului de pe sferă (nu în coordonate de textură), deci nu există cusături. Dacă
toate valorile aleatoare vin din seed (`std::mt19937(seed)`, niciodată din timp), planeta e aceeași la fiecare
generare.

**Biomurile.** Temperatura scade cu latitudinea și cu altitudinea; umiditatea vine dintr-un alt zgomot.
Combinațiile lor dau biomurile: sub nivelul mării ocean, rece = tundră, cald și uscat = deșert, cald și umed =
junglă, temperat și uscat = câmpie, temperat și umed = pădure.

**Nivelul de detaliu (LOD) cu quadtree.** Fiecare față a cubului e rădăcina unui quadtree: o bucată se împarte în
4 bucăți de două ori mai mici când camera e aproape (de exemplu, distanța < 2 × mărimea bucății). Așa, lângă
cameră celulele au câțiva zeci de centimetri, iar departe câteva sute de metri, cu același număr de triunghiuri
pe bucată. Bucățile noi se generează la cerere (încărcarea dinamică), câteva pe cadru, iar până sunt gata se
desenează părintele. Între bucăți de niveluri diferite apar crăpături; o „fustă” (o margine coborâtă spre centru)
le ascunde.

**Memoria.** Bucățile se păstrează într-un cache: când e plin, cele nefolosite de cel mai mult timp (LRU) se
șterg. Toate bucățile au aceeași topologie, deci mesh-urile se pot refolosi dintr-un *pool*: se schimbă doar
vârfurile (`Mesh::UpdateVertices`), fără să mai creăm și să ștergem buffere pe GPU.

**Mersul pe o sferă.** „Sus” e direcția de la centrul planetei la jucător, diferită în fiecare punct. Cel mai
simplu: rotim toată lumea (un quaternion aplicat matricei de vedere) astfel încât verticala locului să fie +Y;
camera rămâne una obișnuită, cu yaw și pitch. După fiecare pas, rotația se corectează cu rotația minimă care
aduce noua verticală la +Y.

## Rezultatul așteptat

![Proiect 26 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: planeta din seed-ul 2026 privită din orbită (calota de gheață, munții cu zăpadă,
câmpiile și oceanul) și, în colț, coasta văzută de la 300 m (plaja, pădurea și câmpia cu vegetația lor).*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Generarea din seed.** Relieful are continente și oceane, munți, văi, dealuri și zone plane; parametrii
   planetei (cât ocean, cât de înalți sunt munții, cât de caldă e) depind de seed, iar generarea e
   deterministă (același seed = aceeași planetă). Butonul „Planetă nouă” generează alt seed.
2. **Biomurile.** Cel puțin pădure, câmpie, ocean, deșert, junglă și tundră, din temperatură și umiditate, cu
   culori diferite și tranziții naturale.
3. **Explorarea.** Din orbită planeta se rotește și se apropie; L aterizează (animat) în centrul imaginii; pe
   sol se merge cu WASD (gravitația spre centru, camera cu verticala locului, săritură); L decolează înapoi.
4. **Nivelul de detaliu și încărcarea dinamică.** Quadtree pe fețele cubului, bucăți generate la cerere (cele mai
   apropiate întâi, câteva pe cadru), cache cu ieșire LRU și pool de mesh-uri, fără crăpături între niveluri;
   vegetația instanțiată doar lângă cameră. Generarea unei planete durează cel mult 10 s, iar aplicația
   rulează la 60 FPS.
5. **Panoul.** Butonul de generare, seed-ul (și generarea dintr-un seed scris), informațiile planetei (nume,
   cel mai înalt vârf, procentul fiecărui biom), timpul de generare, numărul de bucăți (desenate, în cache).

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele munților (văzute din orbită, la
terminator) și ale vegetației (la sol); la sol cerul cu nori și soarele (după ora locului), din spațiu stelele;
sunetele: liniștea spațiului, vântul (la coborâre și pe sol), valurile lângă ocean, păsările în pădure și junglă,
pașii, suieratul aterizării.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Vegetație instanțiată cu pooling (tipuri după biom: brazi, foioase, palmieri, cactuși, tufișuri, pietre),
  deterministă pentru fiecare bucată de teren.
- Atmosfera: halo-ul văzut din spațiu și apa animată (valuri în normală, Fresnel, luciul soarelui) (*avansată*).
- Un shader propriu pentru teren: detaliul și roca proiectate pe trei axe (triplanar), roca pe pante, zăpada pe
  vârfuri; culorile nivelurilor de detaliu pentru depanare.
- Sistem solar: mai multe planete (fiecare cu seed-ul ei) pe orbite în jurul unui soare, cu zborul între ele
  (*avansată*).
- Generarea bucăților într-un Web Worker (fără sacadări), sau ciclul zi-noapte (planeta se rotește).

**Nota 10:** generarea bucăților de teren (zgomotul) într-un compute shader WebGPU, sau desenarea planetei în
WebGPU, pe lângă varianta WebGL2.

## Indicații

- Cheia unei bucăți: (fața, nivelul, x, y) împachetate într-un `std::uint64_t`, pentru `unordered_map`.
- Parcurgerea quadtree-ului la fiecare cadru: dacă bucata trebuie împărțită și toți cei 4 fii sunt în cache,
  coborâți în ei; altfel cereți fiii lipsă și desenați bucata. Așa nu apar găuri cât timp se generează fiii.
- Normalele: calculați grila cu un rând de vârfuri în plus pe fiecare margine, ca normalele de la marginea
  bucății să fie la fel cu ale vecinei (altfel se văd cusături de lumină).
- Bucățile de pe partea cealaltă a planetei nu se văd: unghiul dintre direcția camerei și a bucății trebuie să fie
  mai mic decât unghiul orizontului (`acos(R / distanța)`, plus cel al munților).
- Pentru planurile de tăiere: din orbită `near` poate fi de sute de metri, la sol 0,25 m (precizia adâncimii).
- Cerul (`Sky`) are „sus” = +Y: la sol desenați-l în cadrul local (fără rotația lumii), cu direcția soarelui
  rotită la fel.

## Resurse

- [Sebastian Lague – Procedural Planets](https://github.com/SebLague/Procedural-Planets) (doar ideile: e în Unity)
- [Red Blob Games – Making maps with noise](https://www.redblobgames.com/maps/terrain-from-noise/)
- [Catlike Coding – Cube Sphere](https://catlikecoding.com/unity/tutorials/cube-sphere/) (trecerea cub → sferă cu celule egale)
- [Learn OpenGL – Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
