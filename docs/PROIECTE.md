# Teme de proiect

Proiectul de semestru este o scenă 3D interactivă care rulează în browser, scrisă în C++ și compilată cu
Emscripten în WebAssembly. Lista conține 32 de teme; în fiecare an se extrag aleator 8 dintre ele, iar la
fiecare temă extrasă lucrează studenți din 3 grupe diferite. Scheletele de pornire ale tuturor temelor sunt
publicate în acest repository, în `proiecte/pNN_nume/` (îndrumarul `README.md`, codul de pornire `starter/` și
asset-urile), împreună cu biblioteca comună `proiecte/common`.

Lista tuturor temelor, cu cerințele fiecăreia, este și separat, în [proiecte/TEME.md](../proiecte/TEME.md)
(și ca document Word, `proiecte/Teme de proiect.docx`).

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
- **Asset-uri (modele, texturi, sunete):** doar proprii (făcute în Blender sau generate din cod, ca în
  `tools/model_kit.py` și `tools/sound_kit.py`) sau cu licență liberă (CC0, CC-BY), cu sursa trecută în README; dimensiunea totală a
  paginii ≤ 100 MB. Temele inspirate din filme (5, 6, 7, 15) folosesc modele proprii sau CC0, fără
  asset-uri extrase din jocuri sau filme.
- **Performanță:** ≥ 60 FPS pe un laptop cu GPU integrat (cifra exactă, unde contează, e trecută la temă),
  cu contorul de FPS afișat pe ecran.
- **Fără motoare de jocuri:** nu se acceptă Unity, Unreal, Godot sau three.js/Babylon.js; scena se
  construiește peste `engine/` al cursului.

## Cerințe comune și punctaj

Cerințe minime comune (toate temele), pe lângă cerințele minime ale temei:

1. **Build și rulare:** CMake + Emscripten; pagina rulează în Chrome și Firefox fără erori în consolă;
   canvas-ul se redimensionează cu fereastra.
2. **Cameră 3D:** cameră liberă (WASD + mouse) și cel puțin un mod de cameră legat de obiectul principal
   (din cabină sau din spate), care nu intră în teren sau în obiecte.
3. **Mesh-uri cu texturi:** modele încărcate din fișiere (OBJ), cu coordonate de textură și texturi.
4. **Lumină:** iluminare Phong cu cel puțin o sursă de lumină (soarele sau o lampă) și, unde are sens,
   lumini punctuale sau spot; parametrii luminilor transmiși prin UBO.
5. **Umbre în shadere:** umbrele obiectelor 3D calculate cu shadow mapping (harta de adâncime văzută din
   lumină, randată în framebuffer, apoi comparația în fragment shader, cu bias și PCF). În interior,
   umbrele vin de la lampa principală.
6. **Cerul:** scenele în aer liber au cer cu nori și soare (skybox sau cupolă procedurală); soarele dă
   direcția luminii și a umbrelor.
7. **Sunet:** ambianța scenei și efecte pentru acțiuni (motor, pași, coliziuni, interfață), cu Web Audio
   (`proiect::Audio`); unde contează poziția, sunet 3D legat de obiecte. Volum și „fără sunet” în interfață.
8. **Interfață:** HUD cu FPS și comenzi; la temele de simulare, panou de control (start, pauză, reset,
   viteza simulării) și panou de statistici în timp real.

### Nivelurile

| Nivel | Ce se cere | Nota |
| --- | --- | --- |
| Minim | Cerințele comune + minimul temei | 5 |
| Bun | + 2 extinderi din lista temei | 7 |
| Foarte bun | + 4 extinderi, dintre care una „avansată” (post-procesare, transform feedback, picking, simulare pe GPU) | 9 |
| Excelent | + portarea scenei (sau a unei părți din ea) în WebGPU | 10 |
| Bonus | Mod comparativ WebGL2 vs WebGPU cu măsurători de FPS, sau date reale încărcate dintr-un API public | +1 |

### Criteriile de evaluare

Nota finală a proiectului se calculează pe criteriile de mai jos; nivelul atins (tabelul de mai sus) dă
punctajul primului criteriu.

| Criteriu | Pondere | Ce urmărim |
| --- | --- | --- |
| Număr de funcționalități 3D utilizate | 30% | cerințele comune, minimul temei, extinderile, WebGPU |
| Calitate / acuratețe | 20% | rulează fără erori, la FPS-ul cerut; simularea e corectă; codul e curat |
| Focalizare pe rezultate | 15% | cerințele temei îndeplinite complet, la termenele etapelor |
| Inovație | 15% | idei, efecte sau date proprii, peste cele cerute |
| Comunicare | 10% | README, video, prezentarea și răspunsurile la întrebări |
| Lucru în echipă | 10% | contribuția fiecărui membru (commit-uri, partea explicată la prezentare) |

