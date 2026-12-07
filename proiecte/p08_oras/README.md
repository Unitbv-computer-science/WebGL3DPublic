# Proiect 8 – Oraș explorabil: centrul vechi al Brașovului

**Scop:** centrul istoric al Brașovului (Piața Sfatului, Biserica Neagră, Poarta Ecaterinei, bastioanele),
construit din datele reale OpenStreetMap: ~1300 de clădiri extrudate din amprentele lor pe relieful SRTM,
străzile, felinarele și mașinile. Te plimbi pe jos printre case (fără să treci prin pereți), ziua sau
noaptea, iar un click pe o clădire îi arată numele. Proiectul exersează generarea geometriei din date
(extrudare, triangulare), instancing-ul, luminile multiple, picking-ul și umbrele.

**Laboratoare pe care se sprijină:** lab04 (geometrie generată, buffere), lab07 (instancing), lab08 (cameră),
lab09 (OBJ, iluminare), lab10 (UBO, lumini multiple), lab12 (FBO: picking, umbre), lab14 (WebGPU, pentru
nota 10).

**Cod de bază:** `starter/main.cpp` încarcă relieful (`assets/relief.png`, 1,6 × 1,6 km cu celule de
12,5 m), clădirile (`assets/cladiri.txt`) și străzile (`assets/strazi.txt`) și le desenează deocamdată ca
linii pe sol. Camera e liberă (WASD/QE, click dreapta + mouse), iar tasta `N` schimbă ziua cu noaptea.
`starter/shaders/facade.*` este shaderul fațadelor (folosit de la cerința 1).

Fișierele text sunt generate de `make_assets.py` din `date/*.geojson`, extrase din OpenStreetMap prin
Overture Maps cu `tools/overture_extract.py`. Coordonatele sunt deja în metri: x spre est, z spre sud,
față de centrul hărții (45,6425 N, 25,589 E).

```
cladiri.txt   nume;inaltime;etaje;clasa;acoperis;x1 z1 x2 z2 ...   (inaltime/etaje = 0: necunoscute)
strazi.txt    clasa;nume;x1 z1 x2 z2 ...                           (primary, residential, footway...)
```

