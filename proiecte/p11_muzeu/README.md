# Proiect 11 – Muzeu virtual de istorie naturală

**Scop:** un muzeu de istorie naturală (inspirat de Muzeul „Grigore Antipa”) cu trei săli: dinozaurii și
alte fosile, păsările în vitrine și o dioramă cu fundal pictat. Fiecare exponat stă pe un podium sau
soclu, are lumina lui (un spot) și o plăcuță cu informații; vizitatorul se plimbă pe jos, dă click pe un
exponat ca să-l vadă în detaliu și poate asculta un ghid audio. Proiectul exersează multe lumini spot cu un
număr limitat de locuri în UBO, picking-ul, transparența și animația de vârfuri (skinning, morph targets).

**Laboratoare pe care se sprijină:** lab07 (instancing), lab08 (cameră), lab09 (OBJ, iluminare), lab10 (UBO,
lumini spot), lab12 (FBO: picking), lab14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` construiește clădirea (sălile de 28 m lățime, ușile dintre ele, nișa
dioramei cu podeaua înălțată) și încarcă exponatele, deocamdată așezate în șir pe podea și luminate doar de
plafoniere. Camera e liberă (WASD/QE, click dreapta + mouse) și trece prin pereți.

Exponatele sunt descrise în `assets/exponate.txt` (o linie: `cheie|titlu|subtitlu|descriere`, UTF-8); pentru
fiecare cheie există modelul `<cheie>.obj` (scheletele folosesc textura `os.png`, păsările `<cheie>.png`) și
plăcuța gata scrisă `placuta_<cheie>.png`. Diorama are trei straturi pictate, cu transparență:
`diorama_cer.png`, `diorama_munti.png`, `diorama_arbori.png`. Totul e generat din cod de `make_assets.py`
(modelele sunt simplificate: forma generală, nu o reconstrucție științifică). Așezarea: x spre dreapta (est),
z de la sala dinozaurilor (z = −42…−12) prin sala păsărilor (−12…12) la sala dioramelor (12…36), y în sus.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p11_muzeu`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p11_muzeu` și `emrun build/web/bin/p11_muzeu.html`.
3. Lucrați în `proiecte/p11_muzeu/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Multe lumini, puține locuri.** Blocul uniform `Frame` are loc pentru 8 spoturi, iar shaderul le parcurge pe
toate pentru fiecare pixel. Un muzeu are însă zeci de exponate, fiecare cu spotul lui. Soluția clasică:
în fiecare cadru se aleg luminile care contează (cele mai apropiate de vizitator, cele din sala lui), restul
se ignoră; de departe nu se observă. Un spot are poziție, direcție și două unghiuri: în interiorul conului mic
lumina e plină, între conul mic și cel mare scade lin.

**Picking.** Exponatele se desenează într-un FBO separat, fiecare cu culoarea dată de numărul lui; pixelul de
sub mouse, citit cu `glReadPixels`, spune ce exponat a fost atins. Metoda merge pentru orice formă (un schelet
are mult „gol” printre oase, deci o sferă de selecție ar fi prea grosieră).

**Transparența.** Sticla vitrinelor se desenează după toate obiectele opace, cu amestec (`GL_BLEND`,
`SRC_ALPHA, ONE_MINUS_SRC_ALPHA`) și fără scriere în adâncime, ca să nu ascundă ce e în spatele ei.

**Skinning.** Un mesh deformabil (crocodilul) are un „schelet” de oase; fiecare vârf aparține de unul sau două
oase, cu ponderi. În vertex shader, poziția vârfului = suma ponderată a pozițiilor date de matricile oaselor.
Oasele formează un lanț: matricea fiecăruia e matricea părintelui × rotația în jurul articulației lui, deci o
rotație mică pe fiecare os dă o unduire a cozii.

**Morph targets.** Alt mod de a anima vârfuri: fiecare vârf are mai multe poziții (de exemplu aripile jos și
aripile sus), iar shaderul le amestecă cu o pondere care se schimbă în timp (`mix(a, b, w)`).

**Paralaxa în dioramă.** Un fundal plat arată plat când te miști. Dacă îl împărțim în straturi (cer, dealuri,
arbori) și „așezăm” fiecare strat la altă adâncime în spatele dreptunghiului, raza din cameră prin pixel
intersectează fiecare strat în alt loc: straturile apropiate se mișcă mai mult decât cele depărtate.

