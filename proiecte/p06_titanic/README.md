# Proiect 6 – Oceanul Titanicului: valuri și aisberg

**Scop:** noaptea de 14 aprilie 1912, în Atlanticul de Nord: un transatlantic cu patru coșuri navighează
pe un ocean cu valuri, cu hublourile luminate, spre un aisberg. Proiectul exersează animația geometriei în
vertex shader (valuri Gerstner), aceeași formulă pe CPU pentru obiectele care plutesc, instancing-ul
pentru sute de lumini mici, luminile multiple din UBO și efectele de atmosferă (ceață, cer de noapte).

**Laboratoare pe care se sprijină:** lab07 (instancing), lab08 (cameră, skybox), lab09 (OBJ, iluminare),
lab10 (UBO, lumini multiple), lab11 (transform feedback), lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` desenează cerul de noapte cu stele (`Sky`), oceanul ca o grilă de
2,4 × 2,4 km cu celule de 6 m care urmărește camera (deocamdată plată, `starter/shaders/ocean.*`),
pachebotul (`assets/pachebot.obj`, ~270 m, model propriu simplificat) care înaintează drept cu 20 de
noduri și aisbergul din calea lui. Tasta `C` schimbă camera: liberă, din spate, de pe puntea de comandă.

Biblioteca comună a proiectelor (`proiecte/common`, namespace `webgl3d::proiect`) are valurile Gerstner:
`shaders/waves.glsl` pe GPU și `WaveSet` pe CPU (`Offset`, `HeightAt`), plus blocul uniform `Frame`,
`LitRenderer`, `InstanceBuffer`, `Sky`, `CameraRig` și HUD-ul. Citiți
`proiecte/common/include/proiect/Common.h` înainte de a începe.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p06_titanic`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p06_titanic` și `emrun build/web/bin/p06_titanic.html`.
3. Lucrați în `proiecte/p06_titanic/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Valurile Gerstner.** Fiecare undă deplasează punctul suprafeței pe verticală, `A · sin(k(D·x) − ωt)`,
și pe orizontală, spre creastă, `Q · A · D · cos(...)`: crestele devin ascuțite, văile largi, ca la valurile
reale. `k = 2π / λ`, iar viteza fazei e `ω / k`. Suma a 4 unde cu direcții și lungimi diferite arată deja ca
oceanul deschis. Normala se calculează din derivatele deplasării (în `waves.glsl`).

**Grila care urmărește camera.** Oceanul e infinit, grila nu: o mutăm odată cu camera. Dacă o mutăm
continuu, vârfurile „alunecă” peste valuri și imaginea tremură; o mutăm doar cu multipli ai pasului
celulei (`floor(poziție / pas) · pas`).

**Plutirea pe CPU.** Pentru obiectele care plutesc, C++-ul calculează aceeași formulă ca shaderul
(`WaveSet::HeightAt`). O navă de 270 m nu urmează fiecare val: înălțimea e media din mai multe puncte, iar
tangajul și ruliul vin din diferențele dintre prova și pupa, respectiv dintre borduri, netezite în timp.

**Multe lumini mici.** Sute de hublouri nu pot fi lumini adevărate (UBO-ul are 32 de lumini punctuale): sunt
dreptunghiuri emisive desenate cu instancing; doar câteva lumini reale (pe punte) luminează nava.

## Rezultatul așteptat

![Proiect 6 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare (valuri, hublouri și luminile puntii, fum, spumă la provă).*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Oceanul.** Valuri Gerstner în `ocean.vert`, cu normala corectă (reflexia lunii și a cerului se
   mișcă pe valuri). Grila urmărește camera fără să tremure.
2. **Plutirea.** Pachebotul și aisbergul plutesc pe valuri: poziția și înclinarea se calculează pe CPU cu
   aceeași formulă (`WaveSet`), din cel puțin 4 puncte pentru navă.
3. **Navigarea și coliziunea.** Telegraful (W/S) și cârma (A/D) schimbă viteza și direcția, cu inerția unei
   nave de 50 000 de tone. Coliziunea cu aisbergul oprește mașinile și afișează un mesaj.
4. **Luminile navei.** Hublourile luminate (cel puțin 300, cu instancing) și luminile de pe punte (lumini
   punctuale în UBO), vizibile noaptea.
5. **Noaptea pe ocean.** Ceață joasă reglabilă și HUD cu ora, viteza în noduri, capul (busola), telegraful
   și cârma.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele coșurilor și suprastructurii pe punte
și umbra navei și a aisbergului pe apă, de la lumina nopții; sunetele: oceanul, mașinile vaporului (după
viteză, 3D), sirena (H) și impactul cu aisbergul.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Spuma: lângă corp, în siajul din spatele navei, în jurul aisbergului și pe crestele valurilor.
- Fum din coșuri cu particule pe GPU (transform feedback) (*avansată*).
- Scufundarea animată: prova coboară prima, luminile pâlpâie și se sting, camera poate coborî sub apă
  (ceață subacvatică, post-procesare) (*avansată*).
- Reflexia cerului și a stelelor pe apă cu Fresnel; bloom pe hublouri (*avansată*).
- Bărci de salvare lansate după coliziune, care plutesc și ele pe valuri.

**Nota 10:** ocean FFT calculat în WebGPU compute (spectrul Phillips, transformata Fourier inversă pe
GPU) sau portarea oceanului Gerstner în WGSL, pe lângă varianta WebGL2.

## Indicații

- În `WaveSet::Ocean()` lungimile de undă sunt 60, 31, 17 și 14 m (a patra modificată în starter); o undă
  mai scurtă decât 2 celule ale grilei produce *aliasing* (valuri care „pâlpâie”).
- `waves.HeightAt` dă înălțimea deasupra punctului deplasat, nu exact deasupra lui (x, z); pentru o navă
  mare diferența nu se vede.
- Rotația navei: întâi direcția (`heading` în jurul lui Y), apoi tangajul (X) și ruliul (Z) în sistemul ei.
- Coliziunea: centrul aisbergului se exprimă în sistemul navei (`dot` cu direcția înainte și cu dreapta);
  e lovit dacă iese în dreptunghiul corpului lărgit cu raza aisbergului.
- Matricea unui hublou: `matricea navei × translate(poziția locală) × rotate(...)`, recalculată în fiecare
  cadru (nava se mișcă). Culoarea emisivă mai mare decât 1 strălucește doar cu bloom.

## Resurse

- [GPU Gems, cap. 1 – Effective Water Simulation from Physical Models](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models)
- [Catlike Coding – Waves (Gerstner)](https://catlikecoding.com/unity/tutorials/flow/waves/)
- [J. Tessendorf – Simulating Ocean Water (FFT)](https://people.computing.clemson.edu/~jtessen/reports/papers_files/coursenotes2004.pdf)
- [Learn OpenGL – Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
