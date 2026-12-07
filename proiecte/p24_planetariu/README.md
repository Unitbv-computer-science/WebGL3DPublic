# Proiect 24 – Planetariu și Sistemul Solar la scară

**Scop:** un planetariu în browser: Sistemul Solar la scară reală, cu pozițiile planetelor și ale Lunii calculate
pentru orice dată, cerul cu stelele vizibile cu ochiul liber și constelațiile, rotația și orientarea fiecărui corp
(Pământul arată exact fața luminată de acum) și cerul văzut din Brașov, din Piața Sfatului, pentru ora aleasă.
Timpul se poate accelera, opri sau da înapoi; aplicația găsește singură următoarea eclipsă de Soare sau de Lună.

**Laboratoare pe care se sprijină:** lab05–06 (texturi), lab07 (shadere), lab08 (cameră, cer), lab09 (OBJ,
iluminare), lab10 (UBO, instanțiere), lab12 (FBO, post-procesare), lab13–14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/` conține:

- **Datele astronomice** (`Ephemeris.h`, `Ephemeris.cpp`): ziua iuliană și conversia la dată calendaristică,
  elementele orbitale ale planetelor (E. M. Standish, JPL, valabile 1800–2050) și variația lor pe secol,
  poziția Lunii (termenii principali din teoria lui Meeus), conversiile ecuatorial → ecliptic → scenă, polii și
  unghiurile de rotație ale corpurilor (IAU).
- **Scena la scară**: o unitate = 1000 km; pozițiile în `double`, desenarea **relativă la cameră**, adâncimea
  logaritmică (`shaders/logdepth.glsl`); camera care urmărește un corp (tastele 0–9, tranziție lină), mărirea
  planetelor (×1–200, ca să se vadă de departe), orbitele, inelele lui Saturn, Soarele (granulație, strălucire).
- **Cerul**: catalogul Yale Bright Star (BSC5, 9096 de stele: ascensie dreaptă, declinație, magnitudine,
  temperatură), 20 de constelații desenate și numite, numele stelelor strălucitoare.
- **Cerul din Brașov** (tasta B): atmosfera (zi, apus, noapte), norii, linia munților din jurul Pieței Sfatului
  (din SRTM: Tâmpa, Postăvarul, Piatra Mare), punctele cardinale.
- **Timpul**: data de acum sau din adresă, viteze de la timp real la 10 ani pe secundă, înapoi în timp, căutarea
  eclipselor (aceleași calcule, cu pași de 20 de minute).
- **Interfața și sunetul**: fereastra de control, etichetele proiectate pe ecran; ambianța din spațiu, noaptea
  (greieri) în Brașov, zborul spre un corp, accelerarea timpului, eclipsa.

Texturile planetelor (procedurale), inelele (profilul diviziunilor), relieful orizontului și fișierele cu stele și
constelații din `assets/` sunt generate de `make_assets.py` (BSC5 și SRTM sunt date publice; texturile Pământului
vin de la tema 18). Sunetele din `assets/sunete/` sunt generate de `python tools/sound_kit.py p24_planetariu`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p24_planetariu`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p24_planetariu` și `emrun build/web/bin/p24_planetariu.html`.
3. Lucrați în `proiecte/p24_planetariu/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.
4. Pentru verificare țineți deschis un planetariu de referință (Stellarium, gratuit, sau stellarium-web.org) cu
   aceeași dată și același loc (Brașov: 45,64° N, 25,59° E).

## Noțiuni teoretice

**Scara.** Neptun este la 4,5 miliarde de km de Soare, iar raza Lunii are 1737 km. Un `float` are ~7 cifre
semnificative: la 4,5·10⁶ unități (de 1000 km), pasul cel mai mic e de ~0,5 unități, adică 500 km, iar planetele
„tremură”. De aceea pozițiile se țin în `double`, iar înainte de desenare se scade poziția camerei: în shader
ajung doar diferențe mici (camera este în origine, matricea de vedere are doar rotație). Cu un plan apropiat la
1 km și unul îndepărtat la miliarde de km, bufferul de adâncime obișnuit (z/w) nu mai are precizie la distanță:
**adâncimea logaritmică** scrie `gl_FragDepth = log2(1 + w) / log2(1 + far)`, cu aceeași precizie relativă la
orice distanță.

