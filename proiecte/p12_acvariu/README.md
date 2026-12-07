# Proiect 12 – Acvariu viu

**Scop:** un acvariu de apă dulce privit dintr-o cameră în semiîntuneric: nisip, pietre, plante care se
unduiesc în curent, bule de aer și pești din mai multe specii care înoată fiecare după firea lui. Extinderile
aduc un banc de peste o mie de pești simulat în întregime pe GPU, causticele proiectate pe fund, hrănirea la
click și refracția prin pereții de sticlă. Proiectul exersează transparența, animația în vertex shader,
particulele, instancing-ul și transform feedback-ul.

**Laboratoare pe care se sprijină:** lab07 (instancing), lab08 (cameră), lab09 (iluminare), lab10 (UBO, lumini
spot), lab11 (particule, transform feedback), lab12 (FBO, post-procesare), lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` construiește camera (podea, pereți), dulapul cu acvariul (ramele negre,
capacul cu banda de LED-uri și două spoturi îndreptate în jos), fundalul lipit pe spatele acvariului, nisipul
(un `Heightfield`, mai înalt în spate, cu `SandHeight(x, z)`), plantele și cei 26 de pești. Plantele și peștii
stau deocamdată nemișcați, iar acvariul nu are încă sticlă.

Peștii se construiesc din cod (`BuildFish`): inele eliptice de-a lungul axei x locale (botul la x = +0,5,
coada la −0,5, lungimea 1), plus coada, înotătoarele și ochii, colorați în vârfuri; patru specii (guppy,
caraș auriu, scalar, barbus sumatran), fiecare cu lungimea, viteza și numărul ei de indivizi (`MakeSpecies`).
O frunză de plantă e o bandă care își ține în vârfuri înălțimea relativă (`texCoords.y`, 0 la bază, 1 în vârf)
și rădăcina (în `tangent`). Shaderele `fish.vert` și `plant.vert` sunt gata de completat. Unitățile sunt metri:
interiorul acvariului are 2 × 0,8 m, fundul la 0,82 m, apa până la 1,65 m.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p12_acvariu`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p12_acvariu` și `emrun build/web/bin/p12_acvariu.html`.
3. Lucrați în `proiecte/p12_acvariu/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Transparența.** Sticla și suprafața apei se desenează după toate obiectele opace, cu amestec (`GL_BLEND`,
`SRC_ALPHA, ONE_MINUS_SRC_ALPHA`) și fără scriere în adâncime. O sticlă aproape incoloră (alfa ≈ 0,07) se
„vede” mai ales prin reflexiile speculare: un luciu mare (exponent 150–200) și o intensitate speculară mare.

**Animația în vertex shader.** Plantele și peștii nu se recalculează pe CPU: fiecare vârf se mută în shader
după timp. La o frunză, baza stă pe loc și vârful se mișcă cel mai mult (deplasarea ∝ h²); faza depinde de
poziția rădăcinii, ca frunzele vecine să se miște aproape la fel. La un pește, o undă laterală
`sin(faza − k·x)` trece de la cap spre coadă, cu amplitudinea crescând spre coadă.

**Boids.** Craig Reynolds (1987): un banc „inteligent” apare din trei reguli locale aplicate fiecărui pește:
*separare* (nu prea aproape de vecini), *aliniere* (aceeași direcție ca vecinii) și *coeziune* (spre centrul
vecinilor), plus forțe de la margini, obstacole și prădători. Pe GPU, cu transform feedback: un „vârf” = un
pește, vertex shader-ul calculează noua poziție și viteză, iar ieșirile sunt scrise în al doilea buffer
(ping-pong). Vecinii se citesc dintr-o textură în care a fost copiat buffer-ul curent (`texelFetch`).

**Causticele.** Valurile de la suprafață concentrează lumina lămpii în linii luminoase care se mișcă pe fund.
O aproximare bună: zgomotul Worley (celule), unde marginea dintre două celule (F2 − F1 mic) e o linie
luminoasă; două straturi la scări diferite, animate în sens opus.

**Refracția.** Raza care intră din aer în apă se frânge (legea lui Snell, n ≈ 1,33): prin peretele acvariului,
obiectele par mai aproape și deplasate. În post-procesare: din adâncime reconstruim punctul din lume,
intersectăm raza cu cutia apei, o refractăm la intrare și citim imaginea în punctul unde ajunge raza
refractată. Apa absoarbe lumina: cu cât drumul prin apă e mai lung, cu atât culoarea e mai verde-albăstruie.

## Rezultatul așteptat

