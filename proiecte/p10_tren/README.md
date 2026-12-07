# Proiect 10 – Trenul pe Valea Prahovei, cu pupitrul mecanicului

**Scop:** linia de cale ferată București–Brașov pe porțiunea Sinaia – Bușteni – Azuga – Predeal (~22 km),
construită din date reale: traseul din OpenStreetMap, relieful SRTM și imaginea satelitară Sentinel-2.
Trenul (locomotivă electrică + 4 vagoane) urmează curbele liniei, urcă panta spre Predeal și oprește în gări;
îl privești din exterior, din cabina mecanicului (cu un pupitru pe care manetele se trag cu mouse-ul) sau de
pe un loc din vagon, la geam. Proiectul exersează curbele spline, geometria generată de-a lungul unei curbe,
modificarea terenului, picking-ul, randarea în textură și instancing-ul.

**Laboratoare pe care se sprijină:** lab04 (geometrie generată), lab07 (instancing), lab08 (cameră, skybox),
lab09 (OBJ, iluminare), lab10 (UBO, lumini spot), lab11 (particule), lab12 (FBO: randare în textură,
picking), lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` desenează relieful (`assets/relief.png`, 361 × 577 de pixeli pe
14 × 22,5 km, celule de ~39 m) cu imaginea satelitară (`assets/ortofoto.jpg`, ~12 m/pixel), punctele
traseului ca niște cutii roșii, clădirile gărilor cu panourile lor și trenul, deocamdată în linie dreapta
lângă Sinaia. `C` schimbă camera (liberă, din spatele trenului, din cabină), `N` schimbă ziua cu noaptea.
Shaderul terenului (`starter/shaders/terrain.*`) e gata: amestecă imaginea satelitară cu iluminarea și aprinde
noaptea luminile localităților.

Fișierele de date (generate de `make_assets.py`, coordonatele în metri, x spre est, z spre sud, față de
centrul hărții 45,4275 N, 25,565 E):

```
traseu.txt   x z            punctele liniei la ~40 m, de la sud (după Sinaia) spre nord (gara Predeal)
gari.txt     nume x z       poziția aproximativă a fiecărei gări (se „lipește” de cel mai apropiat punct al liniei)
```

Modelele (`locomotiva.obj`, `vagon.obj`, `pantograf.obj`, `gara.obj`, `stalp.obj` pentru catenară,
`portal.obj` pentru tunel, `brad.obj`) și texturile sunt generate din cod de `make_assets.py`, cu o
livrea inventată. Lungimi: locomotiva 19,8 m (boghiurile la ±6,2 m de centru), vagonul 26,4 m (±9,5 m),
0,6 m între vehicule; fața fiecărui model e spre −Z, iar y = 0 e pe sină.

**Datele:** traseul © OpenStreetMap contributors, prin Overture Maps (licența ODbL); relieful SRTM (NASA);
imaginea „Contains modified Copernicus Sentinel data 2022”. Atribuirea trebuie să apară și în aplicație.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p10_tren`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p10_tren` și `emrun build/web/bin/p10_tren.html`.
3. Lucrați în `proiecte/p10_tren/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Profilul liniei.** O cale ferată nu urcă și nu coboară după fiecare deal: panta e mică (pe Valea
Prahovei, câteva procente) și se schimbă lent. Relieful SRTM are și „zgomot” de câțiva metri. Așa că înălțimea
șinei nu e direct terenul, ci terenul eșantionat de-a lungul liniei (la ~10 m) și netezit cu o medie
alunecatoare pe câteva sute de metri. Apoi terenul se adaptează liniei, nu invers: vârfurile grilei din jurul
liniei sunt aduse la nivelul platformei de sub șină (săpătură = debleu, umplutură = rambleu), cu o trecere
lină spre terenul original. Unde dealul rămâne mult deasupra șinei, linia intră în tunel.

**Geometrie de-a lungul unei curbe.** Taluzurile, prisma de piatră, șinele, firul de contact, peroanele și
tunelul sunt același lucru: un profil 2D (puncte în planul „lateral – sus”) extrudat de-a lungul curbei. În
fiecare punct al curbei se calculează direcția (tangenta), „dreapta” (produs vectorial cu verticala) și se
așază profilul; inelele consecutive se unesc cu triunghiuri. Normala fiecărui segment al profilului vine din
direcția lui în plan.

**Vehiculul pe boghiuri.** Un vagon nu e tangent la curbă în centrul lui: el stă pe două boghiuri, iar
boghiurile stau pe șine. Pozițiile boghiurilor sunt punctele curbei la `s ± d`; vagonul e pe coarda dintre ele
(în curbă, mijlocul lui iese spre interior, ca în realitate), cu direcția de la boghiul din spate la cel din
față. Vagoanele urmează locomotiva la distanțe fixe pe curbă.

**Dinamica trenului.** Accelerația = tracțiunea (care scade cu viteza, puterea fiind limitată) − frâna −
g · pantă − rezistența la înaintare (crește cu pătratul vitezei). Ca să oprească pe peron, trenul trebuie să
frâneze la timp: viteza maximă la distanța d de punctul de oprire este `sqrt(2 · a_frână · d)`.

