# Proiect 32 – Hartă dinamică

**Scop:** un modul de hartă pentru jocuri, care arată scena curentă de sus într-o interfață 2D: harta urmărește
jucătorul (sau alt personaj), se orientează după el sau spre nord, are zoom, iconițe configurabile care apar și
dispar odată cu jocul, filtru după distanță, estompare la margine, navigare spre un obiectiv, fog of war și
scurtături configurabile; se poate afișa ca minihartă în colț sau pe tot ecranul.

**Laboratoare pe care se sprijină:** lab05–06 (texturi), lab08 (cameră, proiecția ortografică), lab09 (OBJ,
iluminare), lab10 (UBO, instanțiere), lab11 (cer), lab12 (FBO, randare în textură), lab13–14 (WebGPU, pentru
nota 10).

**Cod de bază:** `starter/main.cpp` conține jocul; harta are doar cadrul:

- **Insula** (600 × 600 m, teren procedural cu mască radială, plaje, stânci, marea) cu șase locații: Satul Vadu
  (case, fântână), Moara de pe deal, Portul (debarcader, barcă), Turnul de veghe, Ruinele și Padurea Neagră;
  drumurile dintre ele, peste 600 de copaci și brazi (instanțiați), stânci, cerul cu nori.
- **Jucătorul**: WASD (Shift: aleargă), coliziuni cu casele, copacii și apa, camera din spate (C schimbă modul),
  pașii, traseul parcurs. F8 îl teleportează lângă ținta navigării (pentru testare).
- **Personajele**: localnicii se plimbă în jurul casei lor, negustorul merge din locație în locație; E vorbește
  cu cel mai apropiat. **Sarcinile** (cufărul pierdut, lemnele pentru moară, semnalul din turn): devin disponibile
  când îți cunoști personajul (și sarcina cerută e gata), obiectivul se găsește, apoi se predă.
- **Iconițele** (`IconStyle`: forma, culoarea, mărimea, vizibilă, eticheta; `MapIcon`: tipul, poziția,
  orientarea, eticheta, starea, estomparea) cu chei stabile: 100+ personaje, 200+ obiectivele sarcinilor, 300+
  sarcinile la personaje, 400+ locațiile. Deocamdată se văd doar locațiile descoperite (fără filtru).
- **Harta**: textura în care se randează (`mapTarget`, FBO 512 × 512), textura fog of war (128 × 128), conversia
  lume → hartă (`ToMap`), widget-ul (fereastră ImGui fără decorațiuni, cu `AddImageQuad`, clip, scara, nordul),
  busola de jos, panoul de configurare, scurtăturile (`keys`, `KeyName`). Deocamdată textura e goală, harta nu se
  rotește și nu are zoom.

