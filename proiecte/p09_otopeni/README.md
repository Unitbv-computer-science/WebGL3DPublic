# Proiect 9 – Aeroportul Otopeni: turn de control și trafic

**Scop:** un aeroport cu două piste paralele de 3,5 km, inspirat de Otopeni: căile de rulare, platforma cu
porți, terminalul, turnul de control și hangarele. Avioanele fac un ciclu complet (pushback, rulare,
decolare, aterizare, rulare înapoi la o poartă) pe trasee predefinite, iar din cabina turnului
controlorul vede pistele și un monitor cu radarul. Proiectul exersează animația pe trasee, instancing-ul
(sute de balize), randarea într-o textură folosită pe un obiect din scenă, picking-ul și particulele.

**Laboratoare pe care se sprijină:** lab04 (geometrie generată), lab07 (instancing), lab08 (cameră, skybox),
lab09 (OBJ, iluminare), lab10 (UBO, lumini), lab11 (particule), lab12 (FBO: randare în textură, picking),
lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` desenează iarba, cele două piste (`assets/pista.png`, repetată la
fiecare 90 m), platforma (`beton.png`), terminalul cu 7 porți, turnul de control, patru hangare și șase
avioane parcate la porți (`avion.obj`, ~38 m, un model propriu cu o livrea inventată). Camera e liberă
(WASD/QE, click dreapta + mouse); `N` schimbă ziua cu noaptea. Structurile `Waypoint` și `Aircraft` și
constantele asezării (pistele, căile de rulare, porțile, cabina turnului) sunt deja în cod, iar `AddStrip`
construiește o bandă texturată între două puncte.

Asezarea (x spre est, de-a lungul pistelor; z spre sud): pista de nord la z = −600 m (plecări, decolare spre
vest), pista de sud la z = 600 m (sosiri, aterizare spre est), calea de rulare paralelă la z = −480 m,
platforma în fața terminalului (z între −45 și 105 m), cu două benzi: ieșirea spre est (z = −30) și
intrarea spre vest (z = −5). Texturile și modelele sunt generate de `make_assets.py`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p09_otopeni`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p09_otopeni` și `emrun build/web/bin/p09_otopeni.html`.
3. Lucrați în `proiecte/p09_otopeni/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Mișcarea pe un traseu.** Un traseu e o listă de puncte, fiecare cu viteza dorită la sosire. Avionul
accelerează sau frânează cu valori limitate, iar ca să ajungă la punct cu viteza cerută începe să frâneze la
timp: viteza maximă la distanța d este `sqrt(v_țintă² + 2·a·d)`. Direcția se rotește treptat spre punct (viraj
limitat), deci avionul descrie curbe, nu colțuri. La pushback avionul merge cu spatele: direcția rămâne
aceeași, doar poziția se mișcă.

**Mașina de stări.** Fiecare avion are o stare (la poartă, pushback, rulare, decolare, aterizare, rulare
spre poartă); la capătul traseului se construiește traseul stării următoare. Așa se leagă trasee scurte și
simple într-un ciclu fără sfârșit.

**Evitarea coliziunilor pe sol.** O regulă simplă: un avion se oprește dacă alt avion de pe sol e la mai puțin
de ~75 m în direcția lui de mers. Ca să nu se blocheze reciproc la nesfârșit (două avioane față în față),
după un timp limită regula se ignoră.

**Randarea în textură pe un obiect din scenă.** Radarul este scena desenată de sus, cu o cameră ortografică,
într-un FBO; textura de culoare a FBO-ului se folosește apoi ca textură obișnuită pe ecranul monitorului din
turn. În fiecare cadru: întâi FBO-ul (alt viewport, altă cameră în UBO), apoi scena principală.

**Sute de balize.** Balizele sunt cutii mici emisive desenate cu instancing (o matrice și o culoare pe
instanță); doar câteva lumini adevărate (stâlpii platformei, farurile) sunt în UBO. Clipirea (girofarul,
„iepurele”) înseamnă culori pe instanță actualizate în fiecare cadru.

