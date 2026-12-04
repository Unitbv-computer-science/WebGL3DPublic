# Teme de proiect

Proiectul de semestru este o scenă 3D interactivă care rulează în browser, scrisă în C++ și compilată cu
Emscripten în WebAssembly. Lista conține 24 de teme; în fiecare an se extrag aleator 8 dintre ele, iar la
fiecare temă extrasă lucrează studenți din 3 grupe diferite. Temele extrase și scheletul lor de pornire
se publică în acest repository la începutul proiectului.

## Organizare

| Săptămâna | Etapa |
| --- | --- |
| 5 | Propunerea echipei: tema, membrii, extinderile alese |
| 10 | Demo parțial: cerințele minime funcționează |
| 14 | Predarea și prezentarea proiectului |

- **Cod:** porniți din `engine/` al cursului (`webgl3d::Application`); shadere GLSL ES 3.00 sau WGSL.
- **Tehnici:** pe lângă cerințele minime, proiectul folosește cel puțin două tehnici din a doua jumătate a
  cursului (instancing, UBO, transform feedback, framebuffere, WebGPU).
- **Predare:** repository Git + pagină publicată (GitHub Pages sau itch.io), un README cu comenzile și
  tastele, un video de 1–2 minute.
- **Prezentare:** demo live în browser, din link; fiecare membru explică o parte din cod.
- **Asset-uri:** doar cu licență liberă (CC0, CC-BY), cu sursa trecută în README; dimensiunea totală a
  paginii ≤ 100 MB. Temele inspirate din filme (5, 6, 7, 15) folosesc modele proprii sau CC0, fără
  asset-uri extrase din jocuri sau filme.
- **Performanță:** ≥ 30 FPS pe un laptop cu GPU integrat, cu contorul de FPS afișat pe ecran.

## Cerințe comune și punctaj

Cerințe minime comune (toate temele):

1. Build cu CMake + Emscripten; pagina rulează în Chrome și Firefox fără erori în consolă.
2. Cameră liberă (WASD + mouse, pointer lock) și cel puțin un mod de cameră legat de obiectul principal
   (cockpit sau third-person).
3. Iluminare Phong cu o lumină direcțională și cel puțin o lumină punctuală sau spot, transmise prin UBO.
4. Cel puțin un model OBJ texturat și un skybox (cubemap).
5. Redimensionarea canvas-ului la fereastră și un HUD minimal (FPS, comenzi).

| Nivel | Ce se cere | Nota |
| --- | --- | --- |
| Minim | Cerințele comune + minimul temei | 5 |
| Bun | + 2 extinderi din lista temei | 7 |
| Foarte bun | + 4 extinderi, dintre care una din „tehnici avansate” (umbre, post-procesare, transform feedback, picking) | 9 |
| Excelent | + portarea scenei (sau a unei părți din ea) în WebGPU | 10 |
| Bonus | Mod comparativ WebGL2 vs WebGPU cu măsurători de FPS, sau date reale încărcate dintr-un API public | +1 |

## Temele reluate din SMMG3D

Fiecare temă păstrează ideea din SMMG3D și adaugă o tehnică din acest curs; în paranteze sunt
laboratoarele pe care se sprijină.

### 1. Zbor peste Carpați: decolare, survol și aterizare

- **Minim:** aeroport cu pistă, turn și hangare; relief SRTM (zona Brașov–Ghimbav); avion cu fizică
  simplificată (portanță, tracțiune, gravitație); decolare și aterizare detectate.
- **Extinderi:** ciclu zi–noapte cu lumini de pistă (UBO cu 32+ lumini punctuale); nori volumetrici sau
  billboard instanțiat; fum de motor cu transform feedback; instrumente de bord (altimetru, busolă,
  orizont artificial) desenate în HUD; minimap randat în framebuffer.
- **Tehnici:** teren cu LOD pe chunk-uri, instancing, UBO, transform feedback, FBO (lab07, lab10–lab12).

### 2. Explorator de relief SRTM cu hartă hipsometrică

