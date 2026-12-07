# Proiect 23 – Tur virtual WebXR: Biserica Neagră

**Scop:** un tur virtual prin interiorul Bisericii Negre din Brașov, care se poate vizita în browser (cu tastatura
și mouse-ul) și într-o cască VR, prin WebXR. Vizitatorul merge printre bănci și stâlpi, se teleportează cu un arc,
iar în cască vede scena în stereo, desenată separat pentru fiecare ochi. Ca extinderi: puncte de interes cu
panouri de text, obiecte care se apucă și se aruncă cu controlerele, razele de lumină care intră pe ferestre.

**Laboratoare pe care se sprijină:** lab05–06 (texturi), lab07 (shadere), lab08 (cameră, cer), lab09 (OBJ,
iluminare), lab10 (UBO, mai multe lumini), lab12 (FBO, post-procesare), lab13–14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/` conține:

- **Biserica** (simplificată, proporții aproximative): hala gotică cu trei nave de aceeași înălțime (30 × 48 m),
  cei zece stâlpi octogonali, bolțile în cruce cu nervuri, ferestrele în arc frânt cu vitralii, corul cu absida și
  altarul, galeriile (emporele) pe care atârnă covoarele anatoliene, orga de pe galeria de vest, băncile, amvonul,
  cristelnița, candelabrele. Pozițiile vin din `assets/plasare.txt`.
- **Lumina**: soarele intră pe ferestre (direcția lui depinde de oră, sudul este +X), lumânările candelabrelor,
  două spoturi (altarul, orga); cerul cu nori se vede prin geamuri.
- **Legătura cu WebXR** (`WebXR.h`, `WebXR.cpp`): butonul „Intră în VR”, sesiunea `immersive-vr`, contextul WebGL
  făcut compatibil cu casca, framebuffer-ul `XRWebGLLayer` (legat din C++ cu `glBindFramebuffer`), pozele
  ochilor, capului și controlerelor scrise la fiecare cadru în memoria WebAssembly și funcția C++ `XrFrame`.
- **Desenarea unei liste de vederi** (`RenderViews`): scena desenată pentru fiecare vedere (matricea de vedere,
  proiecția și viewport-ul ei) în același framebuffer; previzualizarea stereo fără cască (`?stereo=1`).
- **Interacțiunea pe desktop**: mersul (WASD, click dreapta + mouse), arcul de teleportare (spațiu ținut apăsat),
  apucarea cărților și sfeșnicelor (E), punctele de interes (click pe marcajul auriu deschide panoul cu text).
- **Interfața și sunetul**: ora, orga (un coral, sunet 3D de pe galerie), ambianța, pașii, clopotul, sunetele
  teleportării și ale obiectelor.

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (geometrie construită din cod, texturi și
covoare desenate cu PIL, panourile cu text scrise cu fontul DejaVu). Sunetele din `assets/sunete/` sunt generate de
`python tools/sound_kit.py p23_webxr`. `test_webxr.js` rulează aplicația cu un dispozitiv WebXR simulat (fără
cască), cu Playwright.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p23_webxr`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p23_webxr` și `emrun build/web/bin/p23_webxr.html`.
3. Lucrați în `proiecte/p23_webxr/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.
4. **Fără cască:** instalați în Chrome extensia **Immersive Web Emulator** (Meta). În DevTools apare tab-ul
   „WebXR”, cu o cască și două controlere pe care le mutați cu mouse-ul; butonul „Intră în VR” devine activ.
   **Cu cască** (Meta Quest): WebXR cere HTTPS sau `localhost`. Cu casca legată prin cablu, `adb reverse tcp:8000
   tcp:8000` face ca `http://localhost:8000` din browserul căștii să ajungă la serverul de pe calculator.

## Noțiuni teoretice