**Picking.** Pentru a afla ce piesă a pupitrului e sub mouse, piesele se desenează într-un FBO separat,
fiecare cu o culoare care codifică un număr (id-ul), iar apoi se citește pixelul de sub cursor (`glReadPixels`).
Spre deosebire de o rază și o sferă, metoda merge pentru orice formă, oricât de mică sau de complicată.

**Geamul cu ploaie (randare în textură).** Lumea de afară se desenează într-un FBO cât ecranul; geamul este un
dreptunghi al cărui shader citește textura FBO-ului la poziția pixelului (`gl_FragCoord`), deplasată de
picături (fiecare picătură e o mică lentilă care inversează imaginea). Reflexia interiorului se obține
desenând interiorul cu o cameră oglindită față de planul geamului, într-un al doilea FBO.

## Rezultatul așteptat

![Proiect 10 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: trenul pe Valea Prahovei văzut de pe versant; în colț, cabina mecanicului în tunel și
geamul vagonului pe ploaie.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Linia.** Curba spline prin punctele din `traseu.txt`, cu profilul netezit; terenul adaptat liniei
   (rambleu / debleu) fără să acopere șinele; prisma de piatră cu traverse și cele două șine.
2. **Trenul pe curbă.** Locomotiva și cel puțin 3 vagoane așezate pe câte două boghiuri, care urmează
   corect curbele și panta, fără să se despartă sau să se suprapună.
3. **Conducerea.** Controler (trepte) și frână de la tastatură, accelerație cu pantă și rezistență, opriri
   în gări (manual sau cu un pilot automat care frânează la timp).
4. **Camerele.** Exterior (urmărire), cabina mecanicului (cu un pupitru minimal) și un loc în vagon, cu
   privirea rotită cu mouse-ul.
5. **Gările și HUD-ul.** Peronul și clădirea lângă linie, panourile cu numele gării; HUD cu viteza, treapta,
   altitudinea, panta, următoarea gară și distanța până la ea; atribuirea datelor.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele trenului, stâlpilor, brazilor, gărilor
și ale versanților văii; sunetele: motoarele locomotivei și roțile pe șine (după viteză), claxonul, frâna,
ploaia și anunțul la sosirea în gară.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Pupitrul interactiv: manetele trase cu mouse-ul, butoane (claxon, faruri), vitezometru cu ac, selectate
  prin picking pe 3D (*avansată*).
- Geamul vagonului cu ploaie (picături care refractă imaginea și alunecă la viteză) și reflexia interiorului,
  cu randare în textură (*avansată*).
- Tunelul: detectat din relief (sau un deal adăugat), portaluri, interior fără soare, lămpi și farul
  locomotivei ca lumini spot.
- Peisajul: brazi instanțiați pe toată valea (după culoarea imaginii satelitare), catenara cu stâlpi.
- Noaptea și vremea: ferestrele vagoanelor aprinse, lămpile peroanelor, ceasurile gărilor cu ora simulării,
  ploaie cu particule.

**Nota 10:** relieful și linia (sau tot peisajul cu brazii) desenate în WebGPU (WGSL), sau terasamentul calculat
într-un compute shader WebGPU, pe lângă varianta WebGL2.

## Indicații

- Construiți întâi o curbă „plată” (y = 0) prin puncte, eșantionați terenul pe ea (`HeightAt`) la fiecare 10 m,
  netezați, apoi construiți curba finală cu y = profilul. Lungimea liniei e ~22 km; o medie pe ±25 de eșantioane,
  aplicată de două ori, dă o pantă suficient de lină.
- Pentru terasament, aflați pentru fiecare vârf al grilei cea mai apropiată distanță până la linie: parcurgeți
  linia din 4 în 4 m și actualizați doar vârfurile din jurul punctului curent (câteva celule), nu toată grila.
- „Dreapta” liniei: `normalize(cross(tangenta orizontală, (0, 1, 0)))`. Mergând spre nord (−Z), dreapta este +X.
- Profilul taluzului din dreapta: de la (2,1; −0,25) la (7; −3) metri față de șină. În GLSL și în C++, o față
  e luminată corect doar dacă ordinea vârfurilor se potrivește cu normala.
- Ecartamentul normal este 1435 mm: șinele sunt la ±0,7175 m de axă.
- La vagonul cu geamuri: desenați lumea în FBO înainte de interior, iar după ce ați citit texturile FBO-urilor,
  dezlegați-le (`glBindTexture(GL_TEXTURE_2D, 0)`), altfel cadrul următor scrie într-o textură legată.
- Brazii: o grilă de ~22 m peste toată harta, cu un punct aleator în fiecare celulă; păstrați doar punctele unde
  pixelul imaginii satelitare e verde închis (`gl::ReadImage`) și desenați doar cei din jurul camerei.

## Resurse

- [OpenStreetMap](https://www.openstreetmap.org) și [Overture Maps](https://overturemaps.org) (datele OSM ca GeoParquet)
- [Copernicus Sentinel-2](https://dataspace.copernicus.eu) și [Terrain Tiles pe AWS (SRTM)](https://registry.opendata.aws/terrain-tiles/)
- [Learn OpenGL – Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers)
- [Catmull-Rom splines (Wikipedia)](https://en.wikipedia.org/wiki/Centripetal_Catmull%E2%80%93Rom_spline)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