- **Minim:** încărcare tile SRTM (.hgt), colorare după elevație (albastru, verde, galben, maro, alb) în
  fragment shader; camera nu coboară sub teren (interpolare biliniară a înălțimii).
- **Extinderi:** curbe de nivel desenate în shader; profil de altitudine între două puncte alese cu
  mouse-ul (picking pe teren); exagerare verticală reglabilă din ImGui; umbre de relief (hillshade)
  calculate într-un pas FBO; încărcarea altor zone prin drag & drop de fișier .hgt.
- **Tehnici:** heightmap ca textură, normale din derivate, picking, FBO (lab05, lab09, lab12).

### 3. Submarin: suprafață, adânc și sonar

- **Minim:** apă animată în vertex shader, submarin care navighează la suprafață și se scufundă; ceață și
  culoare care se schimbă cu adâncimea; zi și noapte.
- **Extinderi:** reflexie și refracție cu două FBO-uri; caustice pe fundul mării; bule cu transform
  feedback; ecran de sonar (vedere de sus randată în textură); far al submarinului ca lumină spot.
- **Tehnici:** FBO, transform feedback, spot light, post-procesare subacvatică (lab10–lab12).

### 4. Tâmpa și Postăvaru în 3D, cu imagine satelitară

- **Minim:** relief SRTM pentru Brașov cu ortofoto aplicată ca textură (sursă liberă: Sentinel-2 sau
  ortofoto ANCPI, nu capturi Google Earth); coliziune cu terenul.
- **Extinderi:** trasee turistice încărcate din GPX, desenate pe relief; telegondola din Poiana Brașov
  animată; literele „BRAȘOV” de pe Tâmpa ca model iluminat noaptea; texturi pe niveluri de detaliu
  (mipmaps, atlas de tile-uri).
- **Tehnici:** texturi mari, mipmaps, atlas, linii 3D (lab05, lab06, lab08).

### 5. Bătălie spațială (inspirată din Star Wars)

- **Minim:** navă controlată de jucător, câmp de asteroizi instanțiat (10 000+), planetă cu atmosferă,
  lasere.
- **Extinderi:** bloom pe lasere și motoare; explozii cu particule pe GPU; salt în hiperspațiu ca efect de
  post-procesare (motion blur radial); ochirea și selectarea țintei prin picking; nave inamice cu AI simplu.
- **Tehnici:** instancing, bloom, transform feedback, picking (lab07, lab11, lab12).

### 6. Oceanul Titanicului: valuri și aisberg

- **Minim:** ocean cu valuri Gerstner în vertex shader, pachebot și aisberg care plutesc pe valuri
  (poziția calculată pe CPU din aceeași formulă); cer de noapte.
- **Extinderi:** spumă la contactul cu nava; lumini în hublouri (instancing de lumini); ceață; scufundare
  animată cu camera sub apă; ocean FFT calculat în WebGPU compute.
- **Tehnici:** vertex animation, instancing, UBO, compute (lab07, lab10, lab14).

### 7. Drumul spre Mordor (inspirat din Stăpânul Inelelor)

- **Minim:** teren procedural (noise în shader) cu munți, pădure instanțiată, un sat cu case de hobbiți,
  drum parcurs de personaj în third-person.
- **Extinderi:** vulcan cu lavă animată și particule de cenușă; ceață volumetrică falsă (post-procesare cu
  depth buffer); turn cu „ochi” care urmărește camera și emite lumină spot; tranziție între zone cu
  culori diferite (color grading în FBO).
- **Tehnici:** teren procedural, instancing, depth în FBO, post-procesare (lab07, lab11, lab12).

### 8. Oraș explorabil: Piața Sfatului sau Palatul Parlamentului

- **Minim:** clădiri modelate din amprentele OpenStreetMap (extrudare de poligoane), clădirea principală
  detaliată, coliziune cu pereții; zi și noapte cu iluminat stradal.
- **Extinderi:** informații la click pe clădire (picking + panou ImGui cu numele din OSM); trafic de mașini
  instanțiat pe străzi; tur ghidat pe o curbă spline; umbre (shadow map).
