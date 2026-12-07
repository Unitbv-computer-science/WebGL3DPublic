# Proiect 2 – Explorator de relief SRTM cu hartă hipsometrică

**Scop:** o aplicație de explorat relieful real al României din date SRTM: colorare după altitudine,
curbe de nivel, mers pe jos pe creastă, profilul de altitudine între două puncte și umbrele de relief.
Proiectul exersează terenul ca grilă de înălțimi, shaderele care calculează culoarea din geometrie,
picking-ul pe teren și pașii de randare în framebuffer.

**Laboratoare pe care se sprijină:** lab05 (texturi), lab08 (cameră), lab09 (iluminare),
lab12 (framebuffere).

**Cod de bază:** `starter/main.cpp` încarcă relieful Bucegi – Piatra Craiului – Brașov (40 × 40 km,
`assets/relief_bucegi.png`, ~78 m între puncte) și îl desenează cu shaderul propriu din
`starter/shaders/terrain.*`, deocamdată gri. Camera zboară liber (WASD/QE + click dreapta, Shift = repede)
și trece prin munți. HUD-ul arată altitudinea camerei și a solului de sub ea.

Biblioteca comună a proiectelor (`proiecte/common`, namespace `webgl3d::proiect`) are `Heightfield`
(citire PNG pe 16 biți, `HeightAt`, `NormalAt`, `Raycast`, `BuildMesh`), blocul uniform `Frame`
(`shaders/frame.glsl`, cu `Lighting` și `ApplyFog`), `Sky`, `ScreenRay` și HUD-ul. Citiți
`proiecte/common/include/proiect/Common.h` înainte de a începe.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p02_relief_srtm`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p02_relief_srtm` și `emrun build/web/bin/p02_relief_srtm.html`.
3. Lucrați în `proiecte/p02_relief_srtm/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.
4. Pentru cerința 1 aveți nevoie de Python 3 cu `numpy` și `Pillow` (`pip install numpy pillow`).

## Noțiuni teoretice

**Datele SRTM.** Misiunea *Shuttle Radar Topography Mission* (2000) a măsurat altitudinea aproape a
întregului uscat. Un tile `.hgt` acoperă 1° × 1° și conține `int16` *big-endian* pe o grilă de 3601 × 3601
(1″, ~30 m) sau 1201 × 1201 (3″); numele (de exemplu `N45E025`) dă colțul sud-vest. Golurile au valoarea
−32768. Un grad de longitudine are `111 320 · cos(lat)` metri, deci grila trebuie reeșantionată ca
celulele să fie pătrate.

**Hipsometria.** Harta hipsometrică colorează după altitudine: altitudinea se normalizează la `[0, 1]`
cu minimul și maximul zonei, iar culoarea se interpolează între câteva culori de referință (`mix` +
`smoothstep`).

**Curbele de nivel în shader.** O curbă de nivel la fiecare `N` metri este locul unde `mod(h, N)` trece
prin 0. Cu `fwidth(h)` (cât se schimbă `h` între pixeli vecini) linia are aceeași grosime în pixeli, oricât
de aproape sau departe ar fi terenul.

**Interpolarea biliniară.** Înălțimea dintr-un punct oarecare se obține din cele 4 puncte ale grilei din
jur: întâi pe x, apoi pe z. Așa camera „merge” lin pe teren.

**Raza prin pixel.** Click-ul pe ecran devine o rază în scenă (`ScreenRay`: inversa matricei de proiecție
și a celei de vizualizare); `Heightfield::Raycast` înaintează pe rază până trece sub teren, apoi caută
exact punctul prin bisecție.

## Rezultatul așteptat

![Proiect 2 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare (hipsometrie, curbe de nivel, hillshade, profil).*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Zona voastră.** Descărcați tile-ul SRTM care conține localitatea voastră (vezi *Indicații*),
   decupați o zonă de 20–50 km cu `tools/srtm_crop.py` și încărcați-o. HUD-ul afișează numele zonei și
   altitudinile minimă și maximă.
2. **Colorarea hipsometrică.** În `terrain.frag`: albastru la cea mai mică altitudine, apoi verde,
   galben, maro și alb pe vârfuri, cu treceri line; o legendă (scara de culori cu altitudini) în HUD.
3. **Camera pe teren.** Camera nu coboară sub relief (interpolare biliniară). Tasta F comută modul
   „pe jos”: camera la 1,7 m deasupra solului, viteza unui om, urcă și coboară odată cu terenul.
4. **Curbe de nivel și exagerare.** Curbe de nivel desenate în fragment shader (echidistanța reglabilă din
   ImGui, una din cinci mai groasă) și exagerarea verticală reglabilă (1×–5×), cu tot cu camera.
5. **Profilul de altitudine.** Două click-uri pe teren aleg punctele A și B (marcate în scenă); o
   fereastră ImGui arată graficul altitudinii pe segmentul AB, distanța, diferența de nivel și altitudinea
   maximă.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele aruncate de creste peste văi când
soarele e jos (relieful se desenează și în harta de umbre, cu exagerarea verticală); sunetele: vântul (mai
tare cu altitudinea), pașii în modul pe jos și un click la alegerea punctelor profilului.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Umbre de relief (*hillshade*) calculate într-un pas separat în framebuffer, dintr-o textură cu
  înălțimile, și folosite la colorare (*avansată*).
- Încărcarea altei zone prin drag & drop al unui fișier `.hgt` pe pagină (fișierul ajunge în sistemul de
  fișiere virtual al Emscripten).
- Repere geografice (vârfuri, cabane, orașe) cu etichete care urmăresc poziția lor pe ecran.
- Apa: lacurile de acumulare sau un nivel al mării reglabil, cu suprafață reflectantă (*avansată*).
- Teren pe chunk-uri cu nivel de detaliu (LOD), pentru un tile întreg de 3601 × 3601.
- Traseu turistic (de exemplu Bușteni – Omu) desenat pe teren dintr-o listă de coordonate.

**Nota 10:** portarea în WebGPU a terenului (vertex + fragment shader în WGSL, cu hipsometrie și
iluminare), pe lângă varianta WebGL2.

## Indicații

- Tile-urile SRTM se descarcă gratuit din *Terrain Tiles* pe AWS, de exemplu
  `https://s3.amazonaws.com/elevation-tiles-prod/skadi/N45/N45E025.hgt.gz` (Brașov, Bran, Prahova).
  Comanda de decupare: `python tools/srtm_crop.py N45E025.hgt.gz --center 45.50 25.42 --size-km 40
  --pixels 513 --out proiecte/p02_relief_srtm/assets/zona.png`. Distanța dintre puncte este
  `size-km · 1000 / (pixels − 1)`: dați-o ca al doilea argument al `FromPng16`.
- Un PNG pe 16 biți se citește cu `stbi_load_16`; fără „16”, stb îl reduce la 8 biți și relieful devine
  „în trepte”.
- Exagerarea verticală schimbă și normalele: refaceți mesh-ul sau scalați înălțimea în vertex shader și
  împărțiți componenta y a normalei înainte de normalizare.
- Pentru profil, eșantionați cu `HeightAt` la fiecare ~20 m pe segment, nu doar în punctele grilei.
- În GLSL ES, `fwidth` funcționează doar în fragment shader și nu are nevoie de extensii în WebGL2.

## Resurse

- [NASA – Shuttle Radar Topography Mission](https://www.earthdata.nasa.gov/data/instruments/srtm)
- [Terrain Tiles pe AWS (SRTM, format skadi)](https://registry.opendata.aws/terrain-tiles/)
- [Hillshade – algoritmul (ArcGIS)](https://pro.arcgis.com/en/pro-app/latest/tool-reference/3d-analyst/how-hillshade-works.htm)
- [The Book of Shaders – Shaping functions](https://thebookofshaders.com/05/)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
