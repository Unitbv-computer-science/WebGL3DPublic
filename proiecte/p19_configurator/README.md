# Proiect 19 – Configurator 3D de produs: un SUV compact

**Scop:** un configurator 3D, ca pe site-urile producătorilor de mașini: un SUV compact într-un showroom, pe un
platou rotativ, la care utilizatorul alege culoarea și tipul vopselei, jantele, etrierele, plafonul, tapițeria și
opțiunile, vede prețul, rotește camera în jurul mașinii și deschide ușile, capota și haionul cu un click. Ca
extinderi: materiale PBR cu environment map, captura descărcabilă, linkul care păstrează configurația în adresă și
folosirea pe telefon (touch).

**Laboratoare pe care se sprijină:** lab05–06 (texturi), lab07 (shadere), lab08 (cameră, cubemap), lab09 (OBJ,
iluminare), lab10 (UBO), lab12 (FBO, post-procesare), lab13–14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` și `starter/shaders/` conțin:

- **Mașina**, încărcată pe piese: caroseria (partea fixă), cele 4 uși, capota, haionul, interiorul (bordul,
  scaunele, podeaua, portbagajul), compartimentul motorului, volanul, anvelopa, cele 3 modele de jante, discul de
  frână cu etrierul, barele de plafon. Piesele mobile au originea în balama; constantele `kHinge...` dau balamalele
  în coordonatele mașinii.
- **Shaderul mașinii** (`car.vert`, `car.frag`, iluminare Blinn-Phong): atlasul de culori `masina.png` și atlasul
  de materiale `material.png`, care spune pentru fiecare texel ce culoare aleasă primește (vopseaua, janta,
  etrierul, tapițeria), cât e de metalic, de lucios și dacă luminează (farurile, stopurile). Geamurile se desenează
  într-o a doua trecere, transparente.
- **Showroom-ul** (pereți, vitrina, tavanul cu panouri luminoase, podeaua cu gresie, platoul rotativ cu bandă LED,
  spoturile din tavan) și **scena de exterior** (pavaj, copaci, stâlpi de iluminat, cerul cu nori), ziua și noaptea.
- **Interfața**: paleta de culori, tipul vopselei, jantele și culoarea lor, etrierele, plafonul, tapițeria, barele,
  prețul estimativ, căsuțele pentru uși, farurile, motorul, bracarea roților, scena, vederile camerei.
- **Animația** de deschidere a pieselor (de la 0 la 1, cu `smoothstep`) și **sunetul**: ușile (zăvorul și
  bufnitura la închidere), capota, haionul (amortizoarele), demarorul și motorul la ralanti, click-urile din
  interfață, ambianța din showroom și cea de afară.

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (model propriu, fără sigle sau mărci).
Caroseria e construită din secțiuni transversale (loft): lateralele cu arcadele roților, umerii, capota, habitaclul
cu geamurile și stâlpii, parbrizul, luneta; apoi farurile, grila, stopurile și numărul ca „abțibilduri” lipite de
suprafață. Showroom-ul, platoul, pavajul și copacii sunt tot generați. Sunetele din `assets/sunete/` sunt generate
de `python tools/sound_kit.py p19_configurator`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p19_configurator`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p19_configurator` și `emrun build/web/bin/p19_configurator.html`.
3. Lucrați în `proiecte/p19_configurator/starter/` (și în `starter/shaders/`). Locurile de completat sunt marcate cu
   `TODO (cerinta N)`.

## Noțiuni teoretice

**Piese cu originea în balama.** O ușă se rotește în jurul axei verticale care trece prin balama. Dacă modelul ușii
are originea chiar în balama, transformarea e simplă: `translate(mașina, balama) * rotate(unghi, axa)`. Pe partea
stângă unghiul are semn opus, ca ușa să se deschidă spre exterior. Capota și haionul se rotesc în jurul axei X a
mașinii (balamaua capotei e lângă parbriz, a haionului la plafon).

**Camera orbitală.** Poziția camerei e dată de două unghiuri (în jurul mașinii și deasupra ei) și o distanță
(coordonate sferice), cu privirea spre centrul mașinii. Tragerea cu mouse-ul schimbă unghiurile-țintă, rotița
distanța; valorile curente se apropie de ținte cu un factor 1 − e<sup>−k·Δt</sup>, ceea ce dă inerția.

**Click pe o piesă (ray picking).** Pixelul de sub mouse dă o rază din cameră. Adusă în spațiul piesei (cu inversa
matricei ei), raza se intersectează cu cutia piesei (metoda „slab”: pe fiecare axă raza e în cutie între două valori
t; intersecția celor trei intervale, dacă nu e vidă, dă punctul de intrare). Câștigă piesa cea mai apropiată.
Varianta exactă (extindere): fiecare piesă se desenează într-un FBO cu culoarea = id-ul ei și se citește pixelul.

**Atlasul de materiale.** O singură textură spune shaderului, pentru fiecare texel, ce fel de suprafață este:
canalul B arată dacă primește culoarea vopselei, a jantei, a etrierului sau a tapițeriei; R și G dau cât de metalic
și de rugos este materialul; A, dacă luminează. Așa, schimbarea culorii e doar un uniform.

**PBR și environment map** (extindere). Lumina reflectată se calculează cu un model fizic (Cook-Torrance): o
distribuție a microfațetelor (GGX) care depinde de rugozitate, termenul de umbrire geometrică și Fresnel (reflexia
crește spre unghiuri razante). Lumina din jur vine dintr-un cubemap al scenei: suprafețele netede reflectă imaginea
clară (nivelul 0 de mip), cele rugoase o versiune neclară (nivelurile mici). Vopseaua de mașină are două straturi:
baza colorată și lacul transparent și lucios de deasupra.

## Rezultatul așteptat

![Proiect 19 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: SUV-ul roșu metalizat cu plafonul negru pe platoul din showroom, cu ușile din dreapta
deschise și farurile aprinse; în platou se reflectă mașina.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Camera orbitală** în jurul mașinii, cu mouse-ul (tragere și rotiță), cu inerție.
2. **Culoarea** schimbată din interfață (paleta și orice culoare), plus culoarea jantelor, a etrierelor și a
   tapițeriei.
3. **Jantele**: modelul ales în interfață, așezat corect pe cele 4 roți (cele din stânga întoarse, cele din față
   bracate).
4. **Deschiderea ușilor prin click** (și a capotei și haionului), cu animație.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbra mașinii pe platou (și a ușilor deschise),
din lumina principală a showroom-ului; sunetele: ușile, capota, haionul, motorul, interfața, ambianța.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- PBR cu environment map (*avansată*).
- Screenshot descărcabil (PNG).
- Link care salvează configurația în URL (și o încarcă la deschidere).
- Funcționează pe telefon (touch: rotire, zoom cu două degete, click).
- Altele: reflexia în platou, scena de exterior zi/noapte cu farurile aprinse, vederea din interior, prețul.

**Nota 10:** desenarea mașinii în WebGPU (cu PBR și umbre), pe lângă varianta WebGL2.

## Indicații

- Dezactivați eliminarea fețelor din spate (`GL_CULL_FACE`) pentru mașină: cu ușile deschise se văd fețele
  interioare ale tablei. În shader, `gl_FrontFacing` spune care față se vede: cea din spate se colorează închis,
  ca o căptușeală.
- Geamurile se desenează după piesele opace, cu blending și fără scriere în buffer-ul de adâncime.
- Ca să deosebiți un click de o tragere a camerei, comparați poziția mouse-ului de la apăsare cu cea de la
  eliberare (câțiva pixeli).
- Pentru captură (extindere), `canvas.toDataURL()` trebuie apelat în același cadru, imediat după randare
  (contextul WebGL nu păstrează imaginea între cadre), dintr-o funcție `EM_JS`.
- Linkul: `history.replaceState(null, "", "#" + config)` schimbă adresa fără să reîncarce pagina; la pornire,
  `window.location.hash` dă configurația.

## Resurse

- [Physically Based Rendering – LearnOpenGL](https://learnopengl.com/PBR/Theory) și [IBL – Specular](https://learnopengl.com/PBR/IBL/Specular-IBL)
- [Real Shading in Unreal Engine 4 (Karis, 2013)](https://cdn2.unrealengine.com/Resources/files/2013SiggraphPresentationsNotes-26915738.pdf)
- [Ray–box intersection (slab method)](https://en.wikipedia.org/wiki/Slab_method)
- [Emscripten: interacțiunea cu JavaScript (EM_JS)](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