- **Tehnici:** generare de geometrie din date, picking, instancing, shadow mapping (lab04, lab07, lab12).

### 9. Aeroportul Otopeni: turn de control și trafic

- **Minim:** pistele, terminalul, turnul și hangarele; avioane care rulează pe taxiway pe trasee
  predefinite; vedere din turn.
- **Extinderi:** ecran radar în turn (randare de sus în textură, afișată pe un monitor din scenă); balize
  de pistă clipitoare (sute de lumini prin instancing); selectarea unui avion cu click și urmărirea lui;
  vreme (ploaie cu particule, ceață).
- **Tehnici:** render-to-texture pe un obiect din scenă, instancing, picking, particule (lab07, lab11, lab12).

### 10. Trenul București–Brașov, cu pupitrul mecanicului

- **Minim:** cale ferată pe o curbă spline peste relief SRTM (Valea Prahovei), tren cu vagoane care
  urmează curba, cameră în vagon, în cabină și din exterior.
- **Extinderi:** pupitru interactiv (manete, vitezometru, frână cu click pe 3D, prin picking); geam de
  vagon cu ploaie și reflexii (FBO); tunel cu iluminare spot; gări cu panouri de afișaj; peisaj cu brazi
  instanțiați pe toată valea.
- **Tehnici:** spline, instancing, picking, FBO (lab07, lab08, lab12).

### 11. Muzeu virtual: Antipa sau grădina zoologică

- **Minim:** săli cu exponate (dinozauri, păsări) pe socluri, iluminare spot pe fiecare exponat, plăcuțe
  informative.
- **Extinderi:** click pe exponat pentru detalii și rotire în vitrină (picking); animale animate prin
  skinning simplu sau morph targets; ghid audio (Web Audio din Emscripten); sală de diorame cu fundal
  pictat și paralaxă.
- **Tehnici:** multe lumini spot în UBO, picking, animație de vârfuri (lab09, lab10, lab12).

### 12. Acvariu viu

- **Minim:** acvariu cu sticlă transparentă, plante care se mișcă în vertex shader, pietre, bule de aer,
  cel puțin 20 de pești.
- **Extinderi:** banc de pești (boids) cu 1 000+ indivizi pe GPU (transform feedback sau WebGPU compute);
  caustice proiectate pe fund; hrănirea peștilor la click; refracția sticlei în post-procesare.
- **Tehnici:** transparență, transform feedback/compute, instancing (lab07, lab08, lab11, lab14).

### 13. Drumul Bran–Fundata: relief SRTM și vreme

- **Minim:** relief SRTM pentru culoarul Rucăr–Bran, castelul Bran ca model, drumul DN73 ca spline
  parcurs cu mașina; coliziune cu terenul.
- **Extinderi:** anotimpuri comutabile (zăpadă după altitudine și pantă, calculată în shader); ninsoare
  cu particule pe GPU; ceață de vale (după altitudine); vegetație instanțiată după pantă și altitudine.
- **Tehnici:** teren SRTM, shader cu reguli pe altitudine/pantă, particule, instancing (lab07, lab09, lab11).

### 14. Poligon de tancuri și elicoptere

- **Minim:** teren cu obstacole, tanc controlabil (șenile, turelă, țeavă în ierarhie), un elicopter cu
  rotor animat care patrulează; zi și noapte.
- **Extinderi:** proiectile și explozii cu transform feedback; urme de șenile desenate într-o textură
  persistentă (FBO acumulativ); vedere termică sau de noapte (post-procesare); umbre; ținte selectabile
  prin picking.
- **Tehnici:** ierarhii de transformări, FBO persistent, post-procesare, particule (lab08, lab11, lab12).

### 15. Oraș de jucărie în stil pastel (tema Barbie Land)

- **Minim:** oraș stilizat cu case, mașini și parc, generat procedural pe o grilă; paletă de culori
  pastel; personaj controlabil.
