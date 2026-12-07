# Proiect 20 – Mini-joc multiplayer în arenă

**Scop:** un joc 3D pentru 2–4 jucători, fiecare în browserul lui: roboți care plutesc într-o arenă cu ziduri, lăzi
și blocuri, sincronizați printr-un server WebSocket scris de echipă în Node. Fiecare client își mișcă robotul
imediat (local) și trimite poziția de 20 de ori pe secundă; serverul trimite tuturor „instantanee” cu starea
arenei, iar roboții celorlalți se mișcă lin pe ecran prin interpolare, deși pozițiile vin rar și cu întârzieri
variabile. Ca extinderi: proiectile și scor (cu serverul ca arbitru), numele deasupra jucătorilor, spectator cu
cameră liberă, lobby cu mai multe camere de joc.

**Laboratoare pe care se sprijină:** lab03–04 (transformări, cameră), lab05–06 (texturi), lab09 (OBJ, iluminare),
lab10 (UBO), lab11 (instancing, pentru extinderi), lab12 (FBO, post-procesare), lab13–14 (WebGPU, pentru nota 10).

**Cod de bază:** `starter/main.cpp` și `starter/server/server.js` conțin:

- **Arena**: harta din `assets/arena.txt` (mărimea, cutiile – blocuri, ziduri, lăzi, cu înălțimea lor – și punctele
  de apariție), citită la fel de client și de server; modelele (`arena.obj`, podeaua, roboții, tunul, platformele de
  apariție) cu texturile lor. Coliziunile robotului cu cutiile (`Arena::Resolve`, un cerc față de dreptunghiuri) și
  verificarea că segmentul dintre robot și cameră nu intră într-un zid (`Arena::Clear`).
- **Clientul**: robotul propriu, mișcat cu WASD, cu privirea din mouse; camera din spatele robotului, peste umăr;
  cerul cu nori, soarele de după-amiază și 4 proiectoare; sunetele (vântul, plutirea roboților în 3D, intrarea în
  joc, click-urile); panoul de rețea (serverul, numele, ping-ul, latența, variația și pierderile simulate).
- **Legătura WebSocket** din browser prin funcții `EM_JS` (`JsWsOpen`, `JsWsSend`, `JsWsPoll`...): mesajele primite
  așteaptă într-o coadă citită din C++ la fiecare cadru. Clasa `Net` adaugă latență, variație și pierderi simulate,
  ca interpolarea să poată fi testată și pe un singur calculator.
- **Jocul local** (fără server): `LocalServer` rulează în pagină, cu 3 roboți conduși de calculator, și trimite
  exact mesajele pe care trebuie să le trimită serverul. Așa clientul se poate scrie și testa înainte de server.
- **Serverul** (`server.js`, fără nicio dependență, deci fără `npm install`): handshake-ul WebSocket (RFC 6455),
  citirea și scrierea cadrelor, ping / pong, închiderea, camerele, culorile, punctele de apariție, bucla de 30 de
  pași pe secundă. Opțional servește și paginile jocului (`--static`).

Modelele și texturile din `assets/` sunt generate de `make_assets.py`. Sunetele din `assets/sunete/` sunt generate
de `python tools/sound_kit.py p20_multiplayer`.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p20_multiplayer`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p20_multiplayer` și `emrun build/web/bin/p20_multiplayer.html`. Fără server,
   jocul pornește local, cu 3 boți.
