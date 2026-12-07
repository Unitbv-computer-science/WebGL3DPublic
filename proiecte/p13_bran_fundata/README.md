# Proiect 13 – Drumul Bran – Fundata: relief SRTM și vreme

**Scop:** culoarul Rucăr – Bran, construit din date reale: relieful SRTM, imaginea satelitară Sentinel-2 și
drumul DN73 din OpenStreetMap (~35 km, cu serpentinele de la Podu Dâmboviței și trecerea pe la Fundata, la
peste 1 200 m). Pe drum circulă o mașină condusă de voi, de la Rucăr până la castelul Bran. Extinderile
schimbă anotimpurile direct în shader (zăpada după altitudine și pantă, frunzele fagilor), aduc ninsoarea,
ceața de vale și pădurea așezată după imaginea satelitară, altitudine și pantă.

**Laboratoare pe care se sprijină:** lab07 (instancing), lab08 (cameră), lab09 (OBJ, iluminare), lab10 (UBO,
lumini spot), lab11 (particule), lab12 (FBO, post-procesare), lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` încarcă relieful (`Heightfield::FromPng16`, 513 × 449 puncte la 39 m, pe
20 × 17,5 km) cu imaginea satelitară pe el, cerul, traseul DN73 (deocamdată stâlpi roșii la fiecare 50 m),
mașina la Rucăr și castelul (deocamdată lângă mașină). Camera are trei moduri (C): din spate, din cabină și
liberă.

Datele, în `assets/`:
- `traseu.txt`: punctele drumului, la ~10 m, de la Rucăr la Bran, ca `x z` în metri (x spre est, z spre sud,
  originea în centrul hărții);
- `localitati.txt`: localitățile de pe traseu (`nume|x|z`, UTF-8) și castelul (linia `#castel|x|z`);
  panourile gata scrise: `panou_<nume>.png` (fără diacritice, cu `_` în loc de spațiu);
- `castel.obj`, `masina.obj`, `roata.obj` (raza 0,33 m), `casa.obj`, `brad.obj`, `fag.obj`, cu texturile lor,
  și `asfalt.png` (7 m lățime, 12 m lungime). Mașina are fața spre −Z, roțile la ±1,3 m pe lungime și
  ±0,79 m pe lățime.