**WebXR.** API-ul browserului pentru realitate virtuală și augmentată. Aplicația cere o sesiune
(`navigator.xr.requestSession("immersive-vr")`, doar după un click), creează un `XRWebGLLayer` pe contextul ei
WebGL și, la fiecare cadru al căștii (`session.requestAnimationFrame`, cu frecvența ecranului căștii: 72–120 Hz),
primește **poza** capului și, pentru fiecare ochi, o matrice de vedere, o matrice de proiecție și un viewport.
Imaginile celor doi ochi se desenează una lângă alta în framebuffer-ul layer-ului. Pozele sunt date într-un
**spațiu de referință** (`local-floor`: originea pe podea, unde stătea utilizatorul la pornire), în metri.

**WebXR din C++.** Emscripten nu are o interfață pentru WebXR, așa că legătura se face cu `EM_JS` (funcții
JavaScript scrise în fișierul C++): JavaScript scrie matricile (`Float32Array`, pe coloane, ca în GLM) direct în
memoria WebAssembly (`HEAPF32`) și apelează o funcție C++ exportată (`EMSCRIPTEN_KEEPALIVE`). Framebuffer-ul
layer-ului este un obiect WebGL; ca să-l lege codul C++ cu `glBindFramebuffer`, e pus în tabela de obiecte GL a
Emscripten (`GL.framebuffers`), sub un id nou.

**Stereo.** Fiecare ochi are poziția lui (la ~32 mm de mijloc) și o proiecție **asimetrică** (frustum-ul nu e
centrat pe axa privirii, nasul acoperă o parte). De aceea nu se calculează nimic „de mână”: se folosesc exact
matricile date de cască, altfel imaginea obosește ochii. Lucrurile care nu depind de ochi (harta de umbre,
animațiile, fizica) se calculează o singură dată pe cadru.

**Rig-ul.** Utilizatorul se mișcă fizic în cameră (spațiul de referință), dar și virtual, prin teleportare și
rotire. Transformarea **rig** duce din spațiul de referință în lumea scenei: poza capului în lume = rig · cap,
vederea în lume = vedere · rig⁻¹. Teleportarea înmulțește rig-ul la stânga cu o translație orizontală (astfel încât
capul, nu originea camerei, ajunge deasupra țintei); rotirea în trepte se face în jurul capului:
T(cap) · R<sub>y</sub>(±30°) · T(−cap) · rig.

**Teleportarea cu arc.** Rotirea și deplasarea continuă a imaginii, fără ca urechea internă să simtă mișcarea,
provoacă rău de mișcare (*cybersickness*); de aceea în VR se folosesc saltul instantaneu și rotirea în trepte. Ținta
se alege cu o parabolă (aruncarea oblică din controler: **p** += **v**·Δt, v<sub>y</sub> −= g·Δt) până la
intersecția cu podeaua; arcul permite și ținte mai sus sau după obstacole mici și se oprește în ziduri și boltă.
Ținta este validă doar pe podea liberă (verde), altfel arcul e roșu.

**Coliziunile.** Utilizatorul e un cerc cu raza de 30 cm în planul podelei. Obstacolele sunt cercuri (stâlpii) și
dreptunghiuri (băncile): punctul cel mai apropiat din dreptunghi este `clamp(p, min, max)`; dacă distanța până la el
este sub rază, utilizatorul este împins în afară pe direcția respectivă. Dacă poziția nouă iese din biserică,
se încearcă separat doar mișcarea pe X și doar pe Z: utilizatorul „alunecă” de-a lungul zidului.

## Rezultatul așteptat