**Timpul.** Astronomii numără zilele continuu: **ziua iuliană** (JD), cu J2000 = JD 2451545,0 = 1 ianuarie 2000,
12:00. Toate formulele folosesc `d = JD − 2451545` (zile) sau `T = d / 36525` (secole).

**Orbitele (Kepler).** Fiecare planetă are șase elemente: semiaxa mare *a*, excentricitatea *e*, înclinarea *i*,
longitudinea nodului ascendent Ω, longitudinea periheliului ϖ și longitudinea medie *L*, toate cu o variație lentă
pe secol. **Anomalia medie** M = L − ϖ crește uniform cu timpul; planeta însă merge mai repede aproape de Soare.
Legătura este **ecuația lui Kepler** M = E − e·sin E, unde E este **anomalia excentrică**; nu are soluție
explicită, se rezolvă cu metoda lui Newton. Din E, poziția în planul orbitei (cu Soarele în focar):
x = a(cos E − e), y = a·√(1 − e²)·sin E. Apoi trei rotații (argumentul periheliului ω = ϖ − Ω, înclinarea, nodul)
duc punctul în planul eclipticii.

**Sistemele de coordonate.** Stelele sunt date în coordonate **ecuatoriale** (ascensia dreaptă α, declinația δ,
față de ecuatorul ceresc), planetele în coordonate **ecliptice** (față de planul orbitei Pământului). Între ele
este o rotație cu înclinarea axei Pământului, ε = 23,44°, în jurul direcției punctului vernal (axa X comună). Scena
are planul eclipticii orizontal (XZ) și Y spre polul nord al eclipticii.

**Orientarea corpurilor (IAU).** Pentru fiecare corp se dau polul nord (α₀, δ₀) și unghiul meridianului zero
W = W₀ + Ẇ·d, măsurat pe ecuatorul corpului de la nodul lui ascendent pe ecuatorul ceresc. Matricea corpului are
coloanele: meridianul zero, polul și estul (cu semnul cerut de mesh). Pentru Pământ, W este practic ora siderală:
așa se știe ce parte e luminată acum și unde e Brașovul. Venus și Uranus se rotesc retrograd (Ẇ < 0). Luna are
rotație **sincronă**: aceeași față mereu spre Pământ.

**Stelele.** Strălucirea se dă în **magnitudini**: o diferență de 5 magnitudini înseamnă de 100 de ori, deci fluxul
este 10^(−0,4·m); cele mai slabe stele vizibile cu ochiul liber au m ≈ 6,5, Sirius are −1,46. Culoarea vine din
temperatură (spectrul corpului negru: stelele reci sunt portocalii, cele fierbinți albăstrui). Stelele sunt
„la infinit”: se desenează din direcția lor, cu `gl_Position = clip.xyww` (pe planul îndepărtat), câte un
dreptunghi mic pentru fiecare, cu instanțiere.

**Cerul local.** Pentru un observator pe Pământ (latitudinea φ, longitudinea λ), sistemul local este est–sus–nord,
rotit cu Pământul; „sus” este verticala locului. Înălțimea unui astru deasupra orizontului este produsul scalar
dintre direcția lui și verticală. Soarele sub −6° înseamnă noapte civilă, sub −18° noapte astronomică.

**Eclipsele.** Eclipsa de Soare: umbra Lunii cade pe Pământ (Luna, văzută din acel loc, acoperă discul Soarelui).
Eclipsa de Lună: Luna intră în umbra Pământului; nu se face neagră, ci roșiatică, din lumina refractată de
atmosfera Pământului. Nu are loc la fiecare Lună nouă sau plină pentru că orbita Lunii e înclinată cu ~5° față de
ecliptică.

## Rezultatul așteptat