- **Extinderi:** toon shading cu contur (outline prin detecție de margini în post-procesare); editor de
  oraș (plasare de case cu click pe grilă, prin picking); sclipici cu bloom; mod tilt-shift (blur după
  adâncime).
- **Tehnici:** toon shading, edge detection, bloom, picking (lab10, lab12).

### 16. Pompei înainte și după erupție

- **Minim:** cartier antic (forum, temple, coloane instanțiate, case), Vezuviul în fundal; tur liber.
- **Extinderi:** comutare „anul 79” și „azi” (ruine) cu un slider care amestecă texturile; erupția cu nor
  de cenușă și piroclaste (particule pe GPU); ceas solar cu umbre reale; pânză de vânt pe tarabe
  (animație de vârfuri).
- **Tehnici:** instancing, multitexturare, particule, shadow map (lab05, lab07, lab11).

### 17. Karting la Prejmer

- **Minim:** traseul (preluat din OSM sau desenat ca spline) cu borduri și parapete, kart cu fizică simplă
  (accelerare, frânare, viraj, derapaj), camera din kart cu volan și bord vizibil.
- **Extinderi:** cronometrare pe tururi, cu „fantoma” celui mai bun tur; oglinzi retrovizoare
  (render-to-texture); urme de cauciuc și fum; adversari AI pe spline; control cu gamepad (Gamepad API din
  Emscripten).
- **Tehnici:** spline, render-to-texture, particule, input web (lab08, lab11, lab12).

### 18. Glob interactiv: țări, capitale și relief

- **Minim:** sferă texturată (Natural Earth: ape, continente, granițe), relief prin normal map sau
  displacement, nume de capitale ca text 3D sau billboard; rotire și zoom cu mouse-ul.
- **Extinderi:** click pe țară pentru a o evidenția și a afișa date (picking prin textură de ID-uri); linia
  zi–noapte cu luminile orașelor pe partea întunecată; atmosferă (scattering simplificat); zboruri animate
  pe arce mari între capitale; date reale încărcate dintr-un API public (cutremure USGS, ISS live).
- **Tehnici:** sferă UV, normal mapping, picking cu ID-uri, fetch din Emscripten (lab05, lab09, lab12).

## Teme noi, specifice web și WebGPU

Aceste teme folosesc ce oferă browserul: rețea, VR, compute pe GPU.

### 19. Configurator 3D de produs (mașină Dacia sau mobilă)

- **Minim:** model în showroom, schimbarea culorii și a jantelor din interfață, cameră orbitală,
  deschiderea ușilor prin click.
- **Extinderi:** PBR cu environment map; screenshot descărcabil; link care salvează configurația în URL;
  funcționează pe telefon (touch).
- **Tehnici:** PBR, cubemap, picking, interop C++–JavaScript.

### 20. Mini-joc multiplayer în arenă

- **Minim:** 2–4 jucători în aceeași arenă 3D, sincronizați prin WebSocket (server Node minimal, scris de
  echipă); interpolarea pozițiilor.
- **Extinderi:** proiectile și scor; nume deasupra jucătorilor; spectator cu cameră liberă; lobby.
- **Tehnici:** Emscripten WebSocket API, instancing, HUD.

### 21. Galaxie cu 1 milion de stele în WebGPU

- **Minim:** simulare N-body sau de particule în compute shader WGSL, randare ca puncte cu blending aditiv.
- **Extinderi:** coliziunea a două galaxii; comparație de FPS cu varianta WebGL2 cu transform feedback;
  bloom; parametri live din ImGui.
- **Tehnici:** WebGPU compute, storage buffers, transform feedback (lab11, lab13, lab14).

### 22. Simulare de fluid sau fum pe GPU

- **Minim:** fluid 2D (stable fluids) pe texturi ping-pong, injectare de vopsea cu mouse-ul.
- **Extinderi:** fum 3D pe un volum mic; obstacole desenate de utilizator; portare în WebGPU compute.
- **Tehnici:** FBO ping-pong, render-to-texture, compute (lab12, lab14).

### 23. Tur virtual în WebXR (Aula UnitBv sau Biserica Neagră)