## Rezultatul așteptat

![Proiect 11 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: sala dinozaurilor (Deinotherium, stegozaurul, dinozaurul carnivor, pterozaurul atârnat);
în colț, diorama savanei, cu fundalul în paralaxă și crocodilul animat.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Exponatele.** Scheletele pe podiumuri, pterozaurul atârnat de tavan, amonitul pe soclu, păsările în
   vitrine de sticlă transparente, animalele în dioramă; fiecare orientat spre vizitator.
2. **Luminile.** Un spot pentru fiecare exponat, pe măsura lui; în fiecare cadru, cele mai apropiate 8 în UBO
   (fără „pâlpâiri” deranjante când se schimbă lista), plus o lumină slabă de ambianță în săli.
3. **Plăcuțele.** Plăcuța fiecărui exponat (`placuta_<cheie>.png`) pe un stâlp mic, în fața lui, înclinată
   spre vizitator.
4. **Vizitatorul.** Mers pe jos la înălțimea ochilor, privire cu mouse-ul, coliziune cu pereții (între săli doar
   prin uși), cu podiumurile și vitrinele, cu alunecare de-a lungul peretelui.
5. **HUD-ul.** Sala curentă și exponatul cel mai apropiat (titlul, subtitlul); comenzile.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele exponatelor și soclurilor sub luminile
din tavan; sunetele: ecoul slab al sălii, pașii și un click la alegerea unui exponat (ghidul audio rămâne
extindere).

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Click pe un exponat (picking): panoul cu detaliile și rotirea lui în vitrină (*avansată* dacă e prin FBO de id-uri).
- Animale animate: skinning pe GPU (crocodilul, cu un lanț de oase) sau morph targets (aripile unei păsări)
  (*avansată*).
- Ghidul audio: textul exponatului citit de sinteza vocală a browserului (`speechSynthesis`, apelată din C++ cu
  `EM_JS`) și un semnal Web Audio la intrarea în sală.
- Diorama cu fundal pictat în paralaxă (trei straturi, un singur shader).
- Iluminarea de seară (doar spoturile) și un bloom discret pe exponatul selectat.

**Nota 10:** sala dinozaurilor (sau tot muzeul) desenată în WebGPU, cu spoturile într-un storage buffer (toate,
nu doar 8), pe lângă varianta WebGL2.

## Indicații

- Exponatele mari stau pe podiumuri de 0,6 m; un podium „bun” e cât amprenta scheletului plus ~0,5 m pe fiecare
  parte (Deinotherium: ~4,4 × 9,4 m; dinozaurul carnivor: ~3,4 × 12,4 m).
- Coliziunea: o funcție `Walkable(x, z)` (în interiorul sălilor, nu prea aproape de pereții dintre săli decât
  în dreptul ușii, nu peste podiumuri) și mișcarea încercată separat pe x și pe z dă alunecarea pe perete.
- Pentru spoturi: poziția pe tavan, puțin spre mijlocul sălii, cu direcția spre centrul exponatului; conul
  exterior de 20° la vitrine și 30–35° la schelete.
- `EM_JS(void, Vorbeste, (const char* text), { const u = new SpeechSynthesisUtterance(UTF8ToString(text));
  u.lang = 'ro-RO'; speechSynthesis.speak(u); });` și apoi `Vorbeste("...")` din C++. Browserul permite sunetul
  doar după o interacțiune a utilizatorului (un click sau o tastă).
- Indicii oaselor și ponderile pot sta în atributul de culoare al vârfului (`Vertex::color`), iar a doua
  poziție a unui morph target în `Vertex::tangent`: nu trebuie schimbat formatul mesh-ului.

## Resurse

- [Muzeul Național de Istorie Naturală „Grigore Antipa”](https://www.antipa.ro)
- [Learn OpenGL – Light casters (spot)](https://learnopengl.com/Lighting/Light-casters)
- [Learn OpenGL – Skeletal Animation](https://learnopengl.com/Guest-Articles/2020/Skeletal-Animation)
- [MDN – Web Speech API](https://developer.mozilla.org/en-US/docs/Web/API/Web_Speech_API) și [Web Audio API](https://developer.mozilla.org/en-US/docs/Web/API/Web_Audio_API)
- [Emscripten – EM_JS](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
