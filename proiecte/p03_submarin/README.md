# Proiect 3 – Submarin: suprafață, adânc și sonar

**Scop:** un submarin care navighează la suprafața unei mări cu valuri și se scufundă într-un golf cu o
insulă, stânci și o epavă. Sub apă, lumina și culorile se schimbă cu adâncimea, iar submarinul se
orientează cu farul și cu sonarul. Proiectul exersează deformarea geometriei în vertex shader (valuri
Gerstner), ceața și culoarea dependente de mediu, lumina spot și randarea în framebuffere.

**Laboratoare pe care se sprijină:** lab07 (instancing), lab09 (OBJ, iluminare), lab10 (UBO, spot light),
lab11 (transform feedback), lab12 (framebuffere, post-procesare).

**Cod de bază:** `starter/main.cpp` creează golful (3 × 3 km): fundul mării din zgomot Perlin, cu o insulă
în nord-est, 260 de stânci instanțiate și o epavă. Apa este o grilă plată, semitransparentă
(`starter/shaders/water.*`). Submarinul (`assets/submarin.obj`, ~40 m) doar înaintează la suprafață
(W/S = elicea), fără cârmă și fără scufundare. Tasta `C` schimbă camera (liberă, din spate, periscop);
fereastra *Setari* schimbă ora și norii.

Biblioteca comună a proiectelor (`proiecte/common`, namespace `webgl3d::proiect`) are blocul uniform
`Frame` cu soarele, ceața, luminile punctuale și spot-urile, `LitRenderer`, `InstanceBuffer`, `Sky` cu
ciclu zi–noapte, `Heightfield`, `CameraRig` și valurile Gerstner: `shaders/waves.glsl` pe GPU și
`WaveSet` pe CPU (aceeași formulă, ca obiectele să plutească). Citiți
`proiecte/common/include/proiect/Common.h` înainte de a începe.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p03_submarin`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p03_submarin` și `emrun build/web/bin/p03_submarin.html`.
3. Lucrați în `proiecte/p03_submarin/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.
   Modelele din `assets/` sunt generate de `make_assets.py`; le puteți înlocui cu modele proprii sau CC0.

## Noțiuni teoretice

**Valurile Gerstner.** Suma câtorva unde: fiecare deplasează punctul suprafeței pe verticală
(`A · sin(k·(d·x) − ω·t)`) și pe orizontală, spre creastă (`Q · A · d · cos(...)`), de aceea crestele
sunt ascuțite și văile late. Normala se obține din derivatele deplasării. Calculul se face în vertex
shader, pe o grilă densă; aceeași formulă pe CPU dă înălțimea apei sub submarin.

**Plutirea.** La suprafață, submarinul ia înălțimea apei din punctul în care se află și se înclină după
normala valului (tangaj = proiecția normalei pe direcția de mers, ruliu = pe direcția laterală), cu o
trecere lină, ca să nu tremure.

**Lumina sub apă.** Apa absoarbe lumina exponențial cu distanța (legea Beer–Lambert), mai repede roșul
decât albastrul. Aproximare: lumina soarelui și culoarea ceții se înmulțesc cu `exp(−k · adâncime)`, iar
ceața devine deasă și albastru-verzuie. Noaptea, singura lumină este farul.

**Reflexia și refracția (extindere).** Reflexia: scena desenată cu o cameră oglindită față de planul apei,
păstrând doar ce e deasupra apei (plan de tăiere, `SetClipPlane` + `ClipTest` în shader). Refracția:
scena de sub apă. Ambele se desenează în framebuffere și se citesc în shaderul apei la coordonatele de
ecran ale fragmentului; amestecul depinde de unghiul de privire (Fresnel): privind razant, apa e o oglindă.

## Rezultatul așteptat

![Proiect 3 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare (valuri, reflexie și refracție, sonar, adâncimetru).*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Comenzile submarinului.** W/S elicea, A/D cârma, F/R balastul (scufundare / urcare). Viteza și
   viteza verticală se schimbă treptat (inerție), iar cârma are efect mic la viteză mică.
2. **Marea.** Valuri Gerstner în `water.vert` (`GerstnerOffset` din `waves.glsl`, cu uniformele trimise
   de `WaveSet::Apply`), cu normala corectă pentru lumină. La suprafață, submarinul plutește pe valuri
   (`waves.Offset`) și se înclină după ele.
3. **Sub apă.** Când camera e sub apă, ceața devine albastru-verzuie și deasă, lumina soarelui scade cu
   adâncimea, cerul nu se mai vede, iar suprafața apei văzută de dedesubt arată diferit (`uUnderwater`).
   Ciclul zi–noapte funcționează și sub apă.
4. **Coliziuni.** Submarinul nu trece prin fundul mării și nu urcă pe insulă; rămâne în golf. Camera nu
   intră în teren.
5. **Farul și instrumentele.** Farul submarinului (lumină spot în fața prorei, aprinsă sub apă și
   noaptea) și o lumină de poziție pe turelă; HUD cu viteza (noduri), adâncimea și distanța până la fund.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbra submarinului, a epavei, a stâncilor și a
algelor pe fundul mării; sunetele: motorul (după elice), valurile deasupra apei, sonarul sub apă și bulele la
scufundare.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Reflexie și refracție cu două framebuffere și plan de tăiere, cu Fresnel (*avansată*).
- Caustice animate pe fundul mării, mai slabe în adânc și absente noaptea.
- Bule de la elice și dintr-o sursă de pe fund, cu transform feedback (*avansată*).
- Ecran de sonar: vedere de sus a fundului randată într-o textură (ortografic, colorată după adâncime),
  afișată ca disc, cu raza care se rotește și ecouri pentru epavă (*avansată*).
- Post-procesare subacvatică: undulare, vignetă, culori stinse (*avansată*).
- Viață pe fund: alge care se leagănă și un banc de pești, cu instancing.

**Nota 10:** portarea în WebGPU a mării (grila cu valuri Gerstner în WGSL) și a submarinului, pe lângă
varianta WebGL2.

## Indicații

- Grila apei are 300 × 300 de celule de 10 m: lungimile de undă trebuie să fie de cel puțin 2–3 celule,
  altfel valurile „pâlpâie”. `WaveSet::Calm()` și `WaveSet::Ocean()` sunt două seturi de pornire.
- Abruptul `Q` prea mare face ca valurile să se „întoarcă” peste ele (bucle în geometrie): păstrați suma
  `Q · k · A` sub 1, ca în `waves.glsl`.
- Apa transparentă se desenează după toate obiectele opace; cu reflexie/refracție devine opacă și nu mai
  are nevoie de amestec.
- Pentru reflexie, camera oglindită are poziția `y → 2·h − y` și direcția privirii cu `y` schimbat de semn;
  în shaderul apei, textura reflexiei se citește la `(u, 1 − v)`.
- Când camera e chiar la nivelul apei, ecranul se împarte în două: alegeți modul „sub apă” după înălțimea
  valului din dreptul camerei, nu după planul `y = 0`.

## Resurse

- [GPU Gems, cap. 1 – Effective Water Simulation from Physical Models](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models)
- [Catlike Coding – Waves (Gerstner)](https://catlikecoding.com/unity/tutorials/flow/waves/)
- [Learn OpenGL – Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers)
- [Fresnel – aproximarea Schlick (Wikipedia)](https://en.wikipedia.org/wiki/Schlick%27s_approximation)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
