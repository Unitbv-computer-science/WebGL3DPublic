# Proiect 31 – Sistem meteo

**Scop:** un modul meteo care poate fi integrat în alte proiecte: opt condiții (cer senin, înnorat, ploaie,
ploaie torențială, furtună, ninsoare, ceață, vânt), cu tranziții treptate între ele, efecte vizuale (stropi,
fulgi, ceață, nori, fulgere, suprafețe ude), lumină și cer care urmează vremea, sunete, vânt care mișcă mediul,
fulgere generate procedural la momente aleatoare, un panou de control și o prognoză care conduce vremea pe
parcursul unei zile.

**Laboratoare pe care se sprijină:** lab05–06 (texturi), lab08 (cameră), lab09 (OBJ, iluminare), lab10 (UBO,
instanțiere), lab11 (cer), lab12 (FBO, post-procesare), lab13–14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` conține scena și structura sistemului meteo:

- **Valea**: teren procedural (400 × 400 m), satul cu șase case (acoperișurile sunt modele separate, ca să poată
  fi albite de zăpadă), gardul, felinarele, banca, moara de vânt pe deal (paletele se rotesc separat), aproape
  300 de copaci și brazi (instanțiați) și 3 500 de smocuri de iarbă (instanțiate). Camera liberă: WASD + click
  dreapta; H revine la vederea inițială.
- **`WeatherParams`**: norii, întunecarea, ploaia, zăpada, ceața, vântul (m/s), fulgerele pe minut; câte un set
  pentru fiecare condiție (`kPresets`) și `Mix` (amestecul a două seturi).
- **`WeatherSystem`** (independent de scenă: primește `dt`, dă parametrii curenți): ținta, progresul tranziției,
  durata, intensitatea, starea mediului (umezeala, bălțile, stratul de zăpadă), vântul (direcția, rafalele),
  temperatura. Deocamdată vremea se schimbă instantaneu.
- **Ziua**: ora (curge cu viteza aleasă), anotimpul, temperatura (`TemperatureAt`), cerul (`DayNight`) și
  prognoza pe 8 intervale de 3 ore (`Forecast`, deocamdată aceeași condiție toată ziua).
- **Fulgerele**: `Bolt` (segmente), `Strike` (alege locul, la 60–320 m de cameră, și programează tunetul după
  distanță), `BuildBoltMesh` (segmentele ca benzi orientate spre cameră); deocamdată fulgerul e o linie dreaptă.
- **Panoul „Vremea”**: pauză, reset, cele 8 condiții (și tastele 1–8), intensitatea, durata și progresul
  tranziției, ciclul automat, ora, viteza timpului, anotimpul, prognoza, parametrii curenți, „Fulger acum”.
- **Sunetul**: ploaia, ploaia torențială, vântul, ninsoarea, păsările (ziua, la senin), greierii (noaptea, la
  cald), moara (3D), tunetul și trăsnetul; volumele urmează deja parametrii curenți.

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (modele proprii, low-poly): casa și
acoperișul, moara și paletele, copacul, bradul, smocul de iarbă, gardul, felinarul, banca, stânca, atlasul
`meteo.png`, detaliul terenului `iarba.png` (gri: culoarea vine din vârfuri) și `balta.png`. Sunetele din
`assets/sunete/` sunt generate de `python tools/sound_kit.py p31_meteo`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p31_meteo`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p31_meteo` și `emrun build/web/bin/p31_meteo.html`.
3. Lucrați în `proiecte/p31_meteo/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Vremea ca parametri.** Fiecare condiție este un punct într-un spațiu de parametri (nori, ploaie, zăpadă,
ceață, vânt, fulgere, întunecare). Efectele nu citesc condiția, ci doar parametrii curenți; astfel tranziția este
simplă interpolare între două puncte, iar intensitatea este o scalare. Pornind tranziția din *starea curentă* (nu
din condiția anterioară), o schimbare în mijlocul altei tranziții nu produce salturi.

**Stare lentă.** Unele mărimi nu urmează vremea instantaneu, ci o integrează în timp: pământul se udă repede și
se usucă încet, bălțile cresc doar după ploaie lungă, zăpada se depune și se topește. Ele se actualizează cu
`dt` și dau realism tranzițiilor.

