# Teme de proiect
<!-- "Teme de proiect.docx" se regenereaza din acest fisier: pandoc TEME.md -f gfm -o "Teme de proiect.docx" -->

Proiectul de semestru al cursului *Grafică 3D pentru web*: o aplicație 3D interactivă care rulează în browser, scrisă în C++ și compilată cu Emscripten în WebAssembly (WebGL2, iar pentru nota 10 și WebGPU), construită peste `engine/` al cursului. Nu se acceptă motoare de joc (Unity, Unreal, Godot) sau biblioteci de scenă (three.js, Babylon.js).

Lista are 32 de teme. În fiecare an se extrag la sorți 8 dintre ele, iar la fiecare temă extrasă lucrează echipe din 3 grupe diferite. Organizarea, nivelurile de notare și indicațiile tehnice sunt în [docs/PROIECTE.md](../docs/PROIECTE.md); fiecare temă extrasă are și un îndrumar cu cod de pornire în `proiecte/pNN_nume/`.

## Cerințe comune (toate temele)

- **Cameră 3D:** cameră liberă (WASD + mouse) și cel puțin un mod legat de obiectul principal (din cabină sau din spate), care nu intră în teren sau în obiecte.
- **Mesh-uri cu texturi:** modele încărcate din fișiere (OBJ), cu coordonate de textură și texturi.
- **Lumină:** cel puțin o sursă de lumină (soarele sau o lampă), cu iluminare Phong; unde are sens, lumini punctuale sau spot.
- **Umbre în shadere:** umbrele obiectelor 3D calculate cu shadow mapping (harta de adâncime văzută din lumină, apoi comparația în fragment shader).
- **Cerul:** scenele în aer liber au cer cu nori și soare; soarele dă direcția luminii și a umbrelor.
- **Sunet:** ambianța scenei și efecte pentru acțiuni; unde contează poziția, sunet 3D legat de obiecte; volum și „fără sunet” în interfață.
- **Interfață:** HUD cu FPS și comenzi; la temele de simulare, panou de control (start, pauză, reset, viteza simulării) și panou de statistici în timp real.
- **Rulare:** pagina rulează în Chrome și Firefox fără erori în consolă, la cel puțin 60 FPS pe un laptop cu GPU integrat.
- **Asset-uri:** proprii (făcute în Blender sau generate din cod) sau cu licență liberă (CC0, CC-BY), cu sursa trecută în README.

## Criterii de evaluare

| Criteriu | Pondere |
| --- | --- |
| Număr de funcționalități 3D utilizate | 30% |
| Calitate / acuratețe | 20% |
| Focalizare pe rezultate | 15% |
| Inovație | 15% |
| Comunicare | 10% |
| Lucru în echipă | 10% |

Nota 5 cere cerințele comune și cerințele minime ale temei; nota 7, încă două extinderi; nota 9, patru extinderi, dintre care una avansată; nota 10, și portarea scenei (sau a unei părți din ea) în WebGPU.

## Lista temelor

