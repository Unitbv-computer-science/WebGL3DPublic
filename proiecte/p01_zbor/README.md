# Proiect 1 – Zbor peste Carpați: decolare, survol și aterizare

**Scop:** un mic simulator de zbor peste relieful real al Țării Bârsei: avionul decolează de pe
aeroportul Brașov-Ghimbav, survolează Brașovul și munții din jur și aterizează înapoi pe pistă.
Proiectul exersează fizica simplificată a zborului (forțe, cuaternioni), terenul din date SRTM,
luminile multiple din UBO și efectele din a doua jumătate a cursului.

**Laboratoare pe care se sprijină:** lab07 (instancing), lab08 (cameră, skybox), lab09 (OBJ, iluminare),
lab10 (UBO, lumini multiple), lab11 (transform feedback), lab12 (framebuffere).

**Cod de bază:** `starter/main.cpp` încarcă relieful zonei Brașov (24 × 24 km, SRTM de 1″, ~47 m între
puncte), aplatizează zona aeroportului și desenează pista 03/21, turnul de control, trei hangare și avionul
(`assets/avion.obj`, texturat). Cerul are ciclu zi–noapte și nori (cubemap generat din cod). Tasta `C`
schimbă camera: liberă, din spatele avionului, din cabină. Avionul doar rulează drept pe pistă când dați
gaz (Shift); nu poate decola.

Biblioteca comună a proiectelor (`proiecte/common`, namespace `webgl3d::proiect`) adună lucrurile făcute
deja la laborator: blocul uniform `Frame` cu soarele, ceața și până la 32 de lumini punctuale și 8 spot-uri
(`FrameUniforms`), `LitRenderer` (Phong + material), `InstanceBuffer`, `Sky`, `Heightfield`, `CameraRig`,
`Spline`, `LoadObj`, HUD-ul. Citiți `proiecte/common/include/proiect/Common.h` înainte de a începe.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p01_zbor`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p01_zbor` și `emrun build/web/bin/p01_zbor.html`.
3. Lucrați în `proiecte/p01_zbor/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.
   Modelele și texturile din `assets/` sunt generate de `make_assets.py`; le puteți înlocui cu modele
   proprii sau CC0 (cu sursa trecută în README-ul echipei).

## Noțiuni teoretice

**Forțele asupra avionului.** Tracțiunea `T = gaz · Tmax` acționează pe axa avionului; greutatea `m·g` în
jos; portanța `L = ½ ρ v² S C_L(α)` perpendicular pe viteză, în planul aripilor; rezistența
`D = ½ ρ v² S C_D(α)` opusă vitezei. `α` (unghiul de atac) este unghiul dintre axa avionului și viteză.
`C_L` crește aproape liniar cu `α` până la ~15°, apoi scade brusc (*stall*). Integrarea Euler simplă
(`v += F/m · dt; p += v · dt`) ajunge la pași de 1/60 s.

**Orientarea cu cuaternioni.** Comenzile rotesc avionul în jurul axelor **proprii** (tangaj în jurul
aripii, ruliu în jurul axei longitudinale, girație în jurul verticalei avionului): `q = q · angleAxis(...)`.
Unghiurile Euler ar bloca rotația la tangaj de 90° (*gimbal lock*).

**Relieful SRTM.** Un tile SRTM conține înălțimi (în metri) pe o grilă de 1″ de arc. `tools/srtm_crop.py`
decupează o zonă și o salvează ca PNG gri pe 16 biți; `Heightfield::FromPng16` o citește, iar `HeightAt`
dă înălțimea oriunde prin interpolare biliniară.

**Multe lumini într-un UBO.** Blocul `Frame` (`shaders/frame.glsl`) are tablouri de lumini punctuale și
spot; shaderul parcurge doar primele `uLightCounts.x` / `.y`. Lumina punctuală are o rază după care
contribuția ei devine zero, ca să nu lumineze tot terenul.

## Rezultatul așteptat

![Proiect 1 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare (cu extinderile: pădure, nori, instrumente, minimap).*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Modelul de zbor.** Completați `Aircraft::Step`: tracțiune, greutate, portanță și rezistență după
   formulele de mai sus; comenzile (S/W tangaj, A/D ruliu, Q/E palonier) rotesc orientarea în jurul
   axelor proprii. Avionul trebuie să poată decola pe la ~110 km/h, să urce, să vireze înclinat și să
   piardă portanța la viteză mică.
2. **Decolare și aterizare.** Detectați momentul în care roțile părăsesc solul și momentul contactului.
   La contact, după viteza verticală și poziție (pe pistă sau nu), afișați cu `HudBanner` „Aterizare
   reușită”, „Aterizare dură” sau „Prăbușire”.
3. **Contactul cu relieful.** Avionul nu trece prin teren (`terrain.HeightAt`); pe sol rulează pe roți,
   cu frecare și frână (B). Camera nu intră în relief (`rig.ground`).
4. **Noaptea.** Luminile pistei (lumini punctuale pe margini și la capete, colorate) și farul de aterizare
   al avionului (spot) se aprind când `env.dayFactor` scade.
5. **Nori.** Cel puțin 100 de nori desenați cu instancing (de exemplu billboard-uri texturate,
   transparente, sortate după distanță).

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele avionului pe pistă și pe teren, ale
turnului, hangarelor, caselor și copacilor; sunetele: motorul (pitch-ul după turație), vântul (după viteză),
atingerea pistei și avertizarea de angajare.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Instrumente de bord desenate în HUD: altimetru, vitezometru, busolă, orizont artificial, variometru.
- Pădure și case instanțiate pe relief (mii de instanțe, doar unde panta e mică).
- Fum de motor sau dâre la capetele aripilor cu transform feedback (*avansată*).
- Minimap: vedere de sus randată într-un framebuffer și afișată într-un colț (*avansată*).
- Bloom pe luminile pistei și pe soare, în post-procesare (*avansată*).
- Teren pe chunk-uri cu nivel de detaliu (LOD) după distanța față de cameră.

**Nota 10:** portarea în WebGPU a scenei sau a unei părți din ea (de exemplu terenul cu iluminare și
avionul), pe lângă varianta WebGL2.

## Indicații

- Lucrați în metri și secunde; `ρ = 1.225 kg/m³`, `g = 9.81 m/s²`. Valorile din `Aircraft` sunt ale unui
  avion ușor (~1100 kg, 16 m² de aripă). Verificați întâi zborul drept și orizontal: la viteza de croazieră
  portanța trebuie să fie egală cu greutatea.
- Separați viteza în componenta pe axa avionului și cea laterală; amortizați-o pe cea laterală, altfel
  avionul „derapează” ca pe gheață.
- Pentru aterizare, comparați viteza verticală la contact (de exemplu < 3 m/s = reușită) și unghiul de
  ruliu; în afara pistei, iarba frânează mai tare.
- `GeoToLocal(lat, lon)` transformă coordonatele geografice în metri în scenă: puneți așa Biserica Neagră,
  Tâmpa sau alte repere.
- Billboard-urile transparente se desenează după cele opace, cu `glDepthMask(GL_FALSE)`, de la cel mai
  îndepărtat la cel mai apropiat.

## Resurse

- [NASA Glenn – The Lift Equation](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/lift-equation/)
- [NASA Glenn – The Drag Equation](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/drag-equation/)
- [Learn OpenGL – Camera](https://learnopengl.com/Getting-started/Camera) și
  [Rotations with quaternions (GLM)](https://github.com/g-truc/glm/blob/master/manual.md)
- [Terrain Tiles pe AWS (SRTM, format skadi)](https://registry.opendata.aws/terrain-tiles/)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