## Rezultatul așteptat

![Proiect 9 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: platforma ziua, cu două avioane la pushback; în colț, vederea din turn noaptea, cu balizele și monitorul radarului.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Aeroportul.** Căile de rulare (paralela de nord, intrările în capetele pistei, legăturile cu platforma și
   cu pista de sud) și pragurile pistelor, cu texturile lor, fără „z-fighting” cu iarba.
2. **Mișcarea pe trasee.** Avioanele parcurg liste de puncte cu accelerare și frânare limitate, viraje line
   și pushback cu spatele; tangajul urmează urcarea sau coborârea.
3. **Traficul.** Ciclul complet pentru cel puțin 4 avioane: poartă → pushback → rulare → decolare →
   aterizare → rulare → altă poartă liberă; pe sol, un avion se oprește în spatele altuia.
4. **Vederea din turn.** Tasta 2: camera în cabina turnului (poziție fixă, privirea cu mouse-ul), iar turnul
   nu se mai desenează (camera e în el); tasta 1 revine la camera liberă.
5. **HUD-ul.** Lista traficului: indicativul, starea, viteza în noduri, altitudinea în picioare; ora și zi/noapte.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele avioanelor, terminalului, turnului,
hangarelor și stâlpilor de iluminat; sunetele: motoarele fiecărui avion (3D, după viteză), vântul, ploaia și
semnalul de anunț la decolări.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Radarul: vederea de sus randată într-o textură (FBO) și afișată pe un monitor din cabina turnului, cu raza
  care se rotește (*avansată*).
- Balizele: sute de lumini instanțiate (marginile și axul pistelor, pragurile verzi și roșii, căile de rulare
  albastre, rampa de apropiere) și luminile intermitente care aleargă spre prag.
- Selectarea unui avion cu click și urmărirea lui (din spate sau din cabină), plus selectarea din listă.
- Vremea: ploaie cu particule în jurul camerei, ceață, pistă udă (mai lucioasă) (*avansată*).
- Luminile avioanelor: navigație (roșu / verde), girofarul, farurile de aterizare ca lumini spot.

**Nota 10:** traficul simulat într-un compute shader WebGPU (zeci de avioane, pozițiile scrise într-un buffer
citit apoi de randare), sau radarul randat în WebGPU, pe lângă varianta WebGL2.

## Indicații

- Avionul privește spre −Z; pentru un vector de mers `d`, unghiul de direcție este `atan2(−d.x, −d.z)`, iar
  diferența de unghi se aduce în (−π, π] cu `std::remainder(diferență, 2π)`.
- Panta de apropiere de 3° înseamnă ~52 m de înălțime pe kilometru; atingerea e la ~300 m după prag.
- Pentru FBO-ul radarului: `FrameUniforms::SetCamera(view, projection, position)` cu `glm::ortho` și
  `Upload()`, apoi desenarea; la scena principală camera se setează din nou. Dezlegați textura radarului
  (`glBindTexture(GL_TEXTURE_2D, 0)`) înainte să desenați din nou în FBO-ul ei.
- Un `InstanceBuffer` se leagă de VAO-ul unui singur mesh: pentru trei seturi de lumini folosiți trei mesh-uri.
- Click pe avion: raza din cameră (`ScreenRay`) și o sferă de ~20 m în jurul fiecărui avion.

## Resurse

- [Learn OpenGL – Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers)
- [Learn OpenGL – Instancing](https://learnopengl.com/Advanced-OpenGL/Instancing)
- [FAA – Airport Lighting (Aeronautical Information Manual, cap. 2)](https://www.faa.gov/air_traffic/publications/atpubs/aim_html/chap2_section_1.html)
- [SKYbrary – Runway Markings](https://skybrary.aero/articles/runway-markings)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