Pe lângă date, `assets/` are fațada (`fatada.png`, o travee de 4 m × un etaj), țigla, pavajul,
felinarul, mașina și un model simplificat al Bisericii Negre (`biserica_neagra.obj` + `.png`).


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p08_oras`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p08_oras` și `emrun build/web/bin/p08_oras.html`.
3. Lucrați în `proiecte/p08_oras/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Extrudarea unei amprente.** O clădire din OSM e un poligon în plan (conturul exterior). Pereții sunt câte
un dreptunghi pe fiecare latură, de la sol până la înălțimea clădirii; normala laturii `(p, q)` este
perpendiculara ei în plan, `(q.z − p.z, 0, −(q.x − p.x))` pentru un contur orientat trigonometric (în planul
x–z). Orientarea se află din semnul ariei (formula „șiretului”) și se întoarce conturul dacă e nevoie.

**Ear clipping.** Acoperișul plat este chiar poligonul, care poate fi concav (forme în L, în U), deci nu se
poate desena ca evantai de triunghiuri. O „ureche” este un vârf convex al cărui triunghi cu cei doi vecini
nu conține alt vârf al poligonului: o tăiem (un triunghi), scoatem vârful și repetăm până rămân trei. Pentru
n vârfuri sunt n − 2 triunghiuri.

**Date reale, înălțimi lipsă.** Doar puține clădiri au în OSM înălțimea sau numărul de etaje. Celelalte se
estimează (clasa, suprafața, un număr aleator stabil pentru fiecare clădire) și se recunoaște asta în
interfață („estimat”). Baza clădirii este cea mai joasă cotă a reliefului de sub contur, ca să nu „plutească”
pe pantă.

**Multe lumini.** Sute de felinare nu pot fi toate lumini în UBO (maximum 32): toate se desenează (instancing,
cu capul emisiv), dar doar cele mai apropiate 32 de cameră luminează scena, alese în fiecare cadru.

**Coliziunea cu pereții.** Testul „punct în poligon” (raza orizontală care taie conturul de un număr impar de
ori) pe 1300 de clădiri, în fiecare cadru, e inutil: o grilă de celule de 20 m reține clădirile care ating
fiecare celulă, și se testează doar cele din celula camerei.

## Rezultatul așteptat

![Proiect 8 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: Piața Sfatului și Biserica Neagră ziua (stânga) și noaptea (dreapta), cu Tâmpa în spate.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Clădirile din OSM.** Toate clădirile extrudate într-un singur mesh: pereți cu normalele spre exterior și
   textura fațadei repetată pe travei și etaje, acoperișuri triangulate prin ear clipping. Înălțimea vine din
   OSM (înălțime sau etaje) sau este estimată.
2. **Clădirea principală.** Biserica Neagră detaliată (modelul din `assets` îmbunătățit sau unul propriu),
   așezată, rotită și scalată pe amprenta ei din OSM.
3. **Pe jos.** Modul „pe jos” (F): camera la înălțimea ochilor deasupra reliefului; coliziunea cu pereții
   (grilă + punct în poligon), cu alunecare de-a lungul peretelui.
4. **Zi și noapte.** Ciclul zi–noapte; noaptea, felinare de-a lungul străzilor (instancing, cele mai apropiate
   32 sunt lumini punctuale) și ferestre aprinse aleator (în `facade.frag`).
5. **Străzile și HUD-ul.** Străzile ca benzi pe relief, cu lățimea după clasă (carosabil / pietonal). HUD cu
   ora, poziția (latitudine, longitudine) și atribuirea datelor OSM.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele clădirilor, Bisericii Negre,
copacilor, felinarelor și mașinilor, care se mută cu ora; sunetele: ambianța orașului (mai slabă noaptea),
păsările, clopotul la fiecare oră (3D, din turn) și pașii.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Informații la click pe clădire: raza din cameră, clădirea lovită evidențiată și un panou ImGui cu numele,
  tipul, etajele și suprafața din OSM.
- Trafic: mașini instanțiate care circulă pe graful străzilor carosabile (noduri = capetele comune ale
  străzilor), cu faruri noaptea (*avansată*).
- Tur ghidat pe o curbă spline prin locurile cunoscute (Casa Sfatului, Biserica Neagră, Poarta Ecaterinei,
  Turnul Negru, Turnul Alb...).
- Bloom pe felinare și pe ferestrele luminate noaptea, în post-procesare (*avansată*).
- Acoperișuri în pantă (offset spre interior al conturului), etichete cu numele clădirilor, pădurea de pe Tâmpa.
- Al doilea oraș: Palatul Parlamentului din București, cu datele extrase de voi (vezi Indicații).

**Nota 10:** orașul desenat și în WebGPU (aceleași mesh-uri, un pipeline WGSL cu fațadele și ferestrele
aprinse), sau alegerea felinarelor apropiate și frustum culling-ul clădirilor într-un compute shader WebGPU.

## Indicații

- Pentru un contur orientat trigonometric, interiorul e la stânga fiecărei laturi; la pereți verificați
  ordinea vârfurilor (fețele din față sunt în sens trigonometric privite din exterior).
- Coordonatele de textură ale pereților: `u` = numărul întreg de travei al laturii (`round(lungime / 4)`),
  ca ferestrele să nu fie tăiate la colțuri; `v` = (y − baza) / 3,2.
- Un număr aleator „stabil” pentru fiecare clădire: `Hash(indice)` din biblioteca comună. Puneți-l în
  `aColor.a`, iar în shader `hash(floor(uv) + a)` decide dacă geamul e aprins.
- Dreptunghiul orientat al unei amprente: media punctelor și axa principală (unghiul `0.5 · atan2(2·Sxz, Sxx − Szz)`
  din covarianțe); proiecțiile pe axă și pe perpendiculară dau lungimea și lățimea.
- Felinarul: `assets/felinar.obj` are stâlpul în origine și capul spre +Z, la 4,2 m; rotiți-l spre stradă.
- Alte zone: `python tools/overture_extract.py cladiri lon_min lat_min lon_max lat_max iesire.geojson`
  (la fel cu `strazi`), apoi adaptați `make_assets.py` (centrul hărții) și `tools/srtm_crop.py` pentru relief.

## Resurse

- [OpenStreetMap Wiki – Buildings](https://wiki.openstreetmap.org/wiki/Buildings) și [Simple 3D Buildings](https://wiki.openstreetmap.org/wiki/Simple_3D_Buildings)
- [Overture Maps – Buildings](https://docs.overturemaps.org/guides/buildings/) (datele OSM în format Parquet)
- [D. Eberly – Triangulation by Ear Clipping](https://www.geometrictools.com/Documentation/TriangulationByEarClipping.pdf)
- [Point in polygon (ray casting)](https://en.wikipedia.org/wiki/Point_in_polygon)
- [Learn OpenGL – Shadow Mapping](https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)

Date: © OpenStreetMap contributors, via Overture Maps (licența ODbL). Relief: SRTM (NASA).
