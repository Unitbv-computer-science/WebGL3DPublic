# Proiect 17 – Karting la Prejmer

**Scop:** un joc de karting pe un circuit construit lângă Prejmer, cu relieful real al Țării Bârsei în jur:
pista cu borduri și parapete, un kart cu fizică simplă (accelerare, frânare, viraj, derapaj) și camera din kart,
cu volanul și bordul vizibile. Ca extinderi: cronometrarea cu „fantoma” celui mai bun tur, oglinda retrovizoare,
urmele de cauciuc și fumul, adversarii AI și controlul cu gamepad.

**Laboratoare pe care se sprijină:** lab05–06 (texturi), lab08 (cameră), lab09 (OBJ, iluminare), lab10 (UBO,
instanțiere), lab11 (cer), lab12 (FBO, post-procesare), lab13–14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` conține:

- **Terenul** din `relief.png` (SRTM, 40 × 40 km: Țara Bârsei, cu Piatra Mare, Postăvarul și Ciucașul în sud),
  aplatizat sub circuit, colorat după înălțime și pantă (câmpuri, păduri, pajiști alpine); cerul cu nori.
- **Pista**: punctele de control ale spline-ului (`kTrackPoints`, cca 1 km) și eșantionarea ei la ~1 m: pozițiile
  (`cp`), tangentele (`tg`), direcția spre dreapta (`rt`), curbura cu semn (`curv`) și viteza maximă în fiecare
  punct (`vmax`, din aderență și distanța de frânare). Asfaltul (deocamdată o panglică simplă), linia de start.
- **Decorul**: tribuna cu public (instanțiat), portalul de start cu semaforul (5 lumini), satul cu biserica
  fortificată, copacii (instanțiați).
- **Karturile**: desenarea (caroseria, roțile care virează și se rotesc, volanul, pilotul), grila de start,
  semaforul, turul, clasamentul. Kartul se mișcă deocamdată fără inerție și fără derapaj și nu se lovește de nimic.
- **Camerele**: din spate, TV (de pe stâlpi, cu zoom) și liberă; tasta C le schimbă.
- **Sunetul**: motoarele (pitch după viteză, ale adversarilor în 3D), derapajul, loviturile, semaforul, finalul,
  mulțimea din tribună (3D), vântul, păsările.

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (modele proprii, low-poly): kartul (fără
roți), roata, volanul, pilotul, stiva de anvelope, tribuna, portalul de start și lumina lui, biserica fortificată
(zidul circular cu galeria acoperită, biserica în cruce, turnul), copacul; texturile `kart.png` (atlasul),
`asfalt.png`, `bordura.png`, `iarba.png`, `start.png`. Relieful e decupat din SRTM cu `tools/srtm_crop.py`.
Sunetele din `assets/sunete/` sunt generate de `python tools/sound_kit.py p17_karting`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p17_karting`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p17_karting` și `emrun build/web/bin/p17_karting.html`.
3. Lucrați în `proiecte/p17_karting/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Pista din spline.** Un spline Catmull-Rom închis trece prin punctele de control. Eșantionat la distanțe egale
dă, în fiecare punct, poziția, tangenta t și direcția spre dreapta r = t × sus. O fâșie între distanțele
laterale a și b are vârfurile p + r·a și p + r·b: așa se construiesc asfaltul, bordurile și pozițiile
parapetului. Curbura (cât se rotește tangenta pe metru) spune unde sunt virajele și în ce parte e exteriorul lor.

**Fizica kartului.** Viteza se descompune pe direcția kartului (v<sub>f</sub>) și lateral (v<sub>r</sub>). Pe
direcția kartului: motorul, frânele, rezistența aerului (∝ v²) și rularea. Rotirea vine din modelul bicicletei:
ω = v<sub>f</sub> · tan(δ) / L (δ unghiul roților, L ampatamentul). Frecarea anulează viteza laterală, dar cel mult
cu a<sub>max</sub>·Δt: dacă virajul cere o accelerație laterală v·ω mai mare decât aderența, kartul alunecă
(derapaj). Pașii de simulare sunt ficși (de exemplu 1/120 s), independent de FPS.