### Indicații pentru umbre și sunet

- **Umbrele (shadow mapping):** un framebuffer doar cu adâncime (2048 × 2048), o cameră ortografică pusă
  în direcția soarelui care acoperă zona din jurul camerei sau al obiectului principal (nu toată lumea:
  rezoluția s-ar împărți pe kilometri), apoi toate obiectele care aruncă umbră desenate cu un shader minim.
  În shaderele scenei: poziția în spațiul luminii (`uShadowMatrix` din `frame.glsl`), comparația cu harta
  (`ShadowFactor`, cu bias și PCF 3 × 3) și doar lumina soarelui înmulțită cu factorul. Obiectele deformate
  în vertex shader (relief din zgomot, pești, plante) se desenează în hartă cu același vertex shader.
  Dezlegați harta de pe unitatea ei de textură înainte să scrieți din nou în ea.
- **Sunetul:** `proiect::Audio` din biblioteca comună (`Init`, `Load`, `Play`, `Play3D`, apoi în fiecare
  cadru `SetListener(camera)`, `SetVolume`, `SetPitch`, `SetPosition`). Buclele (motor, vânt, ploaie) pornesc
  o singură dată și se modifică în timp; efectele scurte se pornesc la eveniment. Browserul pornește sunetul
  doar după primul click sau prima tastă. Sunete proprii: `python tools/sound_kit.py` (exemple de sinteză).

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

## Teme de simulare și sisteme

Temele 25–32 pun accentul pe corectitudinea simulării și pe un modul reutilizabil (meteo, dialog, hartă).
Cerințele lor complete sunt în [Teme de proiect](../proiecte/TEME.md); aici, pe scurt.

### 25. Simulator de trafic

- **Minim:** rețea de cel puțin 8 drumuri drepte sau curbe și 4 intersecții (cu și fără semafor), cu rute
  multiple între două puncte; vehicule autonome care își aleg destinația și o calculează cu A*, Dijkstra
  sau BFS pe graful drumurilor; păstrarea benzii, roșu/verde, prioritatea de dreapta, frânare și distanță
  regulamentară; start, pauză, reset, viteza simulării; statistici (vehicule, timp mediu pe cursă, așteptare
  în intersecții, curse terminate, viteză medie); 20 de vehicule la 60 FPS.
- **Extinderi:** ore de vârf și ambuteiaje; noaptea cu faruri (spot-uri în UBO); camera din mașină; pietoni
  la treceri; harta de căldură a aglomerației randată în textură.
- **Tehnici:** grafuri, instancing, UBO, FBO (lab07, lab10, lab12).

### 26. Generator de planete

- **Minim:** planetă generată determinist dintr-un seed (sferă-cub deformată cu zgomot: munți, văi, câmpii),
  biomurile pădure, câmpie, ocean, deșert, junglă, tundră; rotirea planetei, aterizarea și mersul pe ea;
  panou cu butonul de generare, seed-ul și informații despre planetă; generarea în cel mult 10 s, 60 FPS.
- **Extinderi:** nivel de detaliu pe distanță (quadtree pe fețele cubului), vegetație instanțiată cu pooling,
  atmosferă și apă animată, sistem solar cu mai multe planete.
- **Tehnici:** geometrie procedurală, LOD, instancing (lab07, lab08, lab09).

### 27. Misiuni de drone

- **Minim:** cel puțin 15 drone deasupra unui teren cu dealuri, clădiri și copaci; traseul misiunii desenat
  cu mouse-ul pe teren (vizibil, cu toggle); formații linie, V, cerc, grid, cu tranziție treptată și refacute
  când o dronă cade; evitarea obstacolelor și a dealurilor (altitudine minimă), păsări și vânt; panou cu
  butoanele misiunii, formațiile și starea fiecărei drone (activă, viteză, imaginea camerei ei).
- **Extinderi:** imaginea fiecărei drone randată în textură (render-to-texture), stoluri de păsări (boids),
  vânt variabil vizibil în iarbă și copaci, reluarea misiunii.
- **Tehnici:** FBO, instancing, boids, picking pe teren (lab07, lab11, lab12).

### 28. Depozit inteligent

- **Minim:** hală cu cel puțin 50 de rafturi, 2 stații de primire și 2 de expediere, pe un grid navigabil;
  inventar (id, nume, cantitate, locație) cu adăugare, ștergere și comenzi; cel puțin 5 roboți autonomi care
  primesc sarcini, navighează cu A*/Dijkstra/BFS, ridică și depun produsele și evită coliziunile (rezervări,
  așteptare, replanificare); start, pauză, reset, viteza simulării; statistici (roboți activi, comenzi
  terminate și în așteptare, timp mediu de livrare, distanța fiecărui robot); 10 roboți, 200 de produse.
