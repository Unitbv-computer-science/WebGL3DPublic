# Proiect 16 – Pompei înainte și după erupție

**Scop:** o reconstrucție a unui cartier inspirat de Pompei, așa cum arăta în anul 79, cu Vezuviul în
fundal, prin care se face un tur liber (pe jos sau ghidat). Ca extinderi: trecerea la ruinele de azi, erupția,
ceasul solar cu umbra reală și pânzele tarabelor în vânt.

**Laboratoare pe care se sprijină:** lab05–06 (texturi), lab08 (cameră), lab09 (OBJ, iluminare), lab10 (UBO,
instanțiere), lab11 (cer), lab12 (FBO, post-procesare), lab13–14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` conține:

- **Forumul** (pardoseala de travertin, statuile, tarabele cu amfore), **templul lui Jupiter** la capătul de nord
  (podium, scară, cella, fronton), **bazilica**, **arcul**, **ceasul solar** și fântâna din sud, peste terenul
  din jur (câmpuri) și pavajul de bazalt al orașului. Cerul cu nori.
- Structurile pentru restul: `Building` (tipul, poziția, rotația, dimensiunile pentru coliziuni, înălțimea
  zidurilor și cât rămâne din ele azi), coloanele (`columns`, `columnInstances`), porticurile, fântânile,
  constantele Vezuviului (`kVesuvius`, înălțimea, raza, craterul).
- **Camera**: zbor liber (WASD + click dreapta); F trece pe mersul pe jos (înălțimea ochilor 1,7 m, deocamdată
  fără coliziuni). Opririle turului ghidat (`stops`, cu explicațiile) și traseul lor (`tourPath`, spline) sunt
  gata, dar turul nu pornește încă.
- **Sunetul**: mulțimea din forum (3D), fântânile (3D), păsările, cicadele, vântul, pașii, clopotul de la
  opririle turului.

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (modele proprii, low-poly): coloana dorică
(și tamburii căzuți), templul și acoperișul lui, casa cu atrium și acoperișul ei cu deschiderea compluviului,
taberna, bazilica, arcul, fântâna, taraba, ceasul solar și gnomonul, statuia, amfora; atlasele `pompei79.png`
(roșu și galben pompeian, frescă, mozaic, marmură, tuf, cărămidă, țiglă) și `pompei_azi.png` (același atlas,
decolorat, cu tencuiala căzută și pete), `pavaj.png` (bazalt poligonal), `travertin.png`, `panza.png` și
`cadran.png` (liniile orelor calculate pentru latitudinea Pompeiului). Sunetele din `assets/sunete/` sunt
generate de `python tools/sound_kit.py p16_pompei`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p16_pompei`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p16_pompei` și `emrun build/web/bin/p16_pompei.html`.
3. Lucrați în `proiecte/p16_pompei/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Instanțierea.** Un portic are zeci de coloane identice: un singur mesh, desenat o dată, cu o matrice de model
pentru fiecare instanță (`InstanceBuffer`). Același lucru pentru amfore sau tamburii căzuți. Variația (coloane
rupte la înălțimi diferite) se face tot din matrice (scalarea pe Y).

**Orașul generat din reguli.** Cvartalele romane sunt dreptunghiuri între străzi drepte; în fiecare, loturi cu
case cu atrium sau șiruri de prăvălii spre stradă. Câteva reguli (dimensiuni, orientarea ușii spre stradă,
alegeri aleatoare cu sămânță fixă) dau un cartier credibil, reproductibil.

**Mesh-uri procedurale.** Vezuviul este o suprafață dată de o funcție h(r, θ) pe o grilă polară: înălțimea scade
cu distanța de la centru, cu ravene și cu craterul. Normala vine din derivata funcției (panta pe rază).

**Coliziuni simple.** Pentru mersul pe jos ajung dreptunghiuri și cercuri în plan: un punct se transformă în
sistemul local al clădirii (inversa matricei de model), unde zidurile sunt aliniate cu axele. Dacă pasul e
blocat, încercăm doar componenta X sau doar Z: camera alunecă de-a lungul zidului.

**Ceasul solar** (extindere). Înălțimea soarelui: sin(h) = sin φ sin δ + cos φ cos δ cos H, unde φ este
latitudinea, δ declinația (după ziua anului), H unghiul orar (15° pe oră față de amiază). Gnomonul e înclinat
cu latitudinea, paralel cu axa Pământului, iar umbra lui (shadow mapping) cade pe liniile orelor.

## Rezultatul așteptat

![Proiect 16 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: prima oprire a turului ghidat, în forum, cu porticurile, tarabele, templul lui Jupiter și
Vezuviul în fundal.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Porticurile.** Coloanele forumului și ale templului, desenate instanțiat, cu acoperișurile porticurilor.
2. **Cartierul.** Cvartale cu case și prăvălii (generate din reguli, cu variație), fântâni.
3. **Vezuviul** în fundal: un mesh procedural cu crater, colorat după înălțime.
4. **Turul liber.** Mersul pe jos cu coliziuni (zidurile, coloanele, podiumul) și turul ghidat cu opriri și
   explicații.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele coloanelor, caselor, templului și
gnomonului; sunetele: mulțimea din forum, fântânile, păsările, cicadele, vântul, pașii, clopotul turului.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Comutarea „anul 79” ↔ „azi” cu un slider care amestecă texturile (și surparea zidurilor, coloanele rupte).
- Erupția cu nor de cenușă și piroclaste (*avansată* dacă particulele sunt pe GPU).
- Ceasul solar cu umbre reale (poziția astronomică a soarelui).
- Pânza tarabelor în vânt (animația vârfurilor).
- Interioarele unei case (atrium cu impluvium, fresce, mozaic) vizitabile.

**Nota 10:** desenarea orașului în WebGPU (cu instanțiere și umbre), pe lângă varianta WebGL2.

## Indicații

- Fixați sămânța generatorului aleator: orașul trebuie să fie același la fiecare rulare (și pentru coliziuni).
- Desenați întâi obiectele opace, apoi cele transparente (acoperișurile care dispar, a doua trecere a
  texturilor); `glPolygonOffset` evită z-fighting-ul a două desenări ale aceleiași suprafețe.
- Un plan de tăiere (`FrameUniforms::SetClipPlane`) păstrează doar punctele de sub o înălțime: așa se „surpă”
  zidurile fără alte modele.
- Pentru ceasul solar, folosiți ora solară (amiaza = soarele la sud), nu ora legală.

## Resurse

- [Pompeii – Wikipedia](https://en.wikipedia.org/wiki/Pompeii) și [Forum (Roman)](https://en.wikipedia.org/wiki/Forum_(Roman))
- [Sundial – Wikipedia (cadranul orizontal)](https://en.wikipedia.org/wiki/Sundial#Horizontal_sundials)
- [Solar zenith angle / poziția soarelui](https://en.wikipedia.org/wiki/Solar_zenith_angle)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