**Coliziuni cu parapetul.** Distanța laterală a kartului față de axa pistei (proiecția pe r a vectorului de la cel
mai apropiat eșantion) se compară cu limita: dacă e depășită, kartul e împins înapoi, iar componenta vitezei spre
parapet se inversează, cu pierdere de energie.

**Camera din kart.** Camera e legată de matricea kartului (ochii pilotului), cu privirea puțin în jos, ca volanul
și bordul să fie în imagine; volanul se rotește în jurul axei lui cu unghiul roților (mărit). Planul apropiat al
camerei trebuie să fie mic (câțiva centimetri).

**Oglinda retrovizoare** (extindere). Scena se desenează a doua oară, cu o cameră care privește înapoi, într-un
framebuffer cu textură (render-to-texture); textura se afișează sus pe ecran, inversată stânga-dreapta.

## Rezultatul așteptat

![Proiect 17 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: camera din kart, în cursă, cu volanul, bordul, oglinda retrovizoare și adversarii.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Pista.** Asfaltul și bordurile ca fâșii de-a lungul spline-ului, parapetul pe ambele părți, zidurile de
   anvelope la exteriorul virajelor.
2. **Fizica kartului.** Accelerare, frânare (și mers înapoi), viraj, derapaj (aderența laterală limitată, frâna
   de mână), iarba mai lentă.
3. **Coliziunile** cu parapetul și între karturi.
4. **Camera din kart** cu volanul (care se rotește) și bordul (viteza) vizibile.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele karturilor, copacilor, parapetelor,
tribunei; sunetele: motoarele, derapajul, loviturile, semaforul, publicul, vântul.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Cronometrarea pe tururi, cu „fantoma” celui mai bun tur.
- Oglinzi retrovizoare (render-to-texture).
- Urme de cauciuc și fum (*avansată* dacă fumul e un sistem de particule pe GPU).
- Adversari AI pe spline (*avansată* dacă folosesc aceeași fizică și se depășesc).
- Control cu gamepad.

**Nota 10:** desenarea circuitului și a karturilor în WebGPU (cu instanțiere și umbre), pe lângă varianta WebGL2.

## Indicații

- Lucrați cu viteza în sistemul kartului (pe direcția lui și lateral); refaceți vectorul vitezei în coordonatele
  lumii abia la sfârșitul pasului. Dacă după rotirea kartului viteza rămâne în sistemul vechi, apare singură
  viteza laterală pe care frecarea trebuie să o anuleze.
- Căutați cel mai apropiat eșantion al pistei doar în jurul celui de la pasul anterior (câțiva metri înainte și
  înapoi), nu pe toată pista.
- Turul se numără la trecerea liniei de start doar dacă kartul a trecut și pe la jumătatea pistei (altfel se poate
  „păcăli” mergând înainte și înapoi peste linie).
- Straturile pistei (asfalt, borduri, linia de start, urme) sunt aproape în același plan cu terenul: folosiți
  `glPolygonOffset`, nu doar înălțimi mici diferite, ca să nu apară z-fighting departe de cameră.
- Gamepad API din browser: `emscripten_sample_gamepad_data()` și `emscripten_get_gamepad_status()` din
  `emscripten/html5.h`.

## Resurse

- [Prejmer fortified church – Wikipedia](https://en.wikipedia.org/wiki/Prejmer_fortified_church)
- [Kart racing – Wikipedia](https://en.wikipedia.org/wiki/Kart_racing)
- [Bicycle model / Ackermann steering – Wikipedia](https://en.wikipedia.org/wiki/Ackermann_steering_geometry)
- [Gamepad API – MDN](https://developer.mozilla.org/en-US/docs/Web/API/Gamepad_API)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
