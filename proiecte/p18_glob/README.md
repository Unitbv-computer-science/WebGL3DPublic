# Proiect 18 – Glob interactiv: țări, capitale și relief

**Scop:** un glob pământesc interactiv, cu relief, țări și capitale, pe care utilizatorul îl rotește, îl apropie
și pe care face click pentru informații. Ca extinderi: alegerea țării prin picking, linia zi–noapte cu luminile
orașelor, atmosfera, zborurile pe arce mari și datele reale (cutremurele de la USGS).

**Laboratoare pe care se sprijină:** lab05–06 (texturi), lab07 (shadere), lab08 (cameră), lab09 (iluminare),
lab10 (UBO, instanțiere), lab12 (FBO, post-procesare), lab13–14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` și `starter/shaders/` conțin:

- **Datele**: țările (`tari.txt`: numele, continentul, populația, PIB-ul, capitala, punctul etichetei) și capitalele
  (`capitale.txt`: coordonatele, populația, celula din atlasul de etichete), citite la pornire.
- **Globul** desenat cu un shader propriu (`globe.vert`, `globe.frag`): harta fizică luminată de soare, umbrele
  norilor. Deocamdată sfera din engine (cu altă împărțire a texturii), fără relief.
- **Stratul de nori** (o a doua sferă, transparentă, care se mișcă încet), **stelele** și **soarele**.
- **Reperele capitalelor** (cilindri mici, instanțiați), mesh-ul etichetelor (indicii sunt gata), fișa țării
  alese din listă și zborul camerei până la ea (`FlyTo`); soarele după data și ora UTC (tasta T: o oră mai târziu).
- **Sunetul**: ambianța, vântul (aproape de suprafață), click-ul, zborul camerei.

Asset-urile din `assets/` sunt generate de `make_assets.py` din date publice: [Natural Earth](https://www.naturalearthdata.com/)
1:110m (țările, granițele, capitalele, lacurile, râurile) și 1:50m (localitățile), domeniu public; relieful și
batimetria din [Terrain Tiles](https://registry.opendata.aws/terrain-tiles/) (formatul terrarium, zoom 3, din ETOPO1 și
GMTED2010, domeniu public). Rezultă: `pamant.jpg` (harta fizică echirectangulară 2048 × 1024, cu ape, relief umbrit
și granițe), `normale.png` (normal map în spațiul tangent est/nord/sus; alfa = apa), `inaltimi.png` (înălțimile
uscatului, 16 biți), `noapte.jpg` (luminile orașelor), `nori.png`, `tari.png` (textura de id-uri: valoarea
pixelului = id-ul țării), `etichete.png` (numele capitalelor), `avion.obj`. Sunetele din `assets/sunete/` sunt
generate de `python tools/sound_kit.py p18_glob`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p18_glob`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p18_glob` și `emrun build/web/bin/p18_glob.html`.
3. Lucrați în `proiecte/p18_glob/starter/` (și în `starter/shaders/`). Locurile de completat sunt marcate cu
   `TODO (cerinta N)`.

## Noțiuni teoretice

**Proiecția echirectangulară.** Hărțile globului au longitudinea pe orizontală (−180° … 180°) și latitudinea pe
verticală (−90° … 90°). O sferă UV construită cu aceleași coordonate (u = longitudinea, v = latitudinea) le
afișează fără distorsiuni; punctul de pe sferă este (cos φ sin λ, sin φ, cos φ cos λ). Coloana de la 180° se
dublează (u = 0 și u = 1), altfel apare o cusătură.

**Relieful.** Două metode, care se pot combina: *deplasarea vârfurilor* (vârful se ridică pe normală cu înălțimea
din `inaltimi.png`, exagerată, altfel munții n-ar avea nici o miime din rază) și *normal map-ul* (normala din
textură, în spațiul tangent al suprafeței: est, nord, sus, transformată cu baza TBN în fragment shader). Prima
schimbă silueta, a doua doar lumina, dar la orice rezoluție.

**Billboard-uri.** Un dreptunghi construit în fiecare cadru din vectorii „dreapta” și „sus” ai camerei este mereu
cu fața spre ea. Dacă înălțimea lui e proporțională cu distanța până la cameră, are aceeași mărime pe ecran.
Etichetele de pe fața nevăzută a globului se ascund (produsul scalar dintre normală și direcția spre cameră).

**Camera orbitală.** Poziția camerei este dată de două unghiuri și o distanță (coordonate sferice); tragerea cu
mouse-ul schimbă unghiurile, rotița distanța. Valorile curente tind spre țintă cu o funcție exponențială
(1 − e<sup>−k·Δt</sup>), ceea ce dă mișcarea lină și inerția.

**Picking prin textură de id-uri** (extindere). Fiecare țară are în `tari.png` o valoare proprie. Click-ul dă o rază
din cameră; intersecția cu sfera dă longitudinea și latitudinea, deci pixelul din textură, deci țara. În shader,
aceeași textură (citită cu `texelFetch`, fără filtrare) evidențiază țara aleasă și conturul ei.

## Rezultatul așteptat

![Proiect 18 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: România aleasă (evidențiată, cu fișa ei), capitalele, zborurile din București, norii și
atmosfera.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Sfera texturată.** Sferă UV cu coordonatele de textură din longitudine și latitudine, cu harta fizică
   (ape, continente, granițe).
2. **Relieful**, prin deplasarea vârfurilor și prin normal map.
3. **Numele capitalelor** ca billboard-uri, de mărime constantă pe ecran, doar pe fața văzută a globului.
4. **Rotirea și zoom-ul** cu mouse-ul (cu inerție).

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele reperelor (și ale avioanelor, dacă le
faceți) pe glob, din soare; sunetele: ambianța, vântul aproape de suprafață, click-ul, zborul camerei.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Click pe țară pentru a o evidenția și a afișa date (picking prin textura de id-uri).
- Linia zi–noapte cu luminile orașelor pe partea întunecată.
- Atmosferă (scattering simplificat) (*avansată* dacă se calculează integrala de-a lungul razei).
- Zboruri animate pe arce mari între capitale.
- Date reale încărcate dintr-un API public (cutremure USGS, ISS live).

**Nota 10:** desenarea globului în WebGPU (cu normal map și umbre), pe lângă varianta WebGL2.

## Indicații

- Textura de id-uri trebuie încărcată fără mipmap-uri și cu filtrare `GL_NEAREST`: o valoare interpolată între
  două țări ar fi id-ul unei a treia.
- La poli, baza tangentă degenerează (estul nu e definit); un mic decalaj sau o limită la ±89,9° ajunge.
- Folosiți planul apropiat al camerei mic (de exemplu 0,002 din rază) când vă apropiați de suprafață.
- Pentru date live, `emscripten_async_wget_data(url, ...)` descarcă un fișier din browser; serviciul trebuie să
  permită CORS (USGS îl permite). Prevedeți un mesaj dacă nu există conexiune.

## Resurse

- [Natural Earth](https://www.naturalearthdata.com/) și [Terrain Tiles (AWS Open Data)](https://registry.opendata.aws/terrain-tiles/)
- [Equirectangular projection – Wikipedia](https://en.wikipedia.org/wiki/Equirectangular_projection)
- [Normal mapping – LearnOpenGL](https://learnopengl.com/Advanced-Lighting/Normal-Mapping)
- [Great-circle distance – Wikipedia](https://en.wikipedia.org/wiki/Great-circle_distance) și [Slerp](https://en.wikipedia.org/wiki/Slerp)
- [USGS earthquake feeds (GeoJSON)](https://earthquake.usgs.gov/earthquakes/feed/v1.0/geojson.php)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