- **Extinderi:** strategii de alocare comparate în statistici, harta traseelor randată în textură, camera
  dintr-un robot, încărcarea bateriilor.
- **Tehnici:** grafuri, instancing, UBO cu multe lumini, FBO (lab07, lab10, lab12).

### 29. Recrearea luptelor istorice (Rovine 1395, Hastings 1066, Waterloo 1815)

- **Minim:** editor pentru teren, poziția armatelor și obiective; infanterie, cavalerie și arcași; parametri
  înainte de luptă (mărime, formație, moral, vreme, plasare, avantajul terenului); unități autonome
  (apropiere, atac la distanță potrivită, oprire când sunt blocate) cu atac, rază, apărare, precizie și
  modificatori de teren; start, pauză, reset, viteză; statistici (soldați rămași pe tipuri, răniți, timp,
  teren controlat); cel puțin 100 de unități.
- **Extinderi:** săgeți cu traiectorie balistică pe GPU, praf și fum cu particule, harta teritoriului
  controlat randată în textură, reluarea bătăliei.
- **Tehnici:** instancing, transform feedback, FBO (lab07, lab11, lab12).

### 30. Modul de dialog

- **Minim:** un sat 3D cu personaje la care jucătorul merge și vorbește; dialogul stocat separat de cod,
  într-un fișier binar (nod: text, următorul nod, emițătorul, alegerile); cutia de dialog cu numele, portretul
  (opțional), textul, alegerile și butonul de continuare; ramuri după alegeri, condiții (obiecte, sarcini,
  alegeri anterioare), evenimente (sarcini, obiecte, magazin, experiență), persistența stării; editor
  vizual al grafului de noduri.
- **Extinderi:** personajele se întorc spre jucător și gesticulează; camera se apropie în timpul
  dialogului; voce sintetizată (Web Speech); iconițe deasupra personajelor cu sarcini.
- **Tehnici:** interfață ImGui, serializare binară, camere (lab08, lab09).

### 31. Sistem meteo

- **Minim:** cer senin, înnorat, ploaie, ploaie torențială, furtună, ninsoare, ceață, vânt, cu tranziții
  treptate; stropi, fulgi, ceață, nori, fulgere generate dinamic, suprafețe ude; lumina după vreme; sunetele
  vremii; vântul mișcă iarba, copacii, particulele sau norii; panou cu pauză, reset, intensitate și
  tranziție; prognoză automată pe o zi; 60 FPS la orice intensitate.
- **Extinderi:** bălți care cresc și reflectă cerul, zăpada care se depune pe obiecte, curcubeu, ceață
  volumetrică în post-procesare.
- **Tehnici:** particule cu transform feedback, post-procesare, vertex shader animat (lab11, lab12).

### 32. Hartă dinamică

- **Minim:** o lume 3D explorabilă cu personaje, locații și obiective; harta 2D a scenei randată de sus și
  actualizată cu deplasarea; simbolul jucătorului cu orientarea lui; ținta urmărită configurabilă;
  orientare spre nord sau după jucător; zoom cu slider și rotița, cu limite; iconițe configurabile și
  dinamice, afișate doar până la o rază, care dispar treptat la margine; direcția și distanța spre
  obiectivul ales; fog of war care se descoperă treptat; toggle-uri pentru hartă, minimap/ecran complet și
  orientare, cu scurtături configurabile.
- **Extinderi:** relief umbrit pe hartă, trasee desenate pe hartă, busolă 3D, marcaje vizibile și în scenă.
- **Tehnici:** render-to-texture, proiecție ortografică, picking (lab08, lab12).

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
| 25. Simulator de trafic | medie | grafuri + reguli de trafic | – |
| 26. Generator de planete | ridicată | geometrie procedurală + LOD | – |
| 27. Misiuni de drone | ridicată | formații + render-to-texture | – |
| 28. Depozit inteligent | medie | planificare + rezervări | – |
| 29. Lupte istorice | ridicată | multe unități autonome | – |
| 30. Modul de dialog | medie | graf de dialog + editor | – |
| 31. Sistem meteo | medie | particule + tranziții | – |
| 32. Hartă dinamică | medie | render-to-texture + fog of war | – |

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
- Sunete: generate din cod (`tools/sound_kit.py`) sau CC0, de pe [Freesound](https://freesound.org) (filtrul
  Creative Commons 0) sau [Kenney](https://kenney.nl/assets?q=audio).