![Proiect 24 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: Saturn la 1 iunie 2020, cu umbra planetei pe inele, văzut dinspre Soare; în spate stelele
și orbita lui Neptun.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Orbitele** (`SolveKepler`, `HeliocentricEcliptic` în `Ephemeris.cpp`): ecuația lui Kepler rezolvată cu Newton
   și poziția pe elipsă; Mercur și Marte se mișcă vizibil mai repede la periheliu.
2. **Orientarea și rotația** (`BodyFrame`, Luna în `UpdateBodies`): axa fiecărui corp înclinată corect, rotația
   (Pământul arată partea luminată de acum, inclusiv în timp real), Luna în jurul Pământului, cu aceeași față spre el.
3. **Stelele** (`LoadStars`): toate stelele catalogului, instanțiate, cu mărimea și strălucirea din magnitudine și
   culoarea din temperatură; constelațiile trebuie să cadă exact pe stele.
4. **Lumina Soarelui** (`shaders/planet.frag`): lumina punctuală a Soarelui, norii Pământului, reflexia pe ocean,
   luminile orașelor pe partea de noapte, marginea atmosferei.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbra inelelor pe Saturn și a lui Saturn pe inele
(harta de umbre a sistemului urmărit, cu inelele transparente între diviziuni); sunetele: ambianța, zborul,
timpul, eclipsa (deja în cod).

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Eclipsele (*avansată*): umbra și penumbra Lunii pe Pământ și a Pământului pe Lună (acoperirea discului solar,
  calculată în shader sau cu harta de umbre), Luna roșiatică; verificați cu datele reale (3 martie 2026,
  2 august 2027).
- Lunile mari ale lui Jupiter și Saturn (cu umbrele lor pe planete), centura de asteroizi (instanțiată), cometele
  pe orbite foarte excentrice (Kepler cu e apropiat de 1).
- Catalogul Hipparcos (118 000 de stele) în locul BSC5, Calea Lactee, nebuloasele; mișcarea proprie a stelelor
  (cum arăta cerul acum 50 000 de ani).
- Cerul din Brașov mai bogat: refracția atmosferică la orizont, Luna cu faza și lumina de pe Pământ, fazele
  lui Venus prin „telescop” (câmp vizual mic), răsăritul și apusul calculate pentru o dată.
- Turul ghidat: zborul automat de la o planetă la alta cu narațiune și date (masa, durata zilei, temperatura).

**Nota 10:** randarea în WebGPU (stelele ca instanțe, adâncimea logaritmică în WGSL cu `@builtin(frag_depth)`).

## Indicații

- Verificați orbitele cu o dată cunoscută: pe 2 august 2027 eclipsa totală trebuie să fie peste Egipt; Marte la
  opoziție (19 februarie 2027) este de partea opusă Soarelui față de Pământ. Pentru Kepler: E − e·sin E − M trebuie
  să fie ~1e-12 după iterații.
- Când axa e greșită, cel mai ușor se vede la Uranus (aproape culcat, 98°) și la Pământ (Polul Nord spre Steaua
  Polară, Ursa Mică). Dacă Pământul se rotește în sens invers, ați inversat semnul estului.
- Stelele trebuie să cadă exact pe liniile constelațiilor (liniile sunt calculate din aceleași direcții): dacă
  Orion e „rupt”, conversia ecuatorial → ecliptic → scenă e aplicată greșit.
- Nu adunați poziții mari în `float`: calculați `poziție − cameră` în `double` și abia apoi convertiți.
- Pentru cerul din Brașov: noaptea, la mijlocul lui august, Vega este aproape de zenit, iar Scorpionul (Antares)
  jos, la sud-vest; iarna, Orionul este la sud seara.

## Resurse

- [E. M. Standish: Approximate Positions of the Planets (JPL)](https://ssd.jpl.nasa.gov/planets/approx_pos.html)
- [IAU WGCCRE: Report on Cartographic Coordinates and Rotational Elements (2015)](https://doi.org/10.1007/s10569-017-9805-5)
- Jean Meeus, *Astronomical Algorithms*, Willmann-Bell, 1998 (cap. 7: ziua iuliană, cap. 47: Luna)
- [Yale Bright Star Catalogue, ediția a 5-a](http://tdc-www.harvard.edu/catalogs/bsc5.html)
- [Outerra: Logarithmic depth buffer](https://outerra.blogspot.com/2009/08/logarithmic-z-buffer.html)
- [Stellarium](https://stellarium.org/) (planetariu de referință, open source)
- [NASA: catalogul eclipselor](https://eclipse.gsfc.nasa.gov/eclipse.html)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
