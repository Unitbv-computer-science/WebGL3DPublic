# Proiect 22 – Simulare de fluid pe GPU: iazul cu cerneală

**Scop:** o simulare de fluid pe GPU cu care utilizatorul se joacă: într-o grădină japoneză, pe suprafața unui iaz,
se picură și se trage cerneală (ca în arta *suminagashi*, „cerneala care plutește”). Curenții iazului sunt
calculați cu metoda *stable fluids* pe texturi ping-pong, iar cerneala transportată de ei se vede direct pe apă,
cu valurele, reflexii și umbre. Ca extinderi: obstacole desenate de utilizator (pietre puse în iaz), fum 3D
dintr-un vas cu tămâie și portarea simulării în WebGPU compute.

**Laboratoare pe care se sprijină:** lab05–06 (texturi), lab07 (shadere), lab08 (cameră, cer), lab09 (OBJ,
iluminare), lab10 (UBO), lab11 (randare în textură, ping-pong), lab12 (FBO, post-procesare), lab13–14 (WebGPU,
pentru nota 10).

**Cod de bază:** `starter/` conține:

- **Grădina**: iazul (malul și fundul cu pietriș, pietrele de pe margine), podul arcuit roșu, două felinare de
  piatră, vasul de bronz pentru tămâie, foișorul, gardul de bambus, arțarii și pinii, pajiștea cu dealuri, cerul cu
  nori și soarele, ziua și noaptea (felinarele se aprind). Pozițiile obiectelor vin din `assets/plasare.txt`.
- **Sperietoarea de bambus** (*shishi-odoshi*): țeava se umple, se înclină, toarnă apa în iaz și se întoarce cu un
  „toc” în piatră. Apa turnată și firicelul care curge mereu din țeavă sunt impulsuri pentru fluid.
- **Cadrul simulării** (`Fluid.h`, `Fluid.cpp`): texturile RGBA16F și framebuffer-ele lor (`SimTarget`,
  perechile `PingPong`), triunghiul care acoperă tot ecranul (`quad.vert`) și funcția care rulează o trecere,
  ordinea pașilor din `Fluid2D::Step`, obstacolele (malul, pietrele de trecere și pilonii podului rasterizate pe
  grilă), valurelele (`ripple.frag`, ecuația undelor) și vorticity confinement (`curl.frag`, `vorticity.frag`).
- **Apa** (`water.vert`, `water.frag`): normala din valurele, fundul văzut prin apă, mai închis unde iazul e
  adânc, modurile de depanare (viteza, presiunea, vorticitatea, obstacolele, tasta V).
- **Interfața**: uneltele (cerneală, deget fără cerneală), paleta de cerneluri, pensula, parametrii simulării,
  ora, vântul, ploaia; **sunetul**: grădina (păsări, vânt), susurul apei, „toc”-ul bambusului, picăturile,
  ploaia, clopoțelul din foișor.

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (geometrie construită din cod, texturi
desenate cu PIL). Conturul iazului e o curbă în coordonate polare, aceeași în Python, în C++ (`PondRadius`) și în
shaderul apei. Sunetele din `assets/sunete/` sunt generate de `python tools/sound_kit.py p22_fluid`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p22_fluid`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p22_fluid` și `emrun build/web/bin/p22_fluid.html`.
3. Lucrați în `proiecte/p22_fluid/starter/` (și în `starter/shaders/`). Locurile de completat sunt marcate cu
   `TODO (cerinta N)`.

## Noțiuni teoretice

**Ecuațiile Navier–Stokes pentru un fluid incompresibil.** Viteza **u** a fluidului se schimbă din trei motive:
este transportată de ea însăși (advecția, −(**u**·∇)**u**), e împinsă de diferențele de presiune (−∇p) și de forțe
exterioare (**f**: mouse-ul, vântul, apa turnată). Pe deasupra, fluidul e incompresibil: ∇·**u** = 0, adică în
fiecare celulă intră exact cât iese. Cerneala nu influențează curgerea: e doar transportată (advectată) de viteză.

**Stable fluids (Jos Stam, 1999).** Un pas de simulare se face în etape, fiecare stabilă oricât de mare ar fi
Δt: (1) advecția, (2) forțele, (3) proiecția. Pe GPU fiecare etapă e o trecere: un triunghi care acoperă toată
textura-țintă, iar fragment shaderul calculează valoarea unei celule din valorile vecinilor citite din textura
pasului anterior. O textură nu poate fi citită și scrisă în aceeași trecere, așa că fiecare câmp are două texturi
(**ping-pong**): se citește din una, se scrie în cealaltă, apoi se schimbă rolurile.

**Advecția semi-Lagrange.** În loc să „împingem” valorile înainte (instabil), ne întrebăm de unde a venit fluidul
care ajunge acum în celula **x**: din **x** − Δt·**u**(**x**). Citim acolo valoarea, cu interpolare biliniară (pe
care o face gratuit `texture()` cu filtrare liniară). Metoda nu explodează niciodată, dar netezește puțin (difuzie
numerică); un pas intermediar (Runge–Kutta 2) o reduce.

**Proiecția.** După advecție și forțe, viteza **w** are divergență. Orice câmp se poate scrie ca **w** = **u** + ∇p,
cu ∇·**u** = 0 (descompunerea Helmholtz–Hodge). Aplicând divergența: ∇²p = ∇·**w**, o ecuație Poisson. Se rezolvă
aproximativ cu iterații **Jacobi**: p<sub>nou</sub> = (p<sub>stânga</sub> + p<sub>dreapta</sub> + p<sub>jos</sub> +
p<sub>sus</sub> − div) / 4, de 20–40 de ori, câte o trecere fiecare. Apoi **u** = **w** − ∇p. La pereți (malul,
pietrele) viteza normală e 0, iar presiunea vecinului din perete se ia egală cu a celulei (derivata normală nulă).

