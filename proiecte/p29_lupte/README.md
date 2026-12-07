# Proiect 29 – Recrearea luptelor istorice

**Scop:** simularea unei bătălii istorice (Hastings 1066, Rovine 1395, Waterloo 1815). Utilizatorul
configurează terenul, armatele și condițiile de luptă, apoi regimentele se bat singure, după o tactică
prestabilită și un AI de luptă, cu plauzibilitate istorică (fără pretenția de acuratețe perfectă). Statisticile
arată în timp real pierderile, răniții și teritoriul controlat.

**Laboratoare pe care se sprijină:** lab07 (instancing, culori pe instanță), lab08 (cameră), lab09 (OBJ,
iluminare), lab10 (UBO), lab11 (transform feedback, pentru săgețile pe GPU), lab12 (FBO, post-procesare), lab13–14
(WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` conține câmpul de luptă și armatele desfășurate, fără luptă:

- **Scenariile** (`MakeScenario`): numele armatelor și ale comandanților, culorile, câte regimente de fiecare
  tip (infanterie, cavalerie, arcași; la Waterloo puscași), soldații pe regiment, formația (linie, coloană,
  pană), tactica (atac sau apărare), morala, vremea și înălțimea dealului. `TypeStats` (`kStats[era][tip]`) are
  viteza la pas și în alergare, atacul, apărarea, ritmul loviturilor, bătaia, timpul de reîncărcare, precizia și
  distanța dintre soldați în formație.
- **Terenul** (`BuildTerrain`, 600 × 600 m): dealul Senlac la Hastings, valea cu mlaștină (`Marsh`) și pădurea
  (`Forest`) pe panta de nord la Rovine, cele două creste joase de la Waterloo; copacii sunt instanțiați.
- **Armatele** (`DeployArmies`): regimentele (`Regiment`: armata, tipul, soldații, ancora și direcția formației,
  starea, ținta, morala) și soldații (`Soldier`: poziția, orientarea, viu / rănit / mort, animațiile).
  `SlotPosition(r, k)` dă locul soldatului k în formație. Grila spațială (`BuildHash`, `ForNear`) găsește
  vecinii unui soldat fără să parcurgă toți soldații.
- **Simularea** rulează în pași ficși (`kStep` = 50 ms): `ThinkRegiments` (de două ori pe secundă),
  `MoveAnchors` (formația înaintează unită), `UpdateSoldiers`, `UpdateRanged`, `CheckEnd`. Deocamdată
  regimentele merg unele spre altele și atât.
- **Desenarea**: fiecare model (soldat, călăreț, arcaș, puscaș, stindard) are două părți, „armata” (ia culoarea
  armatei din instanță) și „restul” (piele, metal, lemn, calul); morții și răniții cad. Cerul cu nori și soare,
  ceața și ploaia schimbă lumina.
- Camera: liberă (WASD + click dreapta), Tab alege regimentul, C urmărește regimentul, O vederea de ansamblu.

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (modele proprii, low-poly): `soldat`,
`calaret`, `arcas`, `puscas`, `steag` (fiecare `_armata.obj` + `_rest.obj`), `sageata.obj`, `copac.obj`,
atlasul `lupta.png` și `iarba.png`. Sunetele din `assets/sunete/` (zgomotul luptei, săbiile, salvele de săgeți și
de muschete, cornul, galopul, vântul, ploaia, click-ul) sunt generate de `python tools/sound_kit.py p29_lupte`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p29_lupte`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p29_lupte` și `emrun build/web/bin/p29_lupte.html`.
3. Lucrați în `proiecte/p29_lupte/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Două niveluri de AI.** Regimentul decide *ce* face (o mașină de stări: pe poziție, înaintează, șarjă, trage,
corp la corp, blocat, fuge), rar (de două ori pe secundă), pe baza distanței până la inamic, a tipului de unitate,
a tacticii și a moralei. Soldatul decide *cum* (în fiecare pas): își ține locul în formație, iar în luptă își
caută cel mai apropiat adversar și lovește. Așa, sute de soldați costă puțin, iar comportamentul rămâne lizibil.

**Grila spațială.** Pentru „cel mai apropiat adversar” nu parcurgem toți soldații (O(n²)): împărțim câmpul în
celule de 4 m și ținem în fiecare celulă lista soldaților (`hashHead` / `hashNext`, refăcută la fiecare pas);
căutăm doar în celulele din jur.

**Factorii de luptă.** O lovitură reușește cu o probabilitate care pornește de la raportul atac / apărare și e
modificată de morală, de șarjă (prima ciocnire a cavaleriei), de pantă (de sus se lovește mai ușor), de pădure,
de formație (zidul de scuturi) și de starea țintei (cine fuge e lovit din spate). Tragerea depinde de bătaia
armei, de precizie, de vreme și de ce oprește proiectilul (scuturi, copaci).

**Traiectoria balistică.** O săgeată lansată cu viteza v sub unghiul a atinge, pe teren plat, distanța
d = v² sin 2a / g. Când ținta e cu y mai sus, unghiul traiectoriei joase este
tan a = (v² − √(v⁴ − g(g d² + 2 y v²))) / (g d); dacă radicalul e negativ, ținta e în afara bătăii.

**Morala.** Pierderile rapide, vecinii care fug și vremea scad morala; repausul o reface încet. Sub un prag,
regimentul fuge, iar cei care fug sunt ușor de lovit, așa că o rupere a frontului se poate propaga, ca în
bătăliile reale. Teritoriul controlat se calculează din *influența* regimentelor (scade cu distanța).

## Rezultatul așteptat

![Proiect 29 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: Hastings, în plină luptă, cu minimapa teritoriului și panoul de statistici.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Editorul câmpului de luptă și parametrii.** Înainte de start: mutarea regimentelor (click + tragere) și
   rotirea lor, obiectivul; vremea, înălțimea dealului (avantajul de teren), compoziția fiecărei armate
   (infanterie, cavalerie, arcași), mărimea regimentelor, formația, tactica și morala.
2. **AI-ul unităților.** Regimentele înaintează spre inamic, atacă (corp la corp sau de la distanță) când sunt
   destul de aproape, se opresc când sunt blocate, iar morala scăzută le face să fugă.
3. **Simularea luptei.** Lupta corp la corp soldat cu soldat (răniți și morți); arcașii trag săgeți balistice
   (sau puscașii salve), cu bătaia și reîncărcarea lor; minimum 100 de unități fără probleme de performanță.
4. **Factorii de luptă.** Atacul, apărarea, bătaia, precizia și modificatorii de teren (pantă, pădure,
   mlaștină) și de vreme influențează rezultatul.
5. **Interfața și statisticile.** Start, pauză, reset, slider pentru viteza simulării; în timp real: soldații
   rămași din fiecare tip de unitate, răniții, timpul scurs, suprafața controlată de fiecare armată; sfârșitul
   luptei și învingătorul.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele soldaților, cailor, stindardelor și
copacilor, de la soare; sunetele: zgomotul luptei și săbiile (după câți se luptă), galopul (3D), salvele, cornul,
vântul și ploaia.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Harta teritoriului controlat randată într-o textură și afișată ca minimapă (*avansată*).
- Praful cavaleriei, fumul muschetelor și ploaia cu particule.
- Săgețile simulate și desenate pe GPU (transform feedback sau compute shader) (*avansată*).
- Reluarea bătăliei (înregistrarea stărilor la intervale fixe și derularea înapoi / înainte).
- Tactici suplimentare: retragerea simulată (Hastings), rezervele care intră târziu (Waterloo), ambuscada din
  pădure (Rovine).

**Nota 10:** desenarea soldaților (instanțiați) și a terenului în WebGPU, sau simularea soldaților (căutarea
adversarului pe grilă, mișcarea) într-un compute shader, pe lângă varianta WebGL2.

## Indicații

- Lucrați în pași ficși (`kStep` = 50 ms): viteza simulării înseamnă mai mulți pași pe cadru, nu un pas mai mare.
- Raza de lovire trebuie să fie mai mare decât distanța de separare dintre soldați (mai ales față de cai), altfel
  pedestrașii nu ajung niciodată la călăreți.
- Țineți ancora regimentului aproape de soldați (de exemplu la cel mult 12 m), ca formația să nu se rupă pe pantă
  sau prin mlaștină.
- Pe deal, o săgeată ochită ca pe teren plat cade în pantă: țineți cont de diferența de înălțime.
- Testați cu armate mici (2–3 regimente) și cu viteza ×4, apoi echilibrați parametrii.
- Pentru culorile pe instanță, desenați cu `Material{.vertexColor = true}`.

## Resurse

- [Red Blob Games – Spatial hashing](https://www.redblobgames.com/x/1730-spatial-hash/)
- [Wikipedia – Projectile motion (Angle θ required to hit coordinate (x, y))](https://en.wikipedia.org/wiki/Projectile_motion)
- [Battle of Hastings](https://en.wikipedia.org/wiki/Battle_of_Hastings), [Battle of Rovine](https://en.wikipedia.org/wiki/Battle_of_Rovine), [Battle of Waterloo](https://en.wikipedia.org/wiki/Battle_of_Waterloo)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