![Proiect 23 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: nava centrală spre cor, cu lumina soarelui pe stâlpi, covoarele de pe galerii și panoul
cristelniței deschis la apropiere.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Mersul cu coliziuni** (`Obstacles::PushOut`, `Obstacles::Move`): utilizatorul nu trece prin stâlpi, bănci și
   ziduri și alunecă de-a lungul lor.
2. **Arcul de teleportare** (`ComputeArc`): parabola, intersecția cu podeaua, ținta validă sau nu (verde/roșu); pe
   desktop cu spațiu, în VR cu joystick-ul înainte.
3. **Imaginea din cască** (`XrFrame`): câte o vedere pentru fiecare ochi, cu matricile date de WebXR și rig-ul;
   aplicația rulează și în browser normal, și în cască (sau în emulator).
4. **Deplasarea în VR** (`UpdateHand`): teleportarea mută rig-ul astfel încât capul ajunge deasupra țintei; rotirea
   în trepte de 30° în jurul capului.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele soarelui, care intră doar pe ferestre
(petele de lumină de pe podea și stâlpi), o singură hartă de umbre pentru ambii ochi; sunetele: orga, ambianța,
pașii, clopotul, teleportarea (deja în cod).

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Puncte de interes cu text: panouri care se deschid la apropiere și privire, întoarse spre vizitator; în VR,
  deschise cu raza controlerului (picking cu rază).
- Obiecte apucabile cu controlerele (*avansată*): cărțile și sfeșnicele urmează mâna și pot fi aruncate (viteza
  mâinii la eliberare), apoi cad pe bănci, pe altar sau pe podea.
- Razele de lumină în aerul cu praf (*avansată*): ray marching prin harta de umbre, post-procesare.
- Ghid audio (narațiune la fiecare punct), tur automat pe o spline, noaptea (doar lumânările), harta bisericii pe
  încheietura mâinii în VR, mâinile urmărite (*hand tracking*).

**Nota 10:** randarea în WebGPU (`navigator.xr` cu `XRGPUBinding` este încă experimental: e acceptată și varianta
WebGPU doar pe desktop, cu previzualizarea stereo).

## Indicații

- Testați întâi pe desktop cu `?stereo=1`: aceeași funcție `RenderViews` desenează cei doi ochi alăturați. Apoi
  emulatorul: dacă imaginea „se mișcă” odată cu capul, ați inversat ordinea înmulțirilor (`view · rig⁻¹`, nu
  `rig⁻¹ · view`). Poziția ochiului în lume este translația inversei matricei de vedere.
- În VR nu se desenează nimic în bucla obișnuită a paginii (`OnRender` iese imediat): cadrele vin de la cască, prin
  `XrFrame`. Ce depinde doar de cadru (fizica, punctele de interes, harta de umbre) se face o singură dată, înainte
  de bucla peste ochi.
- Framebuffer-ul căștii are deja dimensiunea lui: `glViewport` pentru fiecare ochi, cu viewport-ul dat de WebXR.
  Nu folosiți `Width()`/`Height()` (sunt ale canvas-ului).
- Arcul: cu viteza de 9 m/s și pasul de 25 ms, câteva sute de puncte sunt destule; desenați doar unul din două. O
  țintă la mai puțin de 40 cm de un obstacol nu e validă (utilizatorul ar ajunge în bancă).
- Jumătatea de joystick: considerați „apăsat” peste 0,6–0,7 și „eliberat” sub 0,3 (histerezis), altfel rotirea se
  repetă la fiecare cadru.

## Resurse

- [WebXR Device API (W3C)](https://www.w3.org/TR/webxr/) și [MDN: WebXR Device API](https://developer.mozilla.org/en-US/docs/Web/API/WebXR_Device_API)
- [Immersive Web: exemple WebXR](https://immersive-web.github.io/webxr-samples/)
- [Immersive Web Emulator (Meta, GitHub)](https://github.com/meta-quest/immersive-web-emulator)
- [Emscripten: EM_JS și apelarea C++ din JavaScript](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html)
- [GPU Gems 3, cap. 13: Volumetric Light Scattering as a Post-Process](https://developer.nvidia.com/gpugems/gpugems3/part-ii-light-and-shadows/chapter-13-volumetric-light-scattering-post-process)
- [Biserica Neagră – Wikipedia](https://ro.wikipedia.org/wiki/Biserica_Neagr%C4%83)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