- **Minim:** interior modelat, vizitare cu teleportare; rulează în browser normal și în cască VR prin WebXR.
- **Extinderi:** randare stereo corectă pentru fiecare ochi; obiecte apucabile cu controlerele; puncte de
  interes cu text.
- **Tehnici:** WebXR din Emscripten, două proiecții pe cadru, picking cu rază.

### 24. Planetariu și Sistemul Solar la scară

- **Minim:** planete cu texturi NASA (domeniu public), orbite Kepler, timp accelerat; cer cu stelele reale
  din catalogul Hipparcos (mii de puncte instanțiate).
- **Extinderi:** constelații desenate și numite; vederea de pe Pământ, din Brașov, pentru data și ora
  curentă; inelele lui Saturn cu transparență; logarithmic depth pentru distanțe mari.
- **Tehnici:** instancing, transparență, precizia adâncimii, ierarhii (lab07, lab08).

## Dificultate și date externe

Dificultatea este estimată pentru o echipă de 2 studenți.

| Temă | Dificultate | Tehnica-cheie | Date externe |
| --- | --- | --- | --- |
| 1. Zbor peste Carpați | ridicată | teren LOD + fizică de zbor | SRTM |
| 2. Explorator SRTM | medie | heightmap în shader | SRTM |
| 3. Submarin | ridicată | reflexie/refracție FBO | – |
| 4. Tâmpa și Postăvaru | medie | texturi mari, mipmaps | SRTM, Sentinel-2, GPX |
| 5. Bătălie spațială | medie | instancing + bloom | – |
| 6. Titanic | medie | valuri Gerstner | – |
| 7. Drumul spre Mordor | medie | teren procedural | – |
| 8. Oraș explorabil | ridicată | geometrie din OSM | OpenStreetMap |
| 9. Otopeni | medie | render-to-texture în scenă | OpenStreetMap |
| 10. Trenul | ridicată | spline + pupitru interactiv | SRTM |
| 11. Muzeu | ușoară | multe lumini spot în UBO | – |
| 12. Acvariu | medie | boids pe GPU | – |
| 13. Bran–Fundata | medie | reguli de altitudine/pantă | SRTM |
| 14. Tancuri | medie | ierarhii + FBO persistent | – |
| 15. Oraș pastel | ușoară | toon shading + contur | – |
| 16. Pompei | medie | multitexturare + particule | – |
| 17. Karting Prejmer | medie | fizică kart + oglinzi | OpenStreetMap |
| 18. Glob | ușoară | picking cu textură de ID-uri | Natural Earth |
| 19. Configurator | ușoară | PBR + interfață | – |
| 20. Multiplayer | ridicată | WebSocket | – |
| 21. Galaxie WebGPU | ridicată | compute WGSL | – |
| 22. Fluid pe GPU | ridicată | FBO ping-pong | – |
| 23. Tur WebXR | ridicată | randare stereo | – |
| 24. Planetariu | medie | instancing + adâncime logaritmică | NASA, Hipparcos |

## Surse de date și asset-uri

Toate sursele de mai jos au licență liberă; treceți sursa fiecărui fișier în README-ul proiectului.

- Relief: SRTM 1 arc-second sau Copernicus DEM GLO-30, de pe [OpenTopography](https://opentopography.org)
  sau [USGS EarthExplorer](https://earthexplorer.usgs.gov).
- Imagini satelitare: [Copernicus Sentinel-2](https://dataspace.copernicus.eu), în locul capturilor
  Google Earth, care nu au licență de reutilizare.
- Clădiri, străzi, piste: [OpenStreetMap](https://www.openstreetmap.org) (ODbL, cu atribuire).
- Glob: [Natural Earth](https://www.naturalearthdata.com) (domeniu public).
- Modele și texturi: [Poly Haven](https://polyhaven.com) și [Kenney](https://kenney.nl) (CC0),
  [Sketchfab](https://sketchfab.com) doar cu filtrul CC-BY sau CC0.
- Planete: texturi NASA (domeniu public).
