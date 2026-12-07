# Proiect 5 – Bătălie spațială

**Scop:** un joc de luptă spațială în stilul filmelor SF: nava jucătorului zboară printr-o centură de
peste 10 000 de asteroizi, lângă o planetă cu atmosferă, și se luptă cu nave inamice. Proiectul exersează
orientarea cu cuaternioni, instancing-ul la scară mare, shaderele procedurale (planeta, atmosfera,
spațiul), coliziunile cu o grilă spațială și efectele de lumină (bloom, particule, post-procesare).

**Laboratoare pe care se sprijină:** lab07 (instancing), lab08 (cameră, cubemap), lab09 (OBJ, iluminare),
lab11 (transform feedback), lab12 (framebuffere, post-procesare, picking).

**Cod de bază:** `starter/main.cpp` desenează spațiul (shaderul `space.*`, care citește cubemap-ul
generat de `Sky`: stele pe tot cerul, nebuloasă, soarele), o planetă de 2500 m rază (deocamdată o sferă
albastră, `planet.frag`), nava jucătorului și patru nave inamice oprite în fața ei. Nava merge doar drept
(W/S = viteza). Tasta `C` schimbă camera: liberă, din spate, din cabină. Modelele sunt proprii
(`make_assets.py`), nu copii ale navelor din filme.