Modelele și texturile din `assets/` sunt generate de `make_assets.py` (modele proprii, low-poly): omul, casa,
turnul, moara, ruinele, cufărul, lemnele, steagul, fântâna, copacul, bradul, stânca, barca, debarcaderul, atlasul
`harta.png`, detaliul terenului `teren.png` și `apa.png`. Sunetele din `assets/sunete/` (păsările, vântul,
valurile, pașii, click-ul, ping-ul navigării, sarcina nouă, sarcina terminată, locația nouă, cufărul) sunt
generate de `python tools/sound_kit.py p32_harta`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p32_harta`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p32_harta` și `emrun build/web/bin/p32_harta.html`.
3. Lucrați în `proiecte/p32_harta/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Harta ca randare în textură.** Cea mai fidelă hartă este chiar scena, văzută de sus cu o cameră ortografică
(fără perspectivă: distanțele pe hartă sunt proporționale cu cele din lume). Se randează într-un framebuffer, iar
textura lui se afișează în interfață. Camera hărții stă deasupra țintei urmărite, deci harta „merge” odată cu
jucătorul.

**Rotația fără altă randare.** Dacă harta se randează mereu cu nordul în sus, dar acoperă un pătrat de √2 ori mai
mare decât fereastra, orice rotație a ferestrei încape în ea. Pentru fiecare colț al ferestrei calculăm punctul
din lume (rotația inversă), apoi coordonatele lui în textură; `ImDrawList::AddImageQuad` desenează patrulaterul
cu aceste coordonate. Aceeași transformare (lume → hartă: translație, rotație, scară) poziționează iconițele.

**Iconițe cu stare.** Fiecare iconiță are o cheie stabilă (personajul 3, sarcina 1...) și o opacitate care se
apropie treptat de 1 sau 0; regulile jocului spun doar dacă *ar trebui* să se vadă. Astfel aparițiile,
dispariția la ieșirea din rază și schimbarea tipului (din „!” în „?”) sunt line, fără cod special.

**Fog of war.** O grilă de valori 0..1 peste insulă (cât de explorată e fiecare celulă), urcată în fiecare cadru
într-o textură mică (RGBA, cu alpha = 1 − explorat) desenată peste hartă. Filtrarea liniară a texturii rotunjește
marginile zonelor descoperite.

## Rezultatul așteptat

![Proiect 32 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: cufărul găsit la ruine, minihartă orientată după jucător, cu fog of war, relieful umbrit
și săgeata spre personajul la care se predă sarcina.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Randarea hărții.** Harta conține scena activă (teren, drumuri, clădiri, copaci, apă), randată de sus și
   actualizată odată cu deplasarea jucătorului.
2. **Jucătorul, orientarea, zoomul.** Simbolul jucătorului (un triunghi care arată orientarea) e la poziția
   corectă; harta urmărește jucătorul, iar ținta urmărită se poate schimba (un personaj); modurile „după jucător”
   și „spre nord”; zoom cu slider și cu rotița mouse-ului, între limite.
3. **Iconițele.** Configurabile (forma, culoarea, mărimea) pentru jucător, personaje, sarcini, obiective și
   locații; dinamice (apar la începutul unei sarcini, la descoperirea unei locații cu personajele ei, se schimbă
   la terminarea sarcinii); filtrul după distanță (rază configurabilă) și estomparea treptată la ieșirea din rază
   și la marginea hărții.
4. **Navigarea.** Jucătorul alege un obiectiv (clic pe hartă sau din listă); harta arată direcția și distanța
   până la el, și când obiectivul e în afara hărții (săgeată pe margine).
5. **Fog of war.** Zonele neexplorate sunt ascunse; terenul parcurs devine treptat vizibil.
6. **Interfața.** Slider pentru zoom, comutatoare pentru afișarea hărții, minihartă / ecran complet și modul de
   orientare; scurtături configurabile pentru toate acestea.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele caselor, copacilor, turnului și
personajelor; sunetele: păsările, vântul, valurile din port (3D), pașii, click-ul comutatoarelor, ping-ul
navigării, sarcina nouă / terminată, locația descoperită, cufărul.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Relief umbrit pe hartă (lumina oblică, din nord-vest).
- Traseul parcurs desenat pe hartă.
- Busolă 3D: o săgeată deasupra jucătorului spre obiectiv.
- Marcaje vizibile și în scenă (un stâlp de lumină la obiectiv, steagurile locațiilor).
- Harta pe tot ecranul cu deplasare (drag) și puncte de interes adăugate de jucător (*avansată*).
- Drumul cel mai scurt până la obiectiv (A* pe o grilă a insulei, ocolind apa și obstacolele), desenat pe hartă
  (*avansată*).

**Nota 10:** randarea hărții în WebGPU (inclusiv fog of war în shader, din textura de explorare), pe lângă
varianta WebGL2.

## Indicații

- Textura unui framebuffer are originea jos: un punct mai la nord (z mai mic) are `v` mai mare.
- Pentru taste, `Input::WasKeyPressed` cu toate codurile GLFW (de la `GLFW_KEY_SPACE` la `GLFW_KEY_LAST`)
  găsește prima tastă apăsată, pentru reasignare.
- Rotița mouse-ului se citește din `ImGui::GetIO().MouseWheel` doar când mouse-ul e deasupra hărții
  (`IsItemHovered` pe un `InvisibleButton`), ca să nu se amestece cu camera.
- Randarea hărții costă cât o randare a scenei: desenați doar ce se vede de sus (fără personaje, cer, particule);
  la nevoie, actualizați-o o dată la câteva cadre.

## Resurse

- [Dear ImGui – ImDrawList (AddImageQuad, PushClipRect)](https://github.com/ocornut/imgui/blob/master/imgui.h)
- [LearnOpenGL – Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers)
- [Red Blob Games – introducere în A*](https://www.redblobgames.com/pathfinding/a-star/introduction.html)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