**Particule în jurul camerei.** Ploaia și ninsoarea nu acoperă tot terenul, ci o cutie care se mută odată cu
camera; un strop care iese dintr-o parte reapare în cealaltă. Cu linii (`GL_LINES`) întinse pe direcția vitezei
se obțin dâre convingătoare cu un cost mic.

**Fulgerul procedural.** Deplasarea punctului de mijloc: între nor și sol, mijlocul segmentului se mută aleator
perpendicular pe el, apoi cele două jumătăți se tratează la fel, cu deplasare tot mai mică. Ramificațiile pornesc
din mijloace. Momentele sunt aleatoare: într-un proces Poisson cu λ fulgere pe minut, intervalul până la următorul
este −ln(u) · 60 / λ. Lumina vine imediat, tunetul după distanță / 343 m/s.

**Vântul.** Un copac care se apleacă este o forfecare a matricei de model (x += k · y), deci baza rămâne pe loc
și vârful se mișcă cel mai mult. Cu o fază diferită pentru fiecare instanță (și una care depinde de poziție,
pentru iarbă) mișcarea arată ca rafale care trec peste câmp.

## Rezultatul așteptat

![Proiect 31 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: ploaia (dârele înclinate de vânt), cerul cenușiu, lumina redusă, panoul de control cu
prognoza zilei.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Condițiile și tranziția.** Cele opt condiții; trecerea de la una la alta este treptată (durata și progresul
   din panou), intensitatea scalează condiția curentă; starea mediului (umezeala, zăpada depusă) se schimbă lent.
2. **Efectele vizuale.** Stropi de ploaie, fulgi de zăpadă, particule de ceață și de nori, după parametrii
   curenți, cu cel puțin 60 FPS la intensitate maximă (pe un calculator obișnuit).
3. **Lumina și mediul.** Soare puternic la senin, lumină redusă și cer cenușiu la ploaie, ceața; suprafețele ude
   (mai închise, lucioase); zăpada depusă pe teren.
4. **Vântul și fulgerele.** Vântul mișcă cel puțin copacii sau iarba (și particulele); fulgerele sunt generate
   procedural, la momente aleatoare, cu lumină spontană și tunet întârziat.
5. **Panoul și ciclul automat.** Pauză, reset, intensitatea, tranziția; prognoza zilei (plauzibilă, după
   anotimp și oră) conduce vremea fără intervenția utilizatorului.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele caselor, copacilor și morii (mai slabe
sub nori); sunetele: ploaia, ploaia torențială, vântul (volumul și înălțimea după rafale), tunetul (3D, întârziat),
trăsnetul, ambianța de zăpadă, păsările, greierii, moara.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Bălți care cresc în ploaie și reflectă cerul.
- Zăpada care se depune pe obiecte (acoperișuri, copaci), nu doar pe teren.
- Curcubeul după ploaie, în partea opusă soarelui.
- Ceața volumetrică în post-procesare (din adâncime, mai densă jos, cu „raze” de soare) (*avansată*).
- Norii cerului care se mișcă după direcția și viteza vântului, cu umbre pe teren (*avansată*).
- Sistemul meteo într-o bibliotecă separată, folosit și de alt proiect (de exemplu p01 sau p02).

**Nota 10:** particulele (ploaia, ninsoarea) actualizate pe GPU în WebGPU (compute shader), pe lângă varianta
WebGL2.

## Indicații

- Păstrați separate *ce vreme este* (`WeatherSystem`) și *cum se vede* (scena): așa sistemul se poate muta în alt
  proiect.
- Pentru ninsoare, culoarea texturii se înmulțește cu culoarea materialului: o textură de iarbă verde nu poate
  deveni albă. De aceea terenul are textura gri și culoarea în vârfuri.
- Testați performanța în build-ul Release (`cmake --preset web-release`): build-ul Debug este de câteva ori mai
  lent. Actualizați un singur mesh cu toți stropii, nu câte unul pentru fiecare.
- Transparentele (ceața, norii, ploaia) se desenează după scena opacă, fără scriere în adâncime.

## Resurse

- [GPU Gems 3, cap. 23 – High-Speed, Off-Screen Particles](https://developer.nvidia.com/gpugems/gpugems3/part-iv-image-effects/chapter-23-high-speed-screen-particles)
- [Midpoint displacement (Wikipedia)](https://en.wikipedia.org/wiki/Diamond-square_algorithm)
- [Poisson point process (Wikipedia)](https://en.wikipedia.org/wiki/Poisson_point_process)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