Biblioteca comună a proiectelor (`proiecte/common`, namespace `webgl3d::proiect`) are blocul uniform
`Frame`, `LitRenderer`, `InstanceBuffer`, `Sky`, `CameraRig`, `LoadObj` și HUD-ul. Citiți
`proiecte/common/include/proiect/Common.h` înainte de a începe.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p05_batalie_spatiala`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p05_batalie_spatiala` și `emrun build/web/bin/p05_batalie_spatiala.html`.
3. Lucrați în `proiecte/p05_batalie_spatiala/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Rotații cu cuaternioni.** O navă spațială se poate roti oricât, în orice direcție; unghiurile Euler
s-ar bloca (*gimbal lock*). Cu un cuaternion `q` pentru orientare, o rotație în jurul unei axe **proprii**
se compune la dreapta: `q = q · angleAxis(unghi, axa_locală)`. După fiecare pas, `normalize(q)`.

**Instancing la scară mare.** 10 000 de asteroizi desenați unul câte unul înseamnă 10 000 de apeluri de
desenare: procesorul devine gâtul de sticlă. Cu `glDrawElementsInstanced`, matricile stau într-un buffer
și toți asteroizii pleacă într-un singur apel. Mai departe, pentru GPU, contează numărul de triunghiuri:
asteroizii îndepărtați pot folosi un model mai simplu (nivel de detaliu, LOD).

**Planete procedurale.** Zgomotul 3D (fBm, suma mai multor octave de zgomot) evaluat în poziția de pe
sferă dă continente fără cusături și fără deformare la poli, cum ar avea o textură pe coordonate (u, v).
Un prag pe valoarea zgomotului separă oceanul de uscat.

**Atmosfera.** Privită dinspre spațiu, atmosfera e o pojghiță subțire care strălucește la marginea
planetei, unde raza de privire străbate mult aer. Aproximare: o sferă puțin mai mare, desenată aditiv, cu
intensitatea `(1 − |N·V|)^k`, doar pe partea luminată de soare.

**Coliziuni cu o grilă.** Să verificăm fiecare laser cu fiecare asteroid costă `lasere × 10 000` teste pe
cadru. Cu o grilă uniformă (spațiul împărțit în cuburi, fiecare cu lista asteroizilor din el), testăm doar
asteroizii din celula punctului și din cele 26 de vecine.

## Rezultatul așteptat

![Proiect 5 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare (centura de asteroizi, planeta cu atmosfera, ținta selectată, scut și corp).*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Zborul.** Săgețile rotesc nava în tangaj și girație, A/D în ruliu, în jurul axelor proprii
   (cuaternioni). Viteza se aliniază treptat cu direcția navei (fără „derapaj” infinit).
2. **Centura de asteroizi.** Cel puțin 10 000 de asteroizi (`asteroid.obj`) desenați cu instancing,
   într-un inel în jurul planetei, cu mărimi, rotații și nuanțe aleatoare.
3. **Planeta cu atmosferă.** Suprafața planetei din zgomot 3D în `planet.frag` (oceane, continente,
   calote polare, nori care se mișcă) și atmosfera ca o a doua sferă, desenată aditiv.
4. **Laserele.** Space trage alternativ din cele două tunuri; laserele sunt cutii lungi, foarte luminoase,
   orientate după viteză, desenate cu instancing. O navă inamică lovită de 3 ori dispare.
5. **Coliziuni și HUD.** Nava nu trece prin asteroizi și nici prin planetă (ricoșează și pierde din scut).
   HUD-ul arată viteza, scutul, corpul navei și un marcaj pe ecran pentru fiecare inamic.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele navelor pe asteroizi și unele pe
altele, de la steaua sectorului; sunetele: motorul navei (după accelerație), laserele și exploziile
poziționate 3D, saltul în hiperspațiu.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Bloom pe lasere, pe motoare și pe soare (*avansată*).
- Explozii și dâra motoarelor cu particule pe GPU (transform feedback) (*avansată*).
- Nave inamice cu AI simplu: urmăresc jucătorul, trag când îl au în față, se desprind după o trecere.
- Alegerea țintei cu click (picking într-un framebuffer cu ID-uri), cu chenar și punct de ochire
  (unde trebuie tras ca laserul să întâlnească ținta) (*avansată*).
- Salt în hiperspațiu: blur radial în post-procesare, stele întinse, apariția într-un alt sector
  (*avansată*).
- Niveluri de detaliu pentru asteroizi și grila spațială pentru coliziuni.

**Nota 10:** portarea în WebGPU a centurii de asteroizi (instancing în WGSL) și a planetei, pe lângă
varianta WebGL2.

## Indicații

- Orientarea inițială spre o țintă: `glm::quatLookAt(direcție, sus)`. Axele navei: `q * (0,0,−1)` înainte,
  `q * (0,1,0)` sus, `q * (1,0,0)` dreapta.
- Matricea unui laser orientat după viteza `d`: `inverse(lookAt(p, p + d, sus))`, apoi `scale` pe Z.
  Când `d` e aproape vertical, alegeți alt vector „sus”.
- Culorile mai mari decât 1 (de exemplu `(4, 0.5, 0.3)`) se păstrează doar într-un framebuffer
  `RGBA16F`; acolo bloom-ul le face să strălucească. Pe ecran, fără post-procesare, se taie la 1.
- Atmosfera: amestec aditiv (`glBlendFunc(GL_ONE, GL_ONE)`), fără scriere în adâncime, cu fețele din spate
  eliminate (`GL_CULL_FACE`), altfel marginea strălucește de două ori.
- Punctul de ochire: ținta se mută cu viteza ei relativă în timpul `distanță / viteza laserului`.
- Asteroizii nu au nevoie de normale în OBJ: `LoadObj` le calculează.

## Resurse

- [GLM – quaternion](https://github.com/g-truc/glm/blob/master/manual.md)
- [Learn OpenGL – Instancing (asteroid field)](https://learnopengl.com/Advanced-OpenGL/Instancing)
- [Learn OpenGL – Bloom](https://learnopengl.com/Advanced-Lighting/Bloom)
- [The Book of Shaders – fBm](https://thebookofshaders.com/13/)
- [GPU Gems 2, cap. 16 – Accurate Atmospheric Scattering](https://developer.nvidia.com/gpugems/gpugems2/part-ii-shading-lighting-and-shadows/chapter-16-accurate-atmospheric-scattering)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