3. Instalați [Node.js](https://nodejs.org) (orice versiune LTS) și porniți serverul din folderul proiectului:
   `node starter/server/server.js`. În pagină apăsați „Conectare la server” (adresa implicită e
   `ws://<calculatorul paginii>:8080`).
4. Pentru mai mulți jucători în rețeaua locală: `node starter/server/server.js --static ../../build/web/bin` servește
   și pagina; colegii deschid `http://<ip-ul vostru>:8080/p20_multiplayer.html?server=ws://<ip-ul vostru>:8080&nume=Ana`.
   Pe un singur calculator, deschideți pagina în două ferestre.
5. Lucrați în `proiecte/p20_multiplayer/starter/` (`main.cpp` și `server/server.js`). Locurile de completat sunt
   marcate cu `TODO (cerinta N)`.

## Noțiuni teoretice

**WebSocket.** O conexiune permanentă, în ambele sensuri, între pagină și server, care începe ca o cerere HTTP
(„Upgrade: websocket”). Serverul răspunde cu cheia clientului lipită de un GUID fix, trecută prin SHA-1 și Base64;
de aici încolo datele circulă în cadre: un octet cu tipul (text, binar, închidere, ping, pong), lungimea (7 biți, sau
16 / 64 de biți în plus) și, de la client, o cheie de 4 octeți cu care sunt mascate datele (XOR). Mesajele jocului
sunt text: o literă (tipul) și câmpuri separate prin spațiu; protocolul complet e la începutul lui `server.js`.

**Client și server.** Fiecare jucător își mută robotul local, fără să aștepte serverul (altfel fiecare apăsare de
tastă s-ar simți cu întârzierea rețelei), și trimite poziția de 20 de ori pe secundă, nu la fiecare cadru (60+ pe
secundă ar încărca rețeaua fără folos). Serverul păstrează ultima poziție a fiecăruia și trimite tuturor, tot de 20
de ori pe secundă, un instantaneu cu toți jucătorii și ora serverului. Pentru tot ce trebuie să fie corect pentru
toți (loviturile, viața, scorul), serverul decide: altfel fiecare client ar putea spune „l-am nimerit”.

**Interpolarea.** Pozițiile celorlalți vin la 50 ms una de alta, cu întârzieri variabile, iar unele se pierd. Dacă
robotul ar fi desenat direct în ultima poziție primită, ar sări. În loc de asta, fiecare client îi desenează pe
ceilalți puțin în trecut (de exemplu cu 100 ms), la un moment pentru care are deja instantaneele de dinainte și de
după, și interpolează între ele. Momentul se măsoară pe ceasul serverului: clientul ține diferența dintre ceasul
său și ora din instantanee, netezită. Dacă lipsește instantaneul următor, extrapolează scurt cu ultima viteză.

**Sincronizarea în timp și testarea.** Pe un singur calculator, rețeaua e aproape instantanee. Panoul de rețea
adaugă o întârziere, o variație aleatoare și pierderi de pachete (doar pentru poziții și instantanee), ca efectul
interpolării să se vadă: fără ea, roboții sacadează; cu ea, se mișcă lin.

## Rezultatul așteptat

![Proiect 20 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare, jocul local cu 3 boți: arena cu blocurile, zidurile și lăzile, roboții colorați cu numele
și viața deasupra, tabela de scor și panoul de lobby și rețea.*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Serverul** (`server/server.js`): la intrarea în arenă trimite noului jucător `W` (id-ul, culoarea, locul de
   apariție, ora) și câte un `N` pentru fiecare jucător deja prezent, iar tuturor un `N` despre cel nou; păstrează
   pozițiile primite (`P`), validate; trimite tuturor instantaneele (`S`) de 20 de ori pe secundă; la ieșire, `L`.
2. **Clientul**: trimite poziția de 20 de ori pe secundă; tratează `N` (jucător nou), `L` (a ieșit) și `S`
   (instantaneele, păstrate pentru fiecare robot străin). 2–4 jucători se văd unul pe altul, în browsere diferite.
3. **Interpolarea** pozițiilor (și a orientării), cu desenarea „în trecut” pe ceasul serverului și extrapolare scurtă
   la pachete pierdute; se verifică cu latența, variația și pierderile din panou.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele roboților și ale zidurilor din soare;
sunetele: plutirea roboților (în 3D, din poziția fiecăruia), intrarea în joc, vântul, interfața.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Proiectile și scor, cu serverul autoritar: el simulează proiectilele, decide loviturile, viața și reapariția
  (*avansată*).
- Numele (și viața) deasupra jucătorilor.
- Spectator cu cameră liberă.
- Lobby: mai multe camere de joc, cel mult 4 jucători în fiecare, intrare ca jucător sau ca spectator, chat.
- Altele: link de invitație, exploziile cu particule, afișarea pozițiilor „brute” lângă cele interpolate, ping-ul.

**Nota 10:** desenarea arenei și a roboților în WebGPU (cu umbre), pe lângă varianta WebGL2.

## Indicații

- Scrieți întâi clientul (cerințele 2 și 3), cu jocul local: `LocalServer` trimite deja mesajele corecte. Apoi
  serverul (cerința 1), care trebuie să trimită exact aceleași mesaje; clientul nu se mai schimbă.
- Mesajele `S` trebuie trimise tuturor clienților din cameră, inclusiv celui care a trimis poziția; clientul își
  ignoră propria poziție din instantaneu (o are deja, mai nouă).
- Numerele din mesaje: `toFixed(2)` pentru poziții și `toFixed(3)` pentru unghiuri și timp țin mesajele scurte.
  Pe server, verificați orice valoare primită (`Number.isFinite`): un client greșit (sau rău intenționat) poate
  trimite orice.
- Unghiurile se interpolează pe drumul cel mai scurt (de la 179° la −179° sunt 2°, nu 358°): `AngleLerp`.
- Un instantaneu care ajunge după unul mai nou (pachetele pot sosi în altă ordine) se ignoră.
- Pentru `setNoDelay(true)` și de ce contează la jocuri, căutați „algoritmul lui Nagle”.

## Resurse

- [RFC 6455 – The WebSocket Protocol](https://datatracker.ietf.org/doc/html/rfc6455) și [WebSocket – MDN](https://developer.mozilla.org/en-US/docs/Web/API/WebSocket)
- [Writing WebSocket servers – MDN](https://developer.mozilla.org/en-US/docs/Web/API/WebSockets_API/Writing_WebSocket_servers)
- [Gabriel Gambetta – Fast-Paced Multiplayer (client-side prediction, entity interpolation)](https://www.gabrielgambetta.com/client-server-game-architecture.html)
- [Valve – Source Multiplayer Networking](https://developer.valvesoftware.com/wiki/Source_Multiplayer_Networking)
- [Emscripten: interacțiunea cu JavaScript (EM_JS)](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