![Proiect 12 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: acvariul cu bancul de neoni, causticele pe nisip și bulele de la piatra de aer; în
colț, camera sub apă, în urma unui pește.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Sticla.** Pereții acvariului (față, spate, laterale) și suprafața apei transparente, desenate ultimele,
   cu reflexii vizibile; prin ele se văd peștii și fundalul.
2. **Plantele.** Frunzele se unduiesc în curent, în vertex shader (`plant.vert`): baza fixă, vârful mișcat
   cel mai mult, faze diferite de la o tufă la alta.
3. **Pietrele.** Cel puțin cinci pietre de mărimi diferite, așezate pe nisip, cu forme neregulate (sfere
   deformate cu zgomot, turtite).
4. **Bulele.** Un șir de bule de aer de la o piatră de aer, care urcă, se leagănă puțin și dispar la suprafață.
5. **Peștii.** Cel puțin 20 de pești din cel puțin trei specii care înoată: fiecare spre o țintă aleasă la
   întâmplare, cu viraje line, fără să iasă din apă, să treacă prin pietre sau unii prin alții; coada unduită
   în `fish.vert`, mai repede când peștele înoată mai repede.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele peștilor, neonilor, plantelor și
pietrelor pe nisip, de la lampa acvariului (harta de umbre văzută din lampă); sunetele: pompa de aer (3D, de
la piatra de aer), liniștea camerei, „plop” la hrănire; sub apă, mai înfundat.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Bancul de pești (boids) cu cel puțin 1 000 de indivizi simulat pe GPU (transform feedback) și desenat cu
  instancing direct din buffer-ul simulării (*avansată*).
- Causticele proiectate pe fund (și pe pietre, plante, pești), animate.
- Hrănirea la click: raza din cameră intersectată cu suprafața apei; fulgii plutesc, apoi se scufundă;
  peștii vin la ei și îi mănâncă.
- Refracția prin sticlă în post-procesare (cu adâncimea scenei) și culoarea apei după drumul prin apă
  (*avansată*).
- Camera sub apă, care urmărește un pește, cu efect subacvatic; lampa de noapte.

**Nota 10:** bancul simulat cu un compute shader WebGPU (WGSL, storage buffer), cu toți vecinii verificați
(sau o grilă spațială), pe lângă varianta WebGL2.

## Indicații

- Ordinea de desenare: obiectele opace (camera, nisipul, pietrele, plantele, peștii), apoi bulele, suprafața
  apei și sticla. Pentru sticlă ajung cutii subțiri (`geometry::Box`) de 8 mm.
- Orientarea unui pește din viteză: `yaw = atan2(−v.z, v.x)` (axa x a peștelui = înainte), apoi
  `rotate(yaw, Oy)`. Ca virajul să fie lin, rotiți `yaw` treptat spre valoarea dorită.
- Pentru bule, fără `Particles` din rezolvare: câteva sute de sfere mici desenate cu instancing, cu poziția
  calculată din vârstă (`y = baza + viteză · vârstă`, `x += 0,005 · sin(vârstă · 7)`), transparente.
- Transform feedback: după `LoadShader`, `glTransformFeedbackVaryings(program, 2, {"vPosition", "vVelocity"},
  GL_INTERLEAVED_ATTRIBS)` și din nou `glLinkProgram`. Pasul de simulare: `glEnable(GL_RASTERIZER_DISCARD)`,
  `glBeginTransformFeedback(GL_POINTS)`, `glDrawArrays(GL_POINTS, 0, n)`.
- Textura vecinilor: `RGBA32F`, 64 × 32 texeli (2 pe pește), cu filtrare `GL_NEAREST` (texturile float pe 32
  de biți nu se pot filtra liniar în WebGL2). Copierea din buffer, pe GPU: `glBindBuffer(GL_PIXEL_UNPACK_BUFFER,
  buffer)` și `glTexSubImage2D(..., GL_RGBA, GL_FLOAT, nullptr)`.
- Pentru instancing din buffer-ul simulării: legați atributele 5 și 6 ale VAO-ului peștelui la buffer-ul
  curent, cu `glVertexAttribDivisor(5, 1)`, în fiecare cadru (buffer-ul se schimbă).

## Resurse

- [Craig Reynolds – Boids](https://www.red3d.com/cwr/boids/)
- [Learn OpenGL – Blending](https://learnopengl.com/Advanced-OpenGL/Blending)
- [WebGL2 Fundamentals – GPGPU](https://webgl2fundamentals.org/webgl/lessons/webgl-gpgpu.html)
- [The Book of Shaders – Cellular Noise](https://thebookofshaders.com/12/)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
