# Proiect 30 – Modul de dialog

**Scop:** un modul de dialog pentru jocuri: dialogurile se scriu și se salvează separat de cod (într-un fișier
binar), se afișează într-o cutie de dialog cu numele și portretul vorbitorului, se ramifică după alegerile
jucătorului, depind de condiții (obiecte, sarcini, alegeri anterioare), declanșează evenimente (sarcini,
obiecte, magazin, experiență) și își păstrează starea între sesiuni. Un editor vizual arată dialogurile ca graf
de noduri și le modifică.

**Laboratoare pe care se sprijină:** lab05–06 (texturi, atlas), lab08 (cameră), lab09 (OBJ, iluminare),
lab10 (UBO), lab12 (FBO, post-procesare), lab13–14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` conține lumea și citirea dialogurilor; conversațiile merg, dar liniar:

- **Satul Valea Mare** (teren, drum, patru case, fântâna, fieraria, taraba, gardul cu poarta spre pădure) și
  **patru personaje**: bătrânul Toma, Ilie fierarul, Ana negustoreasa, Radu paznicul. Jucătorul merge cu WASD
  (Shift: aleargă) și vorbește cu personajul din fața lui (E); camera îl urmărește din spate.
- **Modelul de date** (`Condition`, `Event`, `Choice`, `Node`, `Entry`, `Dialogue`, `DialogDB`) și citirea
  fișierului binar `assets/dialoguri.dlg` (`LoadDialogs`, cu `Reader`). Un nod are vorbitorul (−1 = narațiune),
  textul, nodul următor (−1 = sfârșit), poziția în editor, evenimentele și alegerile; o alegere are textul,
  nodul la care duce, condițiile și evenimentele. Intrările dialogului aleg nodul de început după condiții.
- **Starea jocului** (`GameState`: bani, experiență, obiecte, sarcini, semnale, alegeri făcute, conversații
  terminate, conversația curentă) și funcțiile pentru browser: `storage::Save` / `Load` / `Remove`
  (localStorage), `storage::Download` (descarcă un fișier), `storage::Speak` (voce sintetizată, Web Speech).
- Conversația: `StartDialogue`, `EnterNode`, `Choose`, `Continue`, `EndDialogue`; textul apare literă cu literă,
  cu un sunet scurt de „voce”. Deocamdată conversația pornește din nodul 0, toate alegerile sunt vizibile, iar
  condițiile și evenimentele nu au efect. Jurnalul (J) arată sarcinile și obiectele, magazinul Anei se deschide
  cu evenimentul „deschide magazinul”.

Modelele, texturile și grafica interfeței din `assets/` sunt generate de `make_assets.py` (modele proprii,
low-poly; grafica desenată din cod, cu PIL): personajul în părți (`om_haine.obj`, `om_rest.obj`, `par.obj`,
brațele `brat_*.obj`, cu pivotul în umăr, ca să poată gesticula) și accesoriile (`barba`, `coif`, `basma`,
`sort`), casa, fântâna, copacul, gardul, poarta, banca, nicovala, taraba, stânca, minereul, inelul, semnele
`!` și `?`; atlasul `sat.png`, `iarba.png`, `drum.png`; **designul implicit al interfeței**: `cutie_dialog.png`
(pergamentul cu ramă și ornamente), `nume.png` (plăcuța cu numele), `buton.png` (fundalul unei alegeri) și
portretele `portret_*.png`. Tot `make_assets.py` scrie `dialoguri.dlg`. Sunetele din `assets/sunete/` (păsările,
vântul, pașii, ciocanul fierarului, „vocea”, foaia întoarsă, obiectul primit, banii, sarcina, nivelul nou, poarta,
click-ul) sunt generate de `python tools/sound_kit.py p30_dialog`.

**Formatul binar** (little-endian; `str` = `u16` lungime + octeții UTF-8):

```
"DLG1"  u32 versiune (1)
u32 n  n x personaj  { str nume, str portret }                     (personajul 0 = jucătorul)
u32 n  n x obiect    { str id, str nume, i32 preț }
u32 n  n x sarcină   { str id, str titlu, str descriere }
u32 n  n x dialog    { str id, str titlu, i32 personaj,
                       u32 n  n x intrare { u32 nc  nc x condiție, i32 nod },
                       u32 n  n x nod { i32 vorbitor, str text, i32 următor, f32 x, f32 y,
                                        u32 ne  ne x eveniment,
                                        u32 na  na x alegere { str text, i32 următor,
                                                               u32 nc  nc x condiție, u32 ne  ne x eveniment } } }
condiție  { u8 tip, str cheie, i32 valoare, u8 negată }
eveniment { u8 tip, str cheie, i32 valoare }
```

Tipurile de condiții: mereu, are obiectul, sarcina activă, sarcina terminată, a ales (`dialog:nod:alegere`),
semnal, nivel minim, bani minim, a vorbit cu. Tipurile de evenimente: începe sarcina, termină sarcina, primește
obiect, dă obiectul, deschide magazinul, experiență, bani, semnal.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p30_dialog`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p30_dialog` și `emrun build/web/bin/p30_dialog.html`.
3. Lucrați în `proiecte/p30_dialog/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**Dialogul ca graf.** Fiecare replică este un nod; nodurile fără alegeri merg la nodul următor, iar cele cu
alegeri se ramifică. Graful nu trebuie să fie arbore: ramurile se pot reuni (de exemplu „mai spune-mi o dată”
duce înapoi), iar o conversație poate avea mai multe *intrări*, alese după starea jocului, ca personajul să-și
amintească ce s-a întâmplat.