1. [Zbor peste Carpați: decolare, survol și aterizare](#1-zbor-peste-carpați-decolare-survol-și-aterizare)
2. [Explorator de relief SRTM cu hartă hipsometrică](#2-explorator-de-relief-srtm-cu-hartă-hipsometrică)
3. [Submarin: suprafață, adânc și sonar](#3-submarin-suprafață-adânc-și-sonar)
4. [Tâmpa și Postăvaru în 3D, cu imagine satelitară](#4-tâmpa-și-postăvaru-în-3d-cu-imagine-satelitară)
5. [Bătălie spațială (inspirată din Star Wars)](#5-bătălie-spațială-inspirată-din-star-wars)
6. [Oceanul Titanicului: valuri și aisberg](#6-oceanul-titanicului-valuri-și-aisberg)
7. [Drumul spre Mordor (inspirat din Stăpânul Inelelor)](#7-drumul-spre-mordor-inspirat-din-stăpânul-inelelor)
8. [Oraș explorabil: Piața Sfatului sau Palatul Parlamentului](#8-oraș-explorabil-piața-sfatului-sau-palatul-parlamentului)
9. [Aeroportul Otopeni: turn de control și trafic](#9-aeroportul-otopeni-turn-de-control-și-trafic)
10. [Trenul București–Brașov, cu pupitrul mecanicului](#10-trenul-bucureștibrașov-cu-pupitrul-mecanicului)
11. [Muzeu virtual: Antipa sau grădina zoologică](#11-muzeu-virtual-antipa-sau-grădina-zoologică)
12. [Acvariu viu](#12-acvariu-viu)
13. [Drumul Bran–Fundata: relief SRTM și vreme](#13-drumul-branfundata-relief-srtm-și-vreme)
14. [Poligon de tancuri și elicoptere](#14-poligon-de-tancuri-și-elicoptere)
15. [Oraș de jucărie în stil pastel (tema Barbie Land)](#15-oraș-de-jucărie-în-stil-pastel-tema-barbie-land)
16. [Pompei înainte și după erupție](#16-pompei-înainte-și-după-erupție)
17. [Karting la Prejmer](#17-karting-la-prejmer)
18. [Glob interactiv: țări, capitale și relief](#18-glob-interactiv-țări-capitale-și-relief)
19. [Configurator 3D de produs (mașină Dacia sau mobilă)](#19-configurator-3d-de-produs-mașină-dacia-sau-mobilă)
20. [Mini-joc multiplayer în arenă](#20-mini-joc-multiplayer-în-arenă)
21. [Galaxie cu 1 milion de stele în WebGPU](#21-galaxie-cu-1-milion-de-stele-în-webgpu)
22. [Simulare de fluid sau fum pe GPU](#22-simulare-de-fluid-sau-fum-pe-gpu)
23. [Tur virtual în WebXR (Aula UnitBv sau Biserica Neagră)](#23-tur-virtual-în-webxr-aula-unitbv-sau-biserica-neagră)
24. [Planetariu și Sistemul Solar la scară](#24-planetariu-și-sistemul-solar-la-scară)
25. [Simulator de trafic](#25-simulator-de-trafic)
26. [Generator de planete](#26-generator-de-planete)
27. [Misiuni de drone](#27-misiuni-de-drone)
28. [Depozit inteligent](#28-depozit-inteligent)
29. [Recrearea luptelor istorice (Rovine 1395, Hastings 1066, Waterloo 1815)](#29-recrearea-luptelor-istorice-rovine-1395-hastings-1066-waterloo-1815)
30. [Modul de dialog](#30-modul-de-dialog)
31. [Sistem meteo](#31-sistem-meteo)
32. [Hartă dinamică](#32-hartă-dinamică)

---

## 1. Zbor peste Carpați: decolare, survol și aterizare

Să se dezvolte un simulator de zbor peste relieful real al Țării Bârsei: avionul decolează de pe aeroportul Brașov-Ghimbav, survolează Brașovul și munții din jur și aterizează înapoi pe pistă.

**Cerințe minime:**

- **Modelul de zbor**
    - Modelul de forțe: tracțiune, greutate, portanță și rezistență; comenzile (S/W tangaj, A/D ruliu, Q/E palonier) rotesc orientarea în jurul axelor proprii
    - Avionul trebuie să poată decola pe la ~110 km/h, să urce, să vireze înclinat și să piardă portanța la viteză mică
- **Decolare și aterizare**
    - Detectați momentul în care roțile părăsesc solul și momentul contactului
    - La contact, după viteza verticală și poziție (pe pistă sau nu), afișați „Aterizare reușită”, „Aterizare dură” sau „Prăbușire”
- **Contactul cu relieful**
    - Avionul nu trece prin teren; pe sol rulează pe roți, cu frecare și frână (B)
    - Camera nu intră în relief
- **Noaptea**
    - Luminile pistei (lumini punctuale pe margini și la capete, colorate) și farul de aterizare al avionului (spot) se aprind noaptea
- **Nori**
    - Cel puțin 100 de nori desenați cu instancing (de exemplu billboard-uri texturate, transparente, sortate după distanță)
- **Umbrele și sunetul**
    - Umbrele avionului pe pistă și pe teren, ale turnului, hangarelor, caselor și copacilor
    - Sunetele: motorul (pitch-ul după turație), vântul (după viteză), atingerea pistei și avertizarea de angajare

**Extinderi (la alegere):**

- Instrumente de bord desenate în HUD: altimetru, vitezometru, busolă, orizont artificial, variometru
- Pădure și case instanțiate pe relief (mii de instanțe, doar unde panta e mică)
- Fum de motor sau dâre la capetele aripilor cu transform feedback (*avansată*)
- Minimap: vedere de sus randată într-un framebuffer și afișată într-un colț (*avansată*)
- Bloom pe luminile pistei și pe soare, în post-procesare (*avansată*)
- Teren pe chunk-uri cu nivel de detaliu (LOD) după distanța față de cameră

**Nota 10:** portarea în WebGPU a scenei sau a unei părți din ea (de exemplu terenul cu iluminare și avionul), pe lângă varianta WebGL2.

---

## 2. Explorator de relief SRTM cu hartă hipsometrică

Să se dezvolte o aplicație pentru explorarea reliefului real al României din date SRTM, cu colorare după altitudine, curbe de nivel, profil de altitudine și umbre de relief.

**Cerințe minime:**

- **Zona voastră**
    - Descărcați tile-ul SRTM care conține localitatea voastră (vezi *Indicații*), decupați o zonă de 20–50 km și încărcați-o
    - HUD-ul afișează numele zonei și altitudinile minimă și maximă
- **Colorarea hipsometrică**
    - În fragment shader: albastru la cea mai mică altitudine, apoi verde, galben, maro și alb pe vârfuri, cu treceri line; o legendă (scara de culori cu altitudini) în HUD
- **Camera pe teren**
    - Camera nu coboară sub relief (interpolare biliniară)
    - Tasta F comută modul „pe jos”: camera la 1,7 m deasupra solului, viteza unui om, urcă și coboară odată cu terenul
- **Curbe de nivel și exagerare**
    - Curbe de nivel desenate în fragment shader (echidistanța reglabilă din ImGui, una din cinci mai groasă) și exagerarea verticală reglabilă (1×–5×), cu tot cu camera
- **Profilul de altitudine**
    - Două click-uri pe teren aleg punctele A și B (marcate în scenă); o fereastră ImGui arată graficul altitudinii pe segmentul AB, distanța, diferența de nivel și altitudinea maximă
- **Umbrele și sunetul**
    - Umbrele aruncate de creste peste văi când soarele e jos (relieful se desenează și în harta de umbre, cu exagerarea verticală)
    - Sunetele: vântul (mai tare cu altitudinea), pașii în modul pe jos și un click la alegerea punctelor profilului

**Extinderi (la alegere):**

- Umbre de relief (*hillshade*) calculate într-un pas separat în framebuffer, dintr-o textură cu înălțimile, și folosite la colorare (*avansată*)
- Încărcarea altei zone prin drag & drop al unui fișier .hgt pe pagină (fișierul ajunge în sistemul de fișiere virtual al Emscripten)
- Repere geografice (vârfuri, cabane, orașe) cu etichete care urmăresc poziția lor pe ecran
- Apa: lacurile de acumulare sau un nivel al mării reglabil, cu suprafață reflectantă (*avansată*)
- Teren pe chunk-uri cu nivel de detaliu (LOD), pentru un tile întreg de 3601 × 3601
- Traseu turistic (de exemplu Bușteni – Omu) desenat pe teren dintr-o listă de coordonate

**Nota 10:** portarea în WebGPU a terenului (vertex + fragment shader în WGSL, cu hipsometrie și iluminare), pe lângă varianta WebGL2.

---

## 3. Submarin: suprafață, adânc și sonar

Să se dezvolte o aplicație în care un submarin navighează la suprafața unei mări cu valuri și se scufundă; sub apă, lumina și culorile se schimbă cu adâncimea, iar submarinul se orientează cu farul și cu sonarul.

**Cerințe minime:**

- **Comenzile submarinului**
    - W/S elicea, A/D cârma, F/R balastul (scufundare / urcare)
    - Viteza și viteza verticală se schimbă treptat (inerție), iar cârma are efect mic la viteză mică
- **Marea**
    - Valuri Gerstner în vertex shader, cu normala corectă pentru lumină
    - La suprafață, submarinul plutește pe valuri și se înclină după ele
- **Sub apă**
    - Când camera e sub apă, ceața devine albastru-verzuie și deasă, lumina soarelui scade cu adâncimea, cerul nu se mai vede, iar suprafața apei văzută de dedesubt arată diferit
    - Ciclul zi–noapte funcționează și sub apă
- **Coliziuni**
    - Submarinul nu trece prin fundul mării și nu urcă pe insulă; rămâne în golf
    - Camera nu intră în teren
- **Farul și instrumentele**
    - Farul submarinului (lumină spot în fața prorei, aprinsă sub apă și noaptea) și o lumină de poziție pe turelă; HUD cu viteza (noduri), adâncimea și distanța până la fund
- **Umbrele și sunetul**
    - Umbra submarinului, a epavei, a stâncilor și a algelor pe fundul mării
    - Sunetele: motorul (după elice), valurile deasupra apei, sonarul sub apă și bulele la scufundare

**Extinderi (la alegere):**

- Reflexie și refracție cu două framebuffere și plan de tăiere, cu Fresnel (*avansată*)
- Caustice animate pe fundul mării, mai slabe în adânc și absente noaptea
- Bule de la elice și dintr-o sursă de pe fund, cu transform feedback (*avansată*)
- Ecran de sonar: vedere de sus a fundului randată într-o textură (ortografic, colorată după adâncime), afișată ca disc, cu raza care se rotește și ecouri pentru epavă (*avansată*)
- Post-procesare subacvatică: undulare, vignetă, culori stinse (*avansată*)
- Viață pe fund: alge care se leagănă și un banc de pești, cu instancing

**Nota 10:** portarea în WebGPU a mării (grila cu valuri Gerstner în WGSL) și a submarinului, pe lângă varianta WebGL2.

---

## 4. Tâmpa și Postăvaru în 3D, cu imagine satelitară

Să se dezvolte o reconstrucție 3D a Brașovului și a munților din jur din date reale (relief SRTM și imagine satelitară), cu trasee turistice, literele de pe Tâmpa și telegondola din Poiana Brașov.

**Cerințe minime:**

- **Imaginea satelitară**
    - Terenul folosește ortofoto.jpg ca textură, cu mipmap-uri, amestecată cu iluminarea scenei (imaginea are deja umbrele de la ora fotografierii)
    - Atribuirea sursei apare în aplicație
- **Coliziunea cu terenul**
    - Camera nu intră în relief și nu iese din zonă
    - Tasta F comută modul „pe jos”: camera la 1,8 m deasupra solului, cu viteza unui om
- **Traseele GPX**
    - Citiți cele două fișiere GPX, desenați traseele pe relief (bandă colorată, fără z-fighting) și afișați pentru fiecare lungimea, diferența de nivel urcată și altitudinile extreme
- **Literele „BRAȘOV”**
    - Așezați litere.obj pe versantul Tâmpei dinspre centrul vechi, cu fața spre oraș
    - Noaptea, literele se aprind (emisie) și sunt luminate de proiectoare (lumini punctuale)
- **Repere**
    - Etichete pentru vârfuri și locuri (Tâmpa, Postăvaru, Poiana Brașov, Piața Sfatului) proiectate pe ecran, și coordonatele geografice ale camerei în HUD
- **Umbrele și sunetul**
    - Umbrele reliefului, ale literelor TÂMPA și ale stâlpilor, stațiilor și cabinelor telegondolei
    - Sunetele: vântul (mai tare în zbor), păsările ziua, motorul telegondolei în cabină, pașii și clopoțelul la urcare

**Extinderi (la alegere):**

- Telegondola Poiana Brașov – Cristianul Mare: stâlpi, cablu cu săgeată, cabine care urcă și coboară, plimbare în cabină
- Filtrare anizotropă reglabilă și vizualizarea nivelului de mipmap ales de GPU
- Luminile orașului noaptea, detectate din culorile imaginii (zone construite) (*avansată* dacă se folosește bloom)
- Atlas de tile-uri: imaginea împărțită în tile-uri de rezoluții diferite, încărcate după distanță
- Încărcarea unui GPX propriu prin drag & drop pe pagină
- Bloom pe literele și pe stațiile luminate noaptea, în post-procesare (*avansată*)

**Nota 10:** portarea în WebGPU a terenului cu imaginea satelitară (WGSL, sampler cu mipmap-uri și anizotropie), pe lângă varianta WebGL2.

---

## 5. Bătălie spațială (inspirată din Star Wars)

Să se dezvolte un joc de luptă spațială: nava jucătorului zboară printr-o centură de asteroizi, lângă o planetă cu atmosferă, și se luptă cu nave inamice.

**Cerințe minime:**

- **Zborul**
    - Săgețile rotesc nava în tangaj și girație, A/D în ruliu, în jurul axelor proprii (cuaternioni)
    - Viteza se aliniază treptat cu direcția navei (fără „derapaj” infinit)
- **Centura de asteroizi**
    - Cel puțin 10 000 de asteroizi desenați cu instancing, într-un inel în jurul planetei, cu mărimi, rotații și nuanțe aleatoare
- **Planeta cu atmosferă**
    - Suprafața planetei din zgomot 3D în fragment shader (oceane, continente, calote polare, nori care se mișcă) și atmosfera ca o a doua sferă, desenată aditiv
- **Laserele**
    - Space trage alternativ din cele două tunuri; laserele sunt cutii lungi, foarte luminoase, orientate după viteză, desenate cu instancing
    - O navă inamică lovită de 3 ori dispare
- **Coliziuni și HUD**
    - Nava nu trece prin asteroizi și nici prin planetă (ricoșează și pierde din scut)
    - HUD-ul arată viteza, scutul, corpul navei și un marcaj pe ecran pentru fiecare inamic
- **Umbrele și sunetul**
    - Umbrele navelor pe asteroizi și unele pe altele, de la steaua sectorului
    - Sunetele: motorul navei (după accelerație), laserele și exploziile poziționate 3D, saltul în hiperspațiu

**Extinderi (la alegere):**

- Bloom pe lasere, pe motoare și pe soare (*avansată*)
- Explozii și dâra motoarelor cu particule pe GPU (transform feedback) (*avansată*)
- Nave inamice cu AI simplu: urmăresc jucătorul, trag când îl au în față, se desprind după o trecere
- Alegerea țintei cu click (picking într-un framebuffer cu ID-uri), cu chenar și punct de ochire (unde trebuie tras ca laserul să întâlnească ținta) (*avansată*)
- Salt în hiperspațiu: blur radial în post-procesare, stele întinse, apariția într-un alt sector (*avansată*)
- Niveluri de detaliu pentru asteroizi și grila spațială pentru coliziuni

**Nota 10:** portarea în WebGPU a centurii de asteroizi (instancing în WGSL) și a planetei, pe lângă varianta WebGL2.

---

## 6. Oceanul Titanicului: valuri și aisberg

Să se dezvolte o scenă a nopții de 14 aprilie 1912: un transatlantic navighează pe un ocean cu valuri, cu hublourile luminate, spre un aisberg.

**Cerințe minime:**

- **Oceanul**
    - Valuri Gerstner în vertex shader, cu normala corectă (reflexia lunii și a cerului se mișcă pe valuri)
    - Grila urmărește camera fără să tremure
- **Plutirea**
    - Pachebotul și aisbergul plutesc pe valuri: poziția și înclinarea se calculează pe CPU cu aceeași formulă, din cel puțin 4 puncte pentru navă
- **Navigarea și coliziunea**
    - Telegraful (W/S) și cârma (A/D) schimbă viteza și direcția, cu inerția unei nave de 50 000 de tone
    - Coliziunea cu aisbergul oprește mașinile și afișează un mesaj
- **Luminile navei**
    - Hublourile luminate (cel puțin 300, cu instancing) și luminile de pe punte (lumini punctuale în UBO), vizibile noaptea
- **Noaptea pe ocean**
    - Ceață joasă reglabilă și HUD cu ora, viteza în noduri, capul (busola), telegraful și cârma
- **Umbrele și sunetul**
    - Umbrele coșurilor și suprastructurii pe punte și umbra navei și a aisbergului pe apă, de la lumina nopții
    - Sunetele: oceanul, mașinile vaporului (după viteză, 3D), sirena (H) și impactul cu aisbergul

**Extinderi (la alegere):**

- Spuma: lângă corp, în siajul din spatele navei, în jurul aisbergului și pe crestele valurilor
- Fum din coșuri cu particule pe GPU (transform feedback) (*avansată*)
- Scufundarea animată: prova coboară prima, luminile pâlpâie și se sting, camera poate coborî sub apă (ceață subacvatică, post-procesare) (*avansată*)
- Reflexia cerului și a stelelor pe apă cu Fresnel; bloom pe hublouri (*avansată*)
- Bărci de salvare lansate după coliziune, care plutesc și ele pe valuri

**Nota 10:** ocean FFT calculat în WebGPU compute (spectrul Phillips, transformata Fourier inversă pe GPU) sau portarea oceanului Gerstner în WGSL, pe lângă varianta WebGL2.

---

## 7. Drumul spre Mordor (inspirat din Stăpânul Inelelor)

Să se dezvolte o călătorie third-person pe un teren procedural, de la un sat cu case îngropate în deal, prin pădure și trecători, până la un vulcan cu lavă și un turn de veghe.

**Cerințe minime:**

- **Relieful procedural**
    - Relieful ca funcție de zgomot în shader (fBm, dealuri, munții din jurul Mordorului cu o trecătoare, vulcanul) și normala din diferențe finite în vertex shader; aceeași funcție în C++, astfel încât personajul și obiectele stau exact pe teren
- **Zonele**
    - Culoarea terenului în fragment shader după zonă (Comitatul verde, ținuturile sălbatice, cenușa Mordorului), pantă și altitudine (stâncă pe pante și pe vârfuri), cu detalii din zgomot
- **Pădurea și satul**
    - Cel puțin 2000 de copaci instanțiați, de cel puțin două tipuri, în pâlcuri (după zgomot), nu pe drum și nu în sat; casele satului așezate pe teren, cu ușa spre drum
- **Personajul**
    - Hobbitul merge pe teren (W/S, A/D, Shift = alergare), cu accelerare lină și animația picioarelor și a brațelor; camera din spate nu intră în teren
- **Atmosfera și HUD-ul**
    - Mediul (soare, cer, ceață) se schimbă lin după zona în care e personajul; HUD cu zona curentă și distanța până la vulcan
- **Umbrele și sunetul**
    - Umbrele personajului, copacilor, caselor și turnului, și ale reliefului calculat în vertex shader (desenat și în harta de umbre)
    - Sunetele: păsările în Comitat, vântul și vuietul vulcanului (3D) spre Mordor, pașii după mers

**Extinderi (la alegere):**

- Vulcanul cu lavă animată (râuri care „curg”, lacul din crater, emisie și lumini punctuale) și particule: fum, scântei, cenușă care cade în jurul camerei (*avansată*, transform feedback)
- Ceață volumetrică falsă ca post-procesare cu adâncimea scenei (*avansată*)
- Turnul cu ochiul care se rotește încet spre personaj și îl luminează cu o lumină spot
- Color grading în FBO, diferit pe zone (saturație, nuanță, vignetă), cu tranziție lină
- Mers automat pe drum (personajul urmează spline-ul) și o vedere de ansamblu

**Nota 10:** relieful calculat într-un compute shader WebGPU (o hartă de înălțimi și normale scrisă într-o textură de stocare, citită apoi de randare), sau tot terenul desenat în WebGPU (WGSL), pe lângă varianta WebGL2.

---

## 8. Oraș explorabil: Piața Sfatului sau Palatul Parlamentului

Să se dezvolte un oraș explorabil pe jos, construit din date reale OpenStreetMap (centrul istoric al Brașovului sau zona Palatului Parlamentului), ziua și noaptea.

**Cerințe minime:**

- **Clădirile din OSM**
    - Toate clădirile extrudate într-un singur mesh: pereți cu normalele spre exterior și textura fațadei repetată pe travei și etaje, acoperișuri triangulate prin ear clipping
    - Înălțimea vine din OSM (înălțime sau etaje) sau este estimată
- **Clădirea principală**
    - Biserica Neagră detaliată, așezată, rotită și scalată pe amprenta ei din OSM
- **Pe jos**
    - Modul „pe jos” (F): camera la înălțimea ochilor deasupra reliefului; coliziunea cu pereții (grilă + punct în poligon), cu alunecare de-a lungul peretelui
- **Zi și noapte**
    - Ciclul zi–noapte; noaptea, felinare de-a lungul străzilor (instancing, cele mai apropiate 32 sunt lumini punctuale) și ferestre aprinse aleator
- **Străzile și HUD-ul**
    - Străzile ca benzi pe relief, cu lățimea după clasă (carosabil / pietonal)
    - HUD cu ora, poziția (latitudine, longitudine) și atribuirea datelor OSM
- **Umbrele și sunetul**
    - Umbrele clădirilor, Bisericii Negre, copacilor, felinarelor și mașinilor, care se mută cu ora
    - Sunetele: ambianța orașului (mai slabă noaptea), păsările, clopotul la fiecare oră (3D, din turn) și pașii

**Extinderi (la alegere):**

- Informații la click pe clădire: raza din cameră, clădirea lovită evidențiată și un panou ImGui cu numele, tipul, etajele și suprafața din OSM
- Trafic: mașini instanțiate care circulă pe graful străzilor carosabile (noduri = capetele comune ale străzilor), cu faruri noaptea (*avansată*)
- Tur ghidat pe o curbă spline prin locurile cunoscute (Casa Sfatului, Biserica Neagră, Poarta Ecaterinei, Turnul Negru, Turnul Alb...)
- Bloom pe felinare și pe ferestrele luminate noaptea, în post-procesare (*avansată*)
- Acoperișuri în pantă (offset spre interior al conturului), etichete cu numele clădirilor, pădurea de pe Tâmpa
- Al doilea oraș: Palatul Parlamentului din București, cu datele extrase de voi (vezi Indicații)

**Nota 10:** orașul desenat și în WebGPU (aceleași mesh-uri, un pipeline WGSL cu fațadele și ferestrele aprinse), sau alegerea felinarelor apropiate și frustum culling-ul clădirilor într-un compute shader WebGPU.

---

## 9. Aeroportul Otopeni: turn de control și trafic

Să se dezvolte un aeroport cu trafic animat (inspirat de Otopeni): avioanele rulează, decolează și aterizează pe trasee, iar din turnul de control se vede un monitor radar.

**Cerințe minime:**

- **Aeroportul**
    - Căile de rulare (paralela de nord, intrările în capetele pistei, legăturile cu platforma și cu pista de sud) și pragurile pistelor, cu texturile lor, fără „z-fighting” cu iarba
- **Mișcarea pe trasee**
    - Avioanele parcurg liste de puncte cu accelerare și frânare limitate, viraje line și pushback cu spatele; tangajul urmează urcarea sau coborârea
- **Traficul**
    - Ciclul complet pentru cel puțin 4 avioane: poartă → pushback → rulare → decolare → aterizare → rulare → altă poartă liberă; pe sol, un avion se oprește în spatele altuia
- **Vederea din turn**
    - Tasta 2: camera în cabina turnului (poziție fixă, privirea cu mouse-ul), iar turnul nu se mai desenează (camera e în el); tasta 1 revine la camera liberă
- **HUD-ul**
    - Lista traficului: indicativul, starea, viteza în noduri, altitudinea în picioare; ora și zi/noapte
- **Umbrele și sunetul**
    - Umbrele avioanelor, terminalului, turnului, hangarelor și stâlpilor de iluminat
    - Sunetele: motoarele fiecărui avion (3D, după viteză), vântul, ploaia și semnalul de anunț la decolări

**Extinderi (la alegere):**

- Radarul: vederea de sus randată într-o textură (FBO) și afișată pe un monitor din cabina turnului, cu raza care se rotește (*avansată*)
- Balizele: sute de lumini instanțiate (marginile și axul pistelor, pragurile verzi și roșii, căile de rulare albastre, rampa de apropiere) și luminile intermitente care aleargă spre prag
- Selectarea unui avion cu click și urmărirea lui (din spate sau din cabină), plus selectarea din listă
- Vremea: ploaie cu particule în jurul camerei, ceață, pistă udă (mai lucioasă) (*avansată*)
- Luminile avioanelor: navigație (roșu / verde), girofarul, farurile de aterizare ca lumini spot

**Nota 10:** traficul simulat într-un compute shader WebGPU (zeci de avioane, pozițiile scrise într-un buffer citit apoi de randare), sau radarul randat în WebGPU, pe lângă varianta WebGL2.

---

## 10. Trenul București–Brașov, cu pupitrul mecanicului

Să se dezvolte o simulare a liniei de cale ferată București–Brașov (porțiunea Sinaia–Predeal), din date reale, cu trenul condus din cabina mecanicului.

**Cerințe minime:**

- **Linia**
    - Curba spline prin punctele din traseu.txt, cu profilul netezit; terenul adaptat liniei (rambleu / debleu) fără să acopere șinele; prisma de piatră cu traverse și cele două șine
- **Trenul pe curbă**
    - Locomotiva și cel puțin 3 vagoane așezate pe câte două boghiuri, care urmează corect curbele și panta, fără să se despartă sau să se suprapună
- **Conducerea**
    - Controler (trepte) și frână de la tastatură, accelerație cu pantă și rezistență, opriri în gări (manual sau cu un pilot automat care frânează la timp)
- **Camerele**
    - Exterior (urmărire), cabina mecanicului (cu un pupitru minimal) și un loc în vagon, cu privirea rotită cu mouse-ul
- **Gările și HUD-ul**
    - Peronul și clădirea lângă linie, panourile cu numele gării; HUD cu viteza, treapta, altitudinea, panta, următoarea gară și distanța până la ea; atribuirea datelor
- **Umbrele și sunetul**
    - Umbrele trenului, stâlpilor, brazilor, gărilor și ale versanților văii
    - Sunetele: motoarele locomotivei și roțile pe șine (după viteză), claxonul, frâna, ploaia și anunțul la sosirea în gară

**Extinderi (la alegere):**

- Pupitrul interactiv: manetele trase cu mouse-ul, butoane (claxon, faruri), vitezometru cu ac, selectate prin picking pe 3D (*avansată*)
- Geamul vagonului cu ploaie (picături care refractă imaginea și alunecă la viteză) și reflexia interiorului, cu randare în textură (*avansată*)
- Tunelul: detectat din relief (sau un deal adăugat), portaluri, interior fără soare, lămpi și farul locomotivei ca lumini spot
- Peisajul: brazi instanțiați pe toată valea (după culoarea imaginii satelitare), catenara cu stâlpi
- Noaptea și vremea: ferestrele vagoanelor aprinse, lămpile peroanelor, ceasurile gărilor cu ora simulării, ploaie cu particule

**Nota 10:** relieful și linia (sau tot peisajul cu brazii) desenate în WebGPU (WGSL), sau terasamentul calculat într-un compute shader WebGPU, pe lângă varianta WebGL2.

---

## 11. Muzeu virtual: Antipa sau grădina zoologică

Să se dezvolte un muzeu virtual de istorie naturală (inspirat de Muzeul „Grigore Antipa”) sau o grădină zoologică, cu exponate iluminate, plăcuțe informative și ghid audio.

**Cerințe minime:**

- **Exponatele**
    - Scheletele pe podiumuri, pterozaurul atârnat de tavan, amonitul pe soclu, păsările în vitrine de sticlă transparente, animalele în dioramă; fiecare orientat spre vizitator
- **Luminile**
    - Un spot pentru fiecare exponat, pe măsura lui; în fiecare cadru, cele mai apropiate 8 în UBO (fără „pâlpâiri” deranjante când se schimbă lista), plus o lumină slabă de ambianță în săli
- **Plăcuțele**
    - Plăcuța fiecărui exponat pe un stâlp mic, în fața lui, înclinată spre vizitator
- **Vizitatorul**
    - Mers pe jos la înălțimea ochilor, privire cu mouse-ul, coliziune cu pereții (între săli doar prin uși), cu podiumurile și vitrinele, cu alunecare de-a lungul peretelui
- **HUD-ul**
    - Sala curentă și exponatul cel mai apropiat (titlul, subtitlul); comenzile
- **Umbrele și sunetul**
    - Umbrele exponatelor și soclurilor sub luminile din tavan
    - Sunetele: ecoul slab al sălii, pașii și un click la alegerea unui exponat (ghidul audio rămâne extindere)

**Extinderi (la alegere):**

- Click pe un exponat (picking): panoul cu detaliile și rotirea lui în vitrină (*avansată* dacă e prin FBO de id-uri)
- Animale animate: skinning pe GPU (crocodilul, cu un lanț de oase) sau morph targets (aripile unei păsări) (*avansată*)
- Ghidul audio: textul exponatului citit de sinteza vocală a browserului și un semnal Web Audio la intrarea în sală
- Diorama cu fundal pictat în paralaxă (trei straturi, un singur shader)
- Iluminarea de seară (doar spoturile) și un bloom discret pe exponatul selectat

**Nota 10:** sala dinozaurilor (sau tot muzeul) desenată în WebGPU, cu spoturile într-un storage buffer (toate, nu doar 8), pe lângă varianta WebGL2.

---

## 12. Acvariu viu

Să se dezvolte un acvariu viu: nisip, pietre, plante care se unduiesc, bule de aer și pești care înoată fiecare după firea lui.

**Cerințe minime:**

- **Sticla**
    - Pereții acvariului (față, spate, laterale) și suprafața apei transparente, desenate ultimele, cu reflexii vizibile; prin ele se văd peștii și fundalul
- **Plantele**
    - Frunzele se unduiesc în curent, în vertex shader: baza fixă, vârful mișcat cel mai mult, faze diferite de la o tufă la alta
- **Pietrele**
    - Cel puțin cinci pietre de mărimi diferite, așezate pe nisip, cu forme neregulate (sfere deformate cu zgomot, turtite)
- **Bulele**
    - Un șir de bule de aer de la o piatră de aer, care urcă, se leagănă puțin și dispar la suprafață
- **Peștii**
    - Cel puțin 20 de pești din cel puțin trei specii care înoată: fiecare spre o țintă aleasă la întâmplare, cu viraje line, fără să iasă din apă, să treacă prin pietre sau unii prin alții; coada unduită în vertex shader, mai repede când peștele înoată mai repede
- **Umbrele și sunetul**
    - Umbrele peștilor, neonilor, plantelor și pietrelor pe nisip, de la lampa acvariului (harta de umbre văzută din lampă)
    - Sunetele: pompa de aer (3D, de la piatra de aer), liniștea camerei, „plop” la hrănire; sub apă, mai înfundat

**Extinderi (la alegere):**

- Bancul de pești (boids) cu cel puțin 1 000 de indivizi simulat pe GPU (transform feedback) și desenat cu instancing direct din buffer-ul simulării (*avansată*)
- Causticele proiectate pe fund (și pe pietre, plante, pești), animate
- Hrănirea la click: raza din cameră intersectată cu suprafața apei; fulgii plutesc, apoi se scufundă; peștii vin la ei și îi mănâncă
- Refracția prin sticlă în post-procesare (cu adâncimea scenei) și culoarea apei după drumul prin apă (*avansată*)
- Camera sub apă, care urmărește un pește, cu efect subacvatic; lampa de noapte

**Nota 10:** bancul simulat cu un compute shader WebGPU (WGSL, storage buffer), cu toți vecinii verificați (sau o grilă spațială), pe lângă varianta WebGL2.

---

## 13. Drumul Bran–Fundata: relief SRTM și vreme

Să se dezvolte o reconstrucție a culoarului Rucăr–Bran din date reale (relief, imagine satelitară, drumul DN73), pe care circulă o mașină condusă de utilizator, cu vremea și anotimpurile schimbătoare.

**Cerințe minime:**

- **Șoseaua**
    - DN73 de la Rucăr la Bran ca spline, cu înălțimea netezită; banda de asfalt (7 m, cu marcaje) extrudată de-a lungul ei, fără să intre în teren sau să plutească vizibil; terenul săpat sub drum
- **Castelul și localitățile**
    - Castelul Bran pe stânca lui, la locul real; panourile localităților la intrarea în fiecare, lângă șosea, cu fața spre cei care vin
- **Mașina**
    - Condusă cu tastatura (accelerație, frână, mers înapoi, bracaj), urmărește înălțimea și înclinarea drumului sau a terenului; roțile se învârt după viteză, cele din față bracează
- **Coliziunea cu terenul**
    - Mașina nu trece prin teren, nu urcă pante prea mari în afara drumului și nu iese din hartă; camera (din spate sau liberă) nu intră în teren
- **HUD-ul**
    - Viteza, altitudinea, kilometrul pe DN73 și localitatea; comenzile și sursele datelor
- **Umbrele și sunetul**
    - Umbrele mașinii, caselor, castelului, pădurii și ale versanților
    - Sunetele: motorul mașinii (turația după viteză și treaptă), vântul (după anotimp), păsările și claxonul (H)

**Extinderi (la alegere):**

- Anotimpuri comutabile, calculate în shader: zăpada după altitudine și pantă, cu o margine neregulată, frunzele fagilor (verzi, aramii, căzute), pe teren și pe arbori (*avansată*)
- Ninsoare cu particule pe GPU, în jurul camerei
- Ceața de vale după altitudine, în post-procesare, cu adâncimea scenei (*avansată*)
- Vegetația instanțiată după imaginea satelitară, pantă și altitudine (brazi sus, fagi jos), doar în jurul camerei
- Noaptea: farurile mașinii (spoturi), castelul luminat, luminile satelor; pilot automat cu viteza după curbe

**Nota 10:** terenul și pădurea desenate în WebGPU (cu anotimpurile în WGSL), pe lângă varianta WebGL2.

---

## 14. Poligon de tancuri și elicoptere

Să se dezvolte un poligon de tragere cu un tanc articulat condus de utilizator și un elicopter care patrulează; tancul trage în ținte cu proiectile balistice.

**Cerințe minime:**

- **Tancul articulat**
    - Șasiul, turela, țeava, șenilele și roțile de rulare, ca ierarhie de transformări; turela se rotește (Q/E) și țeava se ridică sau coboară (R/F, între −6° și +20°)
- **Conducerea**
    - Înainte și înapoi (W/S), virajul cu direcție diferențială (A/D, și pe loc); tancul urmează înălțimea și înclinarea terenului; textura șenilelor se derulează și roțile se învârt după distanța fiecărei șenile; tancul nu trece prin obstacole și ținte și nu iese din poligon
- **Elicopterul**
    - Patrulează pe o traiectorie închisă (spline) la ~45 m deasupra terenului, orientat pe direcția de mers și înclinat în viraje; rotorul principal și cel de coadă se învârt
- **Tragerea**
    - Spațiu trage (reîncărcare 2,5 s); proiectilul zboară balistic din gura țevii; la impact cu terenul, un obstacol sau o țintă apare o explozie, iar ținta lovită se răstoarnă (și se ridică după un timp)
- **Ziua, noaptea și HUD-ul**
    - N comută ziua și noaptea; noaptea, farurile tancului (spoturi)
    - HUD-ul arată viteza, unghiurile turelei și țevii, starea reîncărcării și loviturile
- **Umbrele și sunetul**
    - Umbrele tancului (cu turela și șenilele), ale elicopterului, obstacolelor și țintelor, iar noaptea cele date de lună
    - Sunetele: motorul (tonul după viteză și viraj), zgomotul șenilelor (după viteză), tunul, exploziile (3D, mai încet în depărtare), elicopterul (3D) și vântul

**Extinderi (la alegere):**

- Urmele șenilelor și craterele exploziilor desenate într-o textură persistentă (FBO acumulativ), citită de shaderul terenului (*avansată*)
- Exploziile, fumul de la gura țevii și praful de sub șenile, cu particule pe GPU (transform feedback)
- Vederea termică și cea de noapte, în post-procesare, plus vederea prin ochitor, cu reticul (*avansată*)
- Ochirea automată: click pe o țintă (picking) → turela și țeava se rotesc singure spre ea, cu unghiul balistic
- Farul de căutare al elicopterului, care urmărește tancul noaptea; butoaiele care explodează în lanț; reculul țevii

**Nota 10:** terenul (cu urmele) și tancul desenate în WebGPU, pe lângă varianta WebGL2.

---

## 15. Oraș de jucărie în stil pastel (tema Barbie Land)

Să se dezvolte un oraș de jucărie în culori pastel, generat pe o grilă, cu mașinuțe care circulă, un parc și un personaj controlat de utilizator.

**Cerințe minime:**

- **Orașul pe grilă**
    - Pe fiecare cvartal o casă (trei tipuri, cu fața spre stradă) sau o grădină; pereții și acoperișurile instanțiate, în culori pastel diferite pe instanță; felinare la colțurile cvartalelor; parcul cu fântâna, copaci și bănci
- **Personajul**
    - Mers (W/S, A/D), alergare (Shift) și săritură (Spațiu); brațele și picioarele se balansează în opoziție (ierarhie: corp → umăr / șold); urcă pe gazon și nu trece prin case, fântână și copaci
- **Mașinuțele**
    - Cel puțin 6 mașinuțe circulă pe inelele de străzi (spline închise), pe banda din dreapta, orientate pe direcția de mers; opresc când personajul e în fața lor
- **Roata mare**
    - Se rotește încet; cele 8 cabine sunt agățate la capetele spițelor și rămân verticale
- **Ziua, noaptea și HUD-ul**
    - N comută; noaptea, felinarele (lumini punctuale) și globurile lor aprinse
    - HUD-ul arată comenzile și modul camerei
- **Umbrele și sunetul**
    - Umbrele caselor, copacilor, roții mari, mașinuțelor și ale personajului
    - Sunetele: melodia de fundal (care se poate opri), păsările (ziua), clopoțelul mașinuțelor care așteaptă personajul (3D), click-ul editorului, sclipirile

**Extinderi (la alegere):**

- Toon shading într-un shader propriu: lumina în trepte, luciul și marginea luminoasă tăiate, umbrele cu margine netă (*avansată*)
- Conturul obiectelor din adâncime, în post-procesare
- Editorul de oraș: click pe un cvartal (picking) pune o grădină sau unul din cele trei tipuri de case; click pe același tip îl rotește (*avansată*)
- Sclipiciul pe acoperișuri, roată și personaj, cu bloom
- Tilt-shift și o vedere de sus care se rotește în jurul orașului (aspect de machetă); apa fântânii din particule

**Nota 10:** orașul (instanțele cu culori) și toon shading-ul desenate în WebGPU, pe lângă varianta WebGL2.

---

## 16. Pompei înainte și după erupție

Să se dezvolte o reconstrucție a Pompeiului înainte și după erupția din anul 79, cu trecerea între cele două stări.

**Cerințe minime:**

- Cartier antic (forum, temple, coloane instanțiate, case), Vezuviul în fundal
- Tur liber

**Extinderi (la alegere):**

- Comutare „anul 79” și „azi” (ruine) cu un slider care amestecă texturile
- Erupția cu nor de cenușă și piroclaste (particule pe GPU)
- Ceas solar cu umbre reale
- Pânză de vânt pe tarabe (animație de vârfuri)

---

## 17. Karting la Prejmer

Să se dezvolte un joc de karting pe un circuit (inspirat de pista de la Prejmer), cu fizica mașinii, cronometrare și adversari.

**Cerințe minime:**

- Traseul (preluat din OSM sau desenat ca spline) cu borduri și parapete, kart cu fizică simplă (accelerare, frânare, viraj, derapaj), camera din kart cu volan și bord vizibil

**Extinderi (la alegere):**

- Cronometrare pe tururi, cu „fantoma” celui mai bun tur
- Oglinzi retrovizoare (render-to-texture)
- Urme de cauciuc și fum
- Adversari AI pe spline
- Control cu gamepad (Gamepad API din Emscripten)

---

## 18. Glob interactiv: țări, capitale și relief

Să se dezvolte un glob pământesc interactiv, cu relief, țări și capitale, pe care utilizatorul îl rotește și pe care face click pentru informații.

**Cerințe minime:**

- Sferă texturată (Natural Earth: ape, continente, granițe), relief prin normal map sau displacement, nume de capitale ca text 3D sau billboard
- Rotire și zoom cu mouse-ul

**Extinderi (la alegere):**

- Click pe țară pentru a o evidenția și a afișa date (picking prin textură de ID-uri)
- Linia zi–noapte cu luminile orașelor pe partea întunecată
- Atmosferă (scattering simplificat)
- Zboruri animate pe arce mari între capitale
- Date reale încărcate dintr-un API public (cutremure USGS, ISS live)

---

## 19. Configurator 3D de produs (mașină Dacia sau mobilă)

Să se dezvolte un configurator 3D de produs (de exemplu o mașină Dacia sau o piesă de mobilier), în care utilizatorul schimbă culori, materiale și componente.

**Cerințe minime:**

- Model în showroom, schimbarea culorii și a jantelor din interfață, cameră orbitală, deschiderea ușilor prin click

**Extinderi (la alegere):**

- PBR cu environment map
- Screenshot descărcabil
- Link care salvează configurația în URL
- Funcționează pe telefon (touch)

---

## 20. Mini-joc multiplayer în arenă

Să se dezvolte un mini-joc multiplayer într-o arenă 3D, cu mai mulți jucători conectați în timp real.

**Cerințe minime:**

- 2–4 jucători în aceeași arenă 3D, sincronizați prin WebSocket (server Node minimal, scris de echipă)
- Interpolarea pozițiilor

**Extinderi (la alegere):**

- Proiectile și scor
- Nume deasupra jucătorilor
- Spectator cu cameră liberă
- Lobby

---

## 21. Galaxie cu 1 milion de stele în WebGPU

Să se dezvolte o galaxie cu un milion de stele, simulată și desenată în WebGPU.

**Cerințe minime:**

- Simulare N-body sau de particule în compute shader WGSL, randare ca puncte cu blending aditiv

**Extinderi (la alegere):**

- Coliziunea a două galaxii
- Comparație de FPS cu varianta WebGL2 cu transform feedback
- Bloom
- Parametri live din ImGui

---

## 22. Simulare de fluid sau fum pe GPU

Să se dezvolte o simulare de fluid sau de fum pe GPU, cu care utilizatorul interacționează.

**Cerințe minime:**

- Fluid 2D (stable fluids) pe texturi ping-pong, injectare de vopsea cu mouse-ul

**Extinderi (la alegere):**

- Fum 3D pe un volum mic
- Obstacole desenate de utilizator
- Portare în WebGPU compute

---

## 23. Tur virtual în WebXR (Aula UnitBv sau Biserica Neagră)

Să se dezvolte un tur virtual în WebXR al unei clădiri reale (Aula UnitBv sau Biserica Neagră), vizitabil cu o cască VR sau în browser.

**Cerințe minime:**

- Interior modelat, vizitare cu teleportare
- Rulează în browser normal și în cască VR prin WebXR

**Extinderi (la alegere):**

- Randare stereo corectă pentru fiecare ochi
- Obiecte apucabile cu controlerele
- Puncte de interes cu text

---

## 24. Planetariu și Sistemul Solar la scară

Să se dezvolte un planetariu și un model al Sistemului Solar la scară, cu orbitele calculate din datele reale.

**Cerințe minime:**

- Planete cu texturi NASA (domeniu public), orbite Kepler, timp accelerat
- Cer cu stelele reale din catalogul Hipparcos (mii de puncte instanțiate)

**Extinderi (la alegere):**

- Constelații desenate și numite
- Vederea de pe Pământ, din Brașov, pentru data și ora curentă
- Inelele lui Saturn cu transparență
- Logarithmic depth pentru distanțe mari

---

## 25. Simulator de trafic

Să se dezvolte o aplicație care simulează traficul vehiculelor într-un circuit rutier. Vehiculele trebuie să navigheze autonom, să urmeze regulile de trafic, să reacționeze la alte vehicule și să se miște eficient în circuit.

Accentul se pune pe corectitudinea și realismul simulării.

**Cerințe:**

- **Rețeaua de drumuri**
    - Va exista o rețea prin care vehiculele vor naviga
    - Drumurile vor fi drepte sau curbate (minim 8 drumuri)
    - Vor exista intersecții (minim 4 intersecții)
    - Vor exista rute multiple de la punctul A la punctul B
- **Vehiculele**
    - Vehiculele trebuie să fie autonome
    - Fiecare vehicul trebuie:
        - Să fie instanțiat în scenă
        - Să aleagă o destinație
        - Să navigheze în circuit spre destinația dorită
        - Să ajungă la destinație
    - Odată ajuns la destinație, fie dispare, fie primește o nouă destinație
- **Planificarea rutelor**
    - Vehiculele trebuie să proceseze o rută
    - Se va folosi un algoritm pentru optimizarea rutei alese, din următoarele variante:
        - A*
        - Dijkstra
        - Breadth-First Search
        - NavMesh
- **Regulile de trafic**
    - Vehiculele trebuie să urmeze regulile fundamentale de trafic:
        - Păstrarea benzii
        - Oprirea la lumina roșie
        - Deplasarea la lumina verde
        - Evitarea coliziunii
        - Acordarea priorității de dreapta
- **Intersecțiile**
    - Pot exista intersecții cu sau fără semafor
    - Toate semafoarele sunt automatizate
- **Evitarea coliziunii**
    - Vehiculele:
        - Vin cu sistem de frânare
        - Nu trebuie să intre unul în altul
        - Vor păstra distanța regulamentară între ele
- **Controlul simulării**
    - Vor exista unelte pentru a manipula simularea:
        - Buton de start
        - Buton de pauză
        - Buton de reset
        - Slider pentru viteza simulării
- **Panoul de statistici**
    - Va exista un panou ce dispune de statistici pe parcursul rulării
    - Se va ține cont de:
        - Numărul de vehicule
        - Media timpului petrecut într-o cursă
        - Timpul de așteptare în intersecții
        - Numărul de curse completate
        - Viteza medie a vehiculelor
- **Performanța**
    - Pentru 20 de vehicule, simularea trebuie să ruleze la minim 60 FPS

**Extinderi (la alegere):**

- Ore de vârf și ambuteiaje
- Noaptea cu faruri (spot-uri în UBO)
- Camera din mașină
- Pietoni la treceri
- Harta de căldură a aglomerației randată în textură

---

## 26. Generator de planete

Să se dezvolte o aplicație care generează procedural planete explorabile.

**Cerințe:**

- **Generarea planetelor**
    - Aplicația trebuie să genereze planete din cod
    - O planetă este generată dintr-un seed
    - Un seed diferit înseamnă o planetă diferită
    - Generarea este deterministă; același seed = aceeași planetă
    - Va exista un buton pentru generarea unei planete noi
- **Vizualizarea planetelor**
    - Planeta trebuie să fie un obiect sferic 3D, dar nu o sferă perfectă
    - Vor exista denivelări de teren, munți, văi și zone plane
    - Topologia planetelor va fi optimizată
- **Sistemul de biom**
    - Pe o planetă pot exista diferite biomuri
    - Proiectul va conține cel puțin următoarele:
        - Pădure
        - Câmpie
        - Ocean
        - Deșert
        - Junglă
        - Tundră
- **Explorarea**
    - Planetele vor fi explorabile
    - Utilizatorul poate roti planeta pentru a o vizualiza
    - Utilizatorul poate ateriza și merge pe planetă
    - Mediile se vor încărca dinamic pentru a optimiza resursele
- **Interfața utilizatorului**
    - Aplicația va conține un panou cu următoarele:
        - Buton de generare al planetelor
        - Seed-ul planetei selectate
        - Informații generale despre planetă
- **Performanță**
    - Aplicația trebuie să păstreze minim 60 FPS pe parcursul rulării
    - Se vor folosi tehnici de optimizare precum:
        - Management-ul de memorie
        - Pooling de obiecte
        - Nivel de detaliu determinat de distanță
    - Generarea unei planete are loc în maxim 10 secunde

**Extinderi (la alegere):**

- Nivel de detaliu pe distanță (quadtree pe fețele cubului), vegetație instanțiată cu pooling, atmosferă și apă animată, sistem solar cu mai multe planete

---

## 27. Misiuni de drone

Să se dezvolte o aplicație în care utilizatorii pot programa misiuni pentru drone într-un mediu 3D, cu teren, obstacole și alte obiecte zburătoare.

**Cerințe:**

- **Funcționalitatea dronelor**
    - Se începe de la un grup de cel puțin 15 drone ce zboară deasupra unui teren
    - Dronele își sincronizează zborul și păstrează distanță una față de cealaltă
    - Fiecare dronă are un video feed. Perspectiva lor va fi redată în panoul de control
- **Desemnarea misiunilor**
    - Utilizatorul poate să programeze misiuni
    - Înainte de începerea misiunii, trebuie desenat pe teren traseul ce va fi parcurs de drone
    - Traseul desenat este vizibil pe teren, dar poate fi ascuns printr-un toggle
    - O misiune va fi completată după ce grupul de drone și-a terminat traseul
- **Comportament în misiune**
    - Utilizatorul poate alege ce formație va lua grupul de drone în timpul zborului
    - Formațiunile pot lua forma de:
        - Linie
        - V
        - Cerc
        - Grid
    - Dronele se vor repoziționa treptat (nu instantaneu) pentru a lua noua formă
    - Dacă o dronă e doborâtă sau ștearsă din grup, celelalte drone se vor poziționa pentru a reconstrui forma selectată
- **Obstacole terestre**
    - Pe teren vor exista obstacole (clădiri, copaci etc.)
    - Dronele vor încerca să le evite fără să intre în ele
    - La coliziune, drona va fi doborâtă
    - Vor exista și denivelări cum ar fi dealuri
    - Dronele vor avea o distanță minimă deasupra terenului, și vor ști să se ridice pentru a evita coliziunea cu un deal
- **Obstacole aeriene**
    - În scenă vor exista și păsări pe care dronele încearcă să le evite
    - Coliziunea cu o pasăre va doborî drona
    - Va exista și vânt care bate dintr-o anumită direcție și afectează viteza dronelor
- **Panoul de control**
    - Interfața vizuală trebuie să conțină:
        - Un buton pentru inițializarea unei misiuni noi
        - Un buton pentru începerea misiunii, după ce a fost desenat traseul
        - Butoane care permit selecția formațiunii luate de drone
        - Toggle pentru a ascunde/afișa traseul dronelor
        - Un bord care conține date despre fiecare dronă:
            - Status activ/inactiv
            - Viteza
            - Video feed

**Extinderi (la alegere):**

- Imaginea fiecărei drone randată în textură (render-to-texture), stoluri de păsări (boids), vânt variabil vizibil în iarbă și copaci, reluarea misiunii

---

## 28. Depozit inteligent

Să se dezvolte o aplicație care simulează un depozit automat.

Depozitul dispune de roboți care transportă produse printre rafturi, evitând coliziunea și completând sarcinile optim.

Aplicația permite utilizatorilor să configureze planul depozitului, să genereze comenzi, să monitorizeze activitatea roboților și să analizeze performanța.

**Cerințe:**

- **Planul depozitului**
    - Va exista o scenă ce conține:
        - Rafturi pentru depozitare (minim 50)
        - Stații de primire a produselor (minim 2)
        - Stații de expediere a produselor (minim 2)
        - Pasaje de transport
    - Depozitul este reprezentat ca un graf/grid navigabil
- **Inventarul**
    - Aplicația va avea propriul inventar
    - Fiecare produs va avea:
        - Id
        - Nume
        - Cantitate
        - Locația din depozit
    - Utilizatorul poate să:
        - Adauge produse
        - Șteargă produse
        - Genereze comenzi de primire/livrare
- **Roboți autonomi**
    - Roboții trebuie să opereze independent
    - Vor exista minim 5 roboți
    - Fiecare robot trebuie:
        - Să primească sarcini de ridicare sau expediere de produse
        - Să navigheze printre rafturi la destinație
        - Pentru ridicare:
            - Să obțină produsul livrat
            - Să plaseze produsul pe raft
        - Pentru expediere:
            - Să obțină produsul de pe raft
            - Să trimită produsul spre expediere
        - Să revină la final pentru alte sarcini
- **Navigarea**
    - Roboții trebuie să navigheze prin depozit
    - Pentru navigare se va folosi unul din următorii algoritmi:
        - A*
        - Dijkstra
        - Breadth-First Search
        - NavMesh
- **Programarea sarcinilor**
    - Comenzile generează sarcini
    - Vor exista sarcini de:
        - Primire a produselor
        - Expediere a produselor
    - Sistemul alocă sarcini roboților
    - Posibile strategii de programare:
        - Cel mai apropiat robot
        - Primul robot valabil
        - Coadă de priorități
        - Cea mai scurtă estimare de completare a sarcinilor
- **Evitarea coliziunii**
    - Roboții trebuie să evite coliziunea
    - Posibile variante:
        - Sistem de rezervare
        - Așteptare la intersecții
        - Replanificare dinamică
        - Evitare locală
        - Reguli de trafic
- **Interfața utilizatorului**
    - Vor exista următoarele elemente pentru controlul simulării:
        - Buton de start
        - Buton de pauză
        - Buton de resetare a simulării
        - Slider pentru viteza simulării
- **Panoul de statistici**
    - Vor fi afișate statistici în timp real:
        - Roboții activi
        - Comenzile completate
        - Comenzile în așteptare
        - Timpul mediu de livrare
        - Distanța acoperită de fiecare robot
- **Performanța**
    - Simulatorul trebuie să ruleze fără probleme de performanță pentru minim 10 roboți, 200 de produse în inventar și generare continuă de comenzi

**Extinderi (la alegere):**

- Strategii de alocare comparate în statistici, harta traseelor randată în textură, camera dintr-un robot, încărcarea bateriilor

---

## 29. Recrearea luptelor istorice (Rovine 1395, Hastings 1066, Waterloo 1815)

Să se dezvolte o aplicație care simulează o luptă istorică.

Utilizatorul poate seta parametrii ce afectează armatele, terenul și condițiile de luptă. Armatele vor începe apoi bătălia, urmând tactici prestabilite și un AI de luptă.

Simulatorul va avea plauzibilitate istorică, chiar dacă acuratețea nu este perfectă.

Exemple:

- Bătălia de la Hastings (1066)
- Bătălia de la Rovine (1395)
- Bătălia de la Waterloo (1815)

**Cerințe:**

- **Editor pentru câmpul de luptă**
    - Utilizatorul poate configura circumstanțele câmpului de luptă:
        - Terenul
        - Poziția armatelor
        - Obiectivele
- **Compoziția armatelor**
    - Utilizatorul poate configura tipurile de unități din cadrul armatelor:
        - Infanteria
        - Cavaleria
        - Arcașii (sau echivalentul unităților cu atac la distanță)
- **AI-ul unităților**
    - Unitățile trebuie să aibă comportament autonom. De exemplu:
        - Să se deplaseze către inamic
        - Să atace când se află la distanță suficientă
        - Să se oprească când e blocat
- **Parametrii de tactică**
    - Utilizatorul poate schimba condițiile de luptă înainte ca aceasta să înceapă:
        - Mărimea armatelor
        - Formațiunea
        - Morala armatelor
        - Vremea
        - Plasarea inițială
        - Avantajele de teren
- **Simularea luptelor**
    - Bătălia începe automat în momentul în care armatele se angajează în luptă:
    - Factorii de luptă includ:
        - Puterea de atac
        - Distanța de atac
        - Apărarea
        - Acuratețea
        - Modificatorii de teren
- **Interfața utilizatorului**
    - Vor exista următoarele elemente pentru controlul simulării:
        - Buton de start
        - Buton de pauză
        - Buton pentru resetarea simulării
        - Slider pentru viteza simulării
- **Panou de statistici**
    - Vor fi afișate statistici în timp real:
        - Soldați rămași din fiecare unitate (infanterie, cavalerie etc.)
        - Soldații răniți
        - Timpul scurs
        - Suprafața terenului controlat de fiecare armată
- **Performanța**
    - Simularea trebuie să ruleze fără probleme de performanță pentru minim 100 de unități

**Extinderi (la alegere):**

- Săgeți cu traiectorie balistică pe GPU, praf și fum cu particule, harta teritoriului controlat randată în textură, reluarea bătăliei

---

## 30. Modul de dialog

Să se dezvolte un modul care permite utilizatorilor să creeze, editeze și afișeze dialog într-un program.

Sistemul va dispune de redarea dialogului, opțiuni multiple de răspuns, ramuri de dialog, condiții, evenimente, și persistență.

**Cerințe:**

- **Modelul de date**
    - Dialogul trebuie stocat independent de cod
    - Fișierul dialogului trebuie salvat în format binar
    - Fiecare nod de dialog trebuie să salveze:
        - Textul asociat liniei de dialog
        - Următorul nod
        - Emițătorul (dacă există)
        - Lista alegerilor pentru progresia dialogului (dacă există)
    - Dacă nodul este narațiune, atunci nu va avea emițător
- **Interfața utilizatorului**
    - Interfața trebuie să conțină:
        - Numele emițătorului
        - Portretul (opțional, activat printr-un toggle)
        - Textul
        - Alegeri de răspuns
        - Buton de continuare
    - Proiectul va veni cu cel puțin un design implicit pentru cutia de dialog și alte componente grafice, realizate în Blender sau alt soft de design
- **Dialog ramificat**
    - Jucătorul poate alege una din multiplele variante de răspuns
    - În funcție de răspuns, dialogul va continua pe o altă ramură
- **Dialog condițional**
    - Variantele de dialog pot să depindă de o anumită condiție
    - De exemplu, o variantă poate fi valabilă doar dacă jucătorul:
        - Are un item
        - A completat o sarcină
        - A ales o anumită variantă la o conversație precedentă
- **Evenimente de dialog**
    - Dialogul poate activa diferite evenimente
    - Exemple:
        - Începe/Termină o sarcină
        - Primește/Înmânează un item
        - Deschide magazinul
        - Crește nivelul de experiență al jucătorului
- **Persistență**
    - Starea dialogului trebuie salvată
    - Exemple:
        - Conversația curentă
        - Variantele de răspuns alese
        - Conversațiile completate
- **Editor vizual**
    - Programatorul poate vizualiza dialogurile sub formă de graf de noduri
    - Alegând un nod, programatorul poate edita dialogul asociat acestuia

**Extinderi (la alegere):**

- Personajele se întorc spre jucător și gesticulează
- Camera se apropie în timpul dialogului
- Voce sintetizată (Web Speech)
- Iconițe deasupra personajelor cu sarcini

---

## 31. Sistem meteo

Să se dezvolte un modul care permite tranziția dintre diferite condiții meteorologice.

Sistemul va fi proiectat astfel încât să poată fi integrat în alte proiecte ce implementează vremea.

**Cerințe:**

- **Condiții meteorologice**
    - Sistemul va conține următoarele condiții:
        - Cer senin
        - Cer înnorat
        - Ploaie
        - Ploaie torențială
        - Furtună
        - Ninsoare
        - Ceață
        - Vânt
    - Tranziția dintre diferite condiții se face treptat, nu instantaneu
- **Efecte vizuale**
    - Sistemul va comunica vizual vremea curentă
    - Vor exista următoarele efecte:
        - Stropi de ploaie
        - Fulgi de zăpadă
        - Particule de ceață
        - Particule de nori
        - Fulgere
        - Suprafețe umede
- **Lumina și mediul**
    - Vremea afectează mediul
    - Exemple:
        - Cerul senin vine cu lumină puternică
        - Ploaia vine cu lumină redusă
        - Furtuna vine cu lumină spontană cauzată de fulgere
- **Audio**
    - Condițiile meteorologice sunt complementate de sunete corespunzătoare
    - Exemple: ploaie, vânt, tunet, ambianță de zăpadă
- **Sistemul de vânt**
    - Vântul va afecta cel puțin unul din următoarele elemente din mediu: copacii, iarba, particulele, norii, sau alte obiecte
- **Fulgerele**
    - Fulgerele sunt generate dinamic, nefolosind o animație predefinită
    - Momentul generării este aleatoriu
- **Panoul de control**
    - Aplicația va conține un panou ce permite testarea condițiilor meteorologice
    - Panoul va conține:
        - Buton de pauză al simulării
        - Buton de reset al simulării
        - Slider pentru intensitatea vremii curente
        - Slider pentru tranziția de la o vreme la alta
- **Ciclu automat**
    - Sistemul poate genera propria prognoză pe parcursul unei zile, fără intervenția utilizatorului
    - Prognoza nu trebuie să fie complet realistă, dar se dorește plauzibilitate
- **Performanță**
    - Sistemul trebuie să păstreze minim 60 FPS indiferent de intensitatea condiției meteo active

**Extinderi (la alegere):**

- Bălți care cresc și reflectă cerul, zăpada care se depune pe obiecte, curcubeu, ceață volumetrică în post-procesare

---

## 32. Hartă dinamică

Să se dezvolte o hartă dinamică, ce permite vizualizarea scenei curente de sus printr-o interfață 2D.

**Cerințe:**

- **Randare**
    - Harta trebuie să conțină o reprezentare a scenei active
    - Randarea se actualizează odată cu deplasarea jucătorului
- **Urmărirea jucătorului**
    - Simbolul jucătorului va fi poziționat corect pe hartă, relativ la poziția sa pe scenă
    - Se va folosi un simbol din care reiese și orientarea jucătorului, de exemplu un triunghi
    - Harta va urmări implicit jucătorul
    - Ținta urmărită poate fi configurabilă (player, NPC etc.)
- **Moduri de orientare**
    - Modulul va dispune de 2 moduri:
        - Orientare după jucător: simbolul jucătorului va fi mereu orientat în sus, iar harta se va roti în jurul acestuia
        - Orientare spre nord: harta rămâne fixată, iar simbolul jucătorului se rotește în funcție de orientarea acestuia
- **Zoom**
    - Utilizatorul poate face zoom pe hartă:
        - Printr-un slider
        - Prin rotița mouse-ului
    - Vor fi stabilite limite minime/maxime de zoom
- **Iconițe**
    - Modulul permite configurarea iconițelor pentru obiectele de pe hartă
    - Vor exista iconițe pentru:
        - Jucător
        - Alte personaje
        - Sarcini/obiective
        - Locații
- **Iconițe dinamice**
    - Iconițele apar și dispar pe parcursul jocului
    - Exemple:
        - Când o sarcină începe sau se termină, iconița acesteia va fi actualizată pe hartă
        - Când jucătorul intră într-o locație nouă, iconițele personajelor relevante apar pe hartă
- **Filtru bazat pe distanță**
    - Framework-ul va randa iconițele aflate doar la o anumită distanță
    - Raza randării va fi configurabilă
- **Sistem de direcție**
    - Sistemul permite navigarea spre un obiectiv
    - Jucătorul poate selecta un obiectiv. Harta va indica distanța până acolo și direcția spre acel obiectiv
- **Limitele hărții**
    - Framework-ul ține cont de obiectele aflate la marginea hărții vizibile
    - Când o iconiță iese din raza vizibilității, aceasta ar trebui să dispară treptat, nu instantaneu
- **Fog of war**
    - Modulul poate ascunde zonele neexplorate de jucător
    - Odată ce jucătorul acoperă terenul respectiv, zona devine treptat vizibilă pe hartă
- **Interfața utilizatorului**
    - Interfața vizuală trebuie să conțină cel puțin următoarele:
        - Slider pentru zoom
        - Toggle pentru a afișa/ascunde harta
        - Toggle pentru afișarea hărții în format de minihartă (colț) sau pe tot ecranul
        - Toggle pentru a schimba modul de orientare
    - Vor exista și scurtături configurabile pentru controalele menționate

**Extinderi (la alegere):**

- Relief umbrit pe hartă, trasee desenate pe hartă, busolă 3D, marcaje vizibile și în scenă