`make_assets.py` regenerează totul: leagă segmentele drumului din `date/dn73.geojson` (OpenStreetMap, prin
Overture Maps) și construiește modelele (simplificate: castelul are forma generală, nu e o reconstrucție).


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p13_bran_fundata`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p13_bran_fundata` și `emrun build/web/bin/p13_bran_fundata.html`.
3. Lucrați în `proiecte/p13_bran_fundata/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Drumul pe relief.** Punctele din OpenStreetMap au doar poziția în plan; înălțimea o luăm din relief. SRTM
are un punct la ~39 m, deci un drum care urmează exact terenul ar avea „trepte”. De aceea înălțimea se
netezește (media pe câteva zeci de metri, de două ori), apoi terenul se adaptează drumului: vârfurile din
apropiere se trag spre nivelul șoselei, cu o pondere care scade cu distanța. Banda de asfalt și taluzurile se
obțin extrudând un profil 2D (secțiunea transversală) de-a lungul spline-ului.

**Mașina pe teren.** Un model simplu („bicicleta”): viteza crește cu accelerația și scade cu frâna, aerul și
panta (componenta greutății pe direcția de mers, g·sin α); unghiul de direcție crește cu viteza și bracajul
(ω = v·tan δ / ampatament). Înălțimea și înclinarea se obțin din cele patru puncte de contact ale roților:
mijlocul lor dă poziția, iar diferențele față–spate și stânga–dreapta dau tangajul și ruliul.

**Reguli de altitudine și pantă.** Un shader de teren poate decide culoarea fiecărui pixel după
altitudinea lui (`vWorldPosition.y`) și pantă (componenta verticală a normalei): zăpada rămâne peste o
anumită altitudine și doar unde panta e mică (pe stâncile abrupte nu se ține); o margine neregulată
(zgomot) face linia zăpezii naturală. Aceeași idee pentru vegetație: brazii sus, fagii jos.

**Ceața de vale.** Densitatea ceții depinde de altitudine: mare în văi, aproape zero deasupra unui prag.
Cât de mult acoperă ceața un pixel depinde de cât merge raza prin ceață: în post-procesare reconstruim din
adâncime punctul din lume, adunăm densitatea de-a lungul razei (câțiva pași) și amestecăm culoarea pixelului
cu culoarea ceții după `1 − exp(−∑ densitate · pas)`.

## Rezultatul așteptat

![Proiect 13 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: castelul Bran pe stânca lui, satul și DN73 vara; în colț, toamna (fagii aramii) și
iarna (zăpadă pe teren, pe brazi și pe acoperișuri, fagii fără frunze).*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Șoseaua.** DN73 de la Rucăr la Bran ca spline, cu înălțimea netezită; banda de asfalt (7 m, cu marcaje)
   extrudată de-a lungul ei, fără să intre în teren sau să plutească vizibil; terenul săpat sub drum.
2. **Castelul și localitățile.** Castelul Bran pe stânca lui, la locul real; panourile localităților la
   intrarea în fiecare, lângă șosea, cu fața spre cei care vin.
3. **Mașina.** Condusă cu tastatura (accelerație, frână, mers înapoi, bracaj), urmărește înălțimea și
   înclinarea drumului sau a terenului; roțile se învârt după viteză, cele din față bracează.
4. **Coliziunea cu terenul.** Mașina nu trece prin teren, nu urcă pante prea mari în afara drumului și nu iese
   din hartă; camera (din spate sau liberă) nu intră în teren.
5. **HUD-ul.** Viteza, altitudinea, kilometrul pe DN73 și localitatea; comenzile și sursele datelor.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele mașinii, caselor, castelului, pădurii
și ale versanților; sunetele: motorul mașinii (turația după viteză și treaptă), vântul (după anotimp),
păsările și claxonul (H).

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Anotimpuri comutabile, calculate în shader: zăpada după altitudine și pantă, cu o margine neregulată,
  frunzele fagilor (verzi, aramii, căzute), pe teren și pe arbori (*avansată*).
- Ninsoare cu particule pe GPU, în jurul camerei.
- Ceața de vale după altitudine, în post-procesare, cu adâncimea scenei (*avansată*).
- Vegetația instanțiată după imaginea satelitară, pantă și altitudine (brazi sus, fagi jos), doar în jurul
  camerei.
- Noaptea: farurile mașinii (spoturi), castelul luminat, luminile satelor; pilot automat cu viteza după
  curbe.

**Nota 10:** terenul și pădurea desenate în WebGPU (cu anotimpurile în WGSL), pe lângă varianta WebGL2.

## Indicații

- Cel mai apropiat punct al drumului e folosit des (înălțimea sub roți, kilometrul, pilotul automat): păstrați
  puncte din 2 în 2 m într-o grilă de celule de 25 m și căutați doar în cele 9 celule din jur.
- Pe serpentine, două porțiuni de drum sunt la câteva zeci de metri una de alta, la înălțimi diferite: pentru
  săparea terenului fiecare vârf ia înălțimea celui mai apropiat punct de drum, nu media.
- Pentru taluzuri (marginile drumului care coboară spre teren), extrudați un profil care coboară câțiva metri
  sub șosea: acoperă diferențele dintre drum și relieful grosier.
- Panta pe care urcă mașina: (h(după) − h(înainte)) / distanță; peste ~0,6 (31°), în afara drumului, se oprește.
- Pentru acoperișuri cu zăpadă și arbori cu anotimpuri, un fragment shader propriu cu aceleași reguli ca
  terenul (puneți funcțiile comune într-un fișier inclus cu `#include`).

## Resurse

- [OpenStreetMap](https://www.openstreetmap.org/#map=12/45.46/25.28) și [Overture Maps](https://overturemaps.org)
- [SRTM pe AWS (Terrain Tiles)](https://registry.opendata.aws/terrain-tiles/) și [Sentinel-2 pe AWS](https://registry.opendata.aws/sentinel-2-l2a-cogs/)
- [Castelul Bran](https://www.bran-castle.com)
- [GPU Gems 2, cap. 16 – Accurate Atmospheric Scattering](https://developer.nvidia.com/gpugems/gpugems2/part-ii-shading-lighting-and-shadows/chapter-16-accurate-atmospheric-scattering)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)

Date: © OpenStreetMap contributors, via Overture Maps (ODbL); SRTM (NASA); Contains modified Copernicus
Sentinel data 2022.