**Date separate de cod.** Textele și logica dialogului stau într-un fișier, nu în `main.cpp`: scriitorul le
poate schimba fără recompilare, iar editorul le salvează în același format. Un format binar se citește repede și
compact; unul cu antet („DLG1” + versiune) poate fi verificat și extins. Pentru șiruri scriem întâi lungimea,
apoi octeții.

**Condiții și evenimente.** O condiție este o întrebare despre starea jocului (are inelul? sarcina e terminată?
a ales varianta X?), iar un eveniment o schimbă (primește obiectul, începe sarcina). Starea jocului este, deci,
singura legătură dintre dialog și restul jocului; salvând-o (inclusiv nodul curent), jocul se reia exact de unde
a rămas.

**Interfața.** Cutia de dialog este o fereastră ImGui fără fundal, peste care desenăm imaginile din assets cu
`ImDrawList::AddImage`; butoanele sunt `InvisibleButton`-uri cu imaginea și textul desenate deasupra. Textul care
apare literă cu literă dă ritm conversației; prima apăsare a butonului de continuare afișează tot textul, a doua
trece mai departe.

## Rezultatul așteptat

![Proiect 30 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare: conversația cu bătrânul Toma, camera apropiată, cutia de dialog cu portretul și
alegerile.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Fișierul binar și persistența.** Editorul salvează dialogurile în același format binar din care se citesc
   (`WriteDialogs`); starea jocului (conversația curentă, alegerile făcute, conversațiile terminate, obiectele,
   sarcinile) se salvează și se reîncarcă (`WriteState` / `LoadState`, în browser cu `storage::Save`).
2. **Interfața dialogului.** Numele vorbitorului, portretul (activat dintr-un toggle), textul, alegerile de
   răspuns și butonul de continuare, cu designul implicit din assets (cutia, plăcuța, butoanele).
3. **Dialogul ramificat.** Alegerea duce pe altă ramură, iar alegerile se rețin; conversația pornește de la prima
   intrare cu condițiile îndeplinite.
4. **Condiții și evenimente.** Alegerile (și intrările) depind de condiții; nodurile și alegerile declanșează
   evenimente: încep / termină sarcini, dau / primesc obiecte, deschid magazinul, cresc experiența.
5. **Editorul vizual.** Dialogul ca graf de noduri; alegând un nod, i se editează textul, vorbitorul, legăturile,
   alegerile, condițiile și evenimentele; salvarea în fișierul binar.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele caselor, copacilor, gardului și
personajelor; sunetele: păsările și vântul, pașii, ciocanul fierarului (3D), „vocea” literelor, foaia întoarsă,
obiectele, banii, sarcinile, nivelul nou, poarta.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Personajele se întorc spre jucător și gesticulează când vorbesc.
- Camera se apropie în timpul dialogului (peste umărul jucătorului), cu tranziție lină.
- Vocea sintetizată (Web Speech, `storage::Speak`), cu altă voce / înălțime pentru fiecare personaj.
- Semnele de deasupra personajelor: „!” (sarcină nouă) și „?” (sarcină de predat), calculate parcurgând graful
  dialogului doar pe alegerile disponibile (*avansată*).
- Validarea în editor: noduri la care nu se ajunge, legături spre noduri inexistente, chei de obiecte / sarcini
  necunoscute (*avansată*).

**Nota 10:** desenarea satului și a personajelor în WebGPU, sau cutia de dialog desenată direct cu shadere
(9-slice pentru ramă, text din atlas de fonturi), pe lângă varianta WebGL2.

## Indicații

- Scrieți `WriteDialogs` oglindind `LoadDialogs` câmp cu câmp; verificați cu `LoadDialogs(WriteDialogs(db), copie)`.
- Cheia alegerilor făcute (`dialog:nod:alegere`) depinde de indici: dacă ștergeți un nod în editor, refaceți
  legăturile (`next`, alegerile, intrările) care arătau după el.
- localStorage păstrează doar text: datele binare se codifică (base64), cum face deja `storage::Save`.
- Imaginile încărcate cu `LoadTexture` sunt întoarse pentru OpenGL: în `AddImage` folosiți `uv0 = (0, 1)`,
  `uv1 = (1, 0)`.
- Fontul implicit ImGui nu are diacritice; textele dialogurilor sunt fără diacritice (sau încărcați un font
  liber, cu licența lui).

## Resurse

- [Dear ImGui – ImDrawList (AddImage, AddBezierCubic)](https://github.com/ocornut/imgui/blob/master/imgui.h)
- [MDN – Web Storage API (localStorage)](https://developer.mozilla.org/en-US/docs/Web/API/Web_Storage_API)
- [MDN – Web Speech API (SpeechSynthesis)](https://developer.mozilla.org/en-US/docs/Web/API/SpeechSynthesis)
- [Emscripten – EM_JS (apeluri JavaScript din C++)](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
