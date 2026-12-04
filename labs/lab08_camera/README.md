# Laborator 8 – Cameră, proiecție și transparență

**Scop:** camera controlată din tastatură și mouse în browser (inclusiv *pointer lock*), parametrii
proiecției și precizia bufferului de adâncime, obiecte transparente cu blending.

**Curs asociat:** C5 – Transformări, cameră și proiecție (recapitulare SMMG3D, specificul web).

**Cod de bază:** `starter/main.cpp` desenează o scenă 3D (podea, 25 de cutii, un dreptunghi roșu lipit de
podea și 5 panouri de sticlă colorată cu alpha 0.4) văzută de o cameră fixă (`webgl3d::Camera`). Fără
blending, panourile apar opace.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab08_camera`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab08_camera` și `emrun build/web/bin/lab08_camera.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab08_camera/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Transformările (recapitulare).** Un vârf trece prin trei matrici: *model* (din spațiul obiectului în
lume), *view* (din lume în spațiul camerei) și *projection* (din spațiul camerei în *clip space*):
`gl_Position = P · V · M · poziție`. Matricea view se obține cu `glm::lookAt(poziție, poziție + direcție,
sus)`, iar direcția se calculează din unghiurile *yaw* și *pitch*, ca în SMMG3D.

**Proiecția perspectivă** are patru parametri: unghiul de vizualizare (FOV), raportul de aspect al
canvas-ului și planele *near* și *far*. Bufferul de adâncime nu are aceeași precizie peste tot: aproape de
near este foarte fină, iar spre far devine grosieră. Un near prea mic face ca suprafețe apropiate să se
„bată” între ele (*z-fighting*). Regula practică: near cât mai mare și far cât mai mic.

**Mouse-ul în browser.** Pagina primește evenimentele mouse-ului doar cât timp cursorul este deasupra
canvas-ului. Pentru o cameră *first person* fără limită de rotație, browserul oferă *pointer lock*
(`emscripten_request_pointerlock` din `emscripten/html5.h`): cursorul dispare și primim doar deplasările.
Cererea este acceptată doar ca răspuns la un click al utilizatorului; Esc o anulează.

**Transparența.** Cu blending activat (`glEnable(GL_BLEND)`,
`glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`), culoarea nouă se amestecă cu cea din framebuffer după
alpha. Rezultatul depinde de ordine: obiectele opace se desenează primele, apoi cele transparente, sortate de
la cel mai depărtat la cel mai apropiat, cu scrierea în depth buffer oprită (`glDepthMask(GL_FALSE)`).

## Rezultatul așteptat

![Laborator 8 – Cameră, proiecție și transparență – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Deplasarea camerei (1 p).** Folosiți `webgl3d::CameraController` (cunoscut din SMMG3D): W/A/S/D,
   Q/E, click dreapta + mouse, rotița pentru FOV. Nu mișcați camera cât timp ImGui folosește tastatura
   (`Input::GuiWantsKeyboard`).
2. **Pointer lock (3 p).** La click stânga pe scenă (nu pe ImGui), cereți
   `emscripten_request_pointerlock("#canvas", EM_TRUE)` din `<emscripten/html5.h>`. În pointer lock,
   cursorul nu se mai mișcă: înregistrați cu `emscripten_set_mousemove_callback` o funcție care adună
   `movementX` și `movementY` cât timp `emscripten_get_pointerlock_status` spune că lock-ul este activ, și
   rotiți camera cu ele în `OnUpdate`. Escape iese din pointer lock.
3. **Proiecția (2 p).** Din ImGui: perspectivă sau ortografică, FOV (respectiv înălțimea volumului
   ortografic), near și far (slider-e logaritmice). Afișați raportul far/near. Cu near = 0.0001 și
   far = 100 000, ce se întâmplă cu dreptunghiul roșu aflat la 1 mm deasupra podelei? De ce contează mai
   mult near decât far?
4. **Transparența (3 p).** Activați blending-ul (`glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`) și
   desenați panourile **după** obiectele opace, sortate de la cel mai depărtat la cel mai apropiat de
   cameră, cu `glDepthMask(GL_FALSE)`. Adăugați checkbox-uri care opresc sortarea și care lasă panourile
   să scrie adâncimea; explicați ce se vede greșit în fiecare caz.
5. **Blending aditiv (1 p).** Cu un checkbox, folosiți `glBlendFunc(GL_SRC_ALPHA, GL_ONE)`. De ce aici
   ordinea nu mai contează?

## Bonus

- Afișați în ImGui coordonatele de ecran ale centrului fiecărui panou (`glm::project`) sau desenați un
  „vizor” la mijlocul ecranului cât timp pointer lock-ul este activ.
- Sortarea după distanța până la centru greșește pentru obiecte mari care se intersectează. Găsiți o poziție
  a camerei unde se vede eroarea.

## Indicații

- Browserul acordă pointer lock-ul doar în timpul unui eveniment generat de utilizator (click, tastă).
  `OnUpdate` nu rulează într-un astfel de eveniment, de aceea al doilea argument (`deferUntilInEventHandler`)
  este `EM_TRUE`: cererea se execută la următorul eveniment (eliberarea butonului).
- Callback-ul de mouse primește `void* userData`: transmiteți `this` și convertiți-l înapoi la clasa
  voastră. Întoarceți `EM_FALSE` ca evenimentul să ajungă în continuare la GLFW și ImGui.
- Testul de adâncime rămâne activ pentru panouri (cutiile le ascund), dar fără scriere în bufferul de
  adâncime panourile nu se mai ascund între ele.
- `Mesh` creează obiecte WebGL în constructor; aplicația este `static`, deci membrii de tip `Mesh` sunt
  `std::optional` și se construiesc în `OnInit`, după crearea contextului.
- Podeaua este împărțită în 30×30 de celule: cu doar două triunghiuri uriașe, care trec prin spatele
  camerei, unele implementări (de exemplu rasterizatorul software SwiftShader) desenau podeaua greșit.

## Resurse

- [WebGL2 Fundamentals – Cameras](https://webgl2fundamentals.org/webgl/lessons/webgl-3d-camera.html)
- [Learn OpenGL – Camera](https://learnopengl.com/Getting-started/Camera)
- [Learn OpenGL – Blending](https://learnopengl.com/Advanced-OpenGL/Blending)
- [MDN – Pointer Lock API](https://developer.mozilla.org/en-US/docs/Web/API/Pointer_Lock_API)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