**Vorticity confinement.** Advecția pe grilă estompează vârtejurile mici. Rotorul vitezei (ω = ∂v/∂x − ∂u/∂y) arată
unde se învârte fluidul; o forță perpendiculară pe gradientul lui |ω| readuce vârtejurile (Fedkiw, Stam și Jensen,
2001).

**Valurelele.** Separat de curgere, înălțimea suprafeței urmează ecuația undelor, discretizată tot pe grilă:
h<sub>nou</sub> = (suma celor 4 vecini) / 2 − h<sub>vechi</sub>, cu o amortizare mică. O picătură face o adâncitură;
normala apei se calculează din diferențele de înălțime dintre vecini.

**Apa.** Culoarea vine din fundul văzut prin apă (mai închis și mai verde-albăstrui cu adâncimea, legea
Beer–Lambert), cerneala de la suprafață și reflexia; ponderea reflexiei crește spre unghiuri razante (Fresnel,
aproximarea Schlick cu F<sub>0</sub> = 0.02).

## Rezultatul așteptat

![Proiect 22 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: iazul după câteva serii de picături, cu inelele de cerneală (suminagashi) împinse de
curenți, frunzele de arțar care plutesc, fumul care se ridică din vasul cu tămâie și podul roșu.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Advecția** (`advect.frag`): semi-Lagrange, pentru viteză și pentru cerneală, cu disipare; pe obstacole
   rezultatul e 0.
2. **Proiecția**: divergența (`divergence.frag`), iterațiile Jacobi pentru presiune (`pressure.frag` și bucla din
   `Fluid2D::Step`), scăderea gradientului (`gradient.frag`), cu pereții tratați corect.
3. **Injectarea cu mouse-ul**: punctul de pe apă de sub mouse (raza din cameră și planul y = 0), apoi pete
   gaussiene (`splat.frag`) de cerneală și de viteză în direcția tragerii; click = o picătură.
4. **Cerneala pe apă** (`water.frag`): culoarea și acoperirea din textura cernelii, reflexia cerului cu Fresnel.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele podului, felinarelor, copacilor și
foișorului pe pajiște și pe apă (din soare, noaptea din lună); sunetele: grădina, apa, picăturile, bambusul,
ploaia (deja în cod: se aud după ce funcționează simularea).

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Fum 3D pe un volum mic (*avansată*): aceeași metodă pe o grilă 3D, desenat cu ray marching.
- Obstacole desenate de utilizator: pietre puse sau scoase din iaz, care deviază curgerea.
- Picături care se întind în inele (suminagashi): surse în ecuația presiunii.
- Frunze sau bărci de hârtie purtate de curenți (viteza citită de pe GPU).
- Altele: reflexia planară a scenei, ploaia, cerneala pe o grilă mai fină decât viteza, post-procesare.

**Nota 10:** simularea în WebGPU compute (advecție, Jacobi, proiecție ca compute shadere pe texturi de stocare
sau buffere), cu apa desenată tot în WebGPU.

## Indicații

- Texturile simulării sunt RGBA16F cu filtrare liniară (WebGL2 o permite pentru half float); randarea în ele are
  nevoie de extensia `EXT_color_buffer_float` (Emscripten o activează). Viteza e în m/s, iar coordonatele
  texturii acoperă 16 m: în advecție, deplasarea în coordonate uv este Δt·**u** / 16.
- Ordinea contează: advecția vitezei, forțele, proiecția, apoi advecția cernelii cu viteza nouă. Fără proiecție
  cerneala „se adună” și dispare în puncte; cu prea puține iterații Jacobi fluidul pare elastic.
- Modurile de vizualizare (tasta V) arată viteza, presiunea și obstacolele: verificați fiecare pas separat
  (de exemplu, după proiecție presiunea trebuie să fie netedă, fără pătrățele).
- Pentru click: `ScreenRay(camera, ...)` dă raza; intersecția cu planul apei y = 0 este t = −o<sub>y</sub> /
  d<sub>y</sub>. Punctul (x, z) devine coordonata uv = (x, z) / 16 + 0.5.
- Pentru fumul 3D, WebGL2 nu poate randa într-o textură 3D întreagă într-o trecere: puneți feliile volumului una
  lângă alta într-o textură 2D (atlas) și calculați în shader celula 3D din `gl_FragCoord`. Interpolarea
  triliniară = două citiri biliniare (în feliile vecine) amestecate liniar.

## Resurse

- [Stable Fluids (Jos Stam, SIGGRAPH 1999)](https://pages.cs.wisc.edu/~chaol/data/cs777/stam-stable_fluids.pdf)
- [GPU Gems, cap. 38: Fast Fluid Dynamics Simulation on the GPU](https://developer.nvidia.com/gpugems/gpugems/part-vi-beyond-triangles/chapter-38-fast-fluid-dynamics-simulation-gpu)
- [GPU Gems 3, cap. 30: Real-Time Simulation and Rendering of 3D Fluids](https://developer.nvidia.com/gpugems/gpugems3/part-v-physics-simulation/chapter-30-real-time-simulation-and-rendering-3d-fluids)
- [Fluid Simulation for Computer Graphics (Bridson) – notițele de curs SIGGRAPH 2007](https://www.cs.ubc.ca/~rbridson/fluidsimulation/fluids_notes.pdf)
- [Suminagashi – Wikipedia](https://en.wikipedia.org/wiki/Suminagashi)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
