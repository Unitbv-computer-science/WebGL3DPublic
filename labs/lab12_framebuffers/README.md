# Laborator 12 – Framebuffer și post-procesare

**Scop:** randarea în textură (*framebuffer objects*), efecte de post-procesare pe tot ecranul,
selecția obiectelor cu mouse-ul (*picking*), antialiasing cu framebuffer multisample și efectul *bloom*.

**Curs asociat:** C9 – Framebuffer și post-procesare.

**Cod de bază:** `starter/main.cpp` desenează direct pe ecran o scenă cu 9 obiecte (cutiile se rotesc) și
3 lămpi (sfere fără iluminare). Shaderele `fullscreen.vert` și `post.frag` sunt pregătite pentru un pătrat
care acoperă tot ecranul (`geometry::Quad()`).


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab12_framebuffers`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab12_framebuffers` și `emrun build/web/bin/lab12_framebuffers.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab12_framebuffers/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Framebuffer objects.** Implicit desenăm pe canvas. Un *framebuffer object* (FBO) ne lasă să desenăm
într-o textură: `glGenFramebuffers`, `glBindFramebuffer(GL_FRAMEBUFFER, fbo)`, apoi atașăm o textură de
culoare (`glFramebufferTexture2D`, `GL_COLOR_ATTACHMENT0`) și un *renderbuffer* de adâncime
(`glFramebufferRenderbuffer`, `GL_DEPTH_ATTACHMENT`). `glCheckFramebufferStatus` trebuie să întoarcă
`GL_FRAMEBUFFER_COMPLETE`. Textura rezultată se poate citi apoi în orice shader.

**Post-procesare.** Scena se desenează în FBO, apoi pe ecran se desenează un singur pătrat care acoperă
tot canvas-ul, cu un fragment shader care citește textura scenei și o modifică: tonuri de gri, negativ sau
un nucleu de convoluție 3×3 (blur, sharpen, Sobel), care citește și pixelii vecini.

**Picking.** Pentru a afla obiectul de sub mouse, desenăm scena într-un FBO separat, cu un shader care
scrie în loc de culoare numărul obiectului. `glReadPixels` citește pixelul de sub cursor. Mouse-ul are
originea sus, framebuffer-ul jos, iar pe ecranele HiDPI framebuffer-ul are mai mulți pixeli decât
fereastra.

**MSAA.** În WebGL2 texturile nu pot fi multisample. Desenăm într-un FBO cu renderbuffere multisample
(`glRenderbufferStorageMultisample`), apoi copiem rezultatul într-un FBO cu textură
(`glBlitFramebuffer`), operație numită *resolve*.

**Bloom.** Zonele foarte luminoase par să strălucească: păstrăm doar pixelii peste un prag, îi încețoșăm
cu un blur gaussian separabil (orizontal, apoi vertical, de mai multe ori, la rezoluție redusă) și adunăm
rezultatul peste imaginea inițială.

## Rezultatul așteptat

![Laborator 12 – Framebuffer și post-procesare – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Randare în textură (2 p).** Creați un framebuffer cu o textură de culoare `GL_RGBA8` (atașată la
   `GL_COLOR_ATTACHMENT0`) și un renderbuffer `GL_DEPTH_COMPONENT24`, de dimensiunea ferestrei; verificați
   `glCheckFramebufferStatus`. Desenați scena în el, apoi, pe ecran, doar pătratul cu textura scenei. Din
   ImGui: fără efect, tonuri de gri, negativ. Recreați framebuffer-ul în `OnResize`.
2. **Efecte cu nucleu 3×3 (2 p).** Blur, sharpen și contur (Sobel), cu `uTexelSize = 1 / dimensiune`
   pentru a citi pixelii vecini.
3. **Picking (2 p).** La click stânga pe scenă (nu pe ImGui), desenați scena într-un alt framebuffer cu un
   shader care scrie numărul obiectului (`uObjectId / 255.0` în canalul roșu) și citiți pixelul de sub mouse
   cu `glReadPixels`. Evidențiați obiectul selectat (`uHighlight`) și afișați-l în ImGui.
4. **MSAA (2 p).** Un framebuffer cu renderbuffere multisample (`glRenderbufferStorageMultisample`, 4
   eșantioane, cel mult `GL_MAX_SAMPLES`), în care desenați scena; copiați apoi rezultatul în framebuffer-ul
   cu textură cu `glBlitFramebuffer`. Comparați marginile cutiilor cu și fără MSAA.
5. **Bloom (2 p).** La jumătate de rezoluție: păstrați doar pixelii mai luminoși decât un prag, aplicați
   un blur gaussian separabil (orizontal, apoi vertical, în două framebuffere, de mai multe ori) și adunați
   rezultatul peste imagine. Din ImGui: intensitatea, pragul, numărul de treceri.

## Bonus

- Efect „vinietă” sau aberație cromatică (canalele R, G, B citite cu offset-uri diferite).
- Picking fără blocare: `glReadPixels` într-un `GL_PIXEL_PACK_BUFFER` și citirea rezultatului peste un
  cadru, după un `glFenceSync`.

## Indicații

- Texturile WebGL2 nu pot fi multisample: de aceea framebuffer-ul MSAA are doar renderbuffere, iar pentru
  a citi imaginea în shader este nevoie de *resolve* (`glBlitFramebuffer`) într-un framebuffer cu textură.
- După desenarea în framebuffer, reveniți la ecran cu `glBindFramebuffer(GL_FRAMEBUFFER, 0)` și
  `glViewport(0, 0, Width(), Height())`. Viewport-ul nu se schimbă singur odată cu framebuffer-ul.
- Mouse-ul este în pixeli CSS, cu originea sus; framebuffer-ul poate avea mai mulți pixeli (ecrane HiDPI)
  și are originea jos. Convertiți cu dimensiunea ferestrei (`glfwGetWindowSize`).
- `glReadPixels` așteaptă terminarea desenării: în picking îl apelăm doar la click, nu la fiecare cadru.
- `webgl3d::gl::Framebuffer` din engine face același lucru ca cerința 1, dar cu textură `RGBA16F`.
  Scrieți-l aici de mână, ca să vedeți fiecare pas.

## Resurse

- [WebGL2 Fundamentals – Render to texture](https://webgl2fundamentals.org/webgl/lessons/webgl-render-to-texture.html)
- [WebGL2 Fundamentals – Image processing](https://webgl2fundamentals.org/webgl/lessons/webgl-image-processing.html)
- [WebGL2 Fundamentals – Picking](https://webgl2fundamentals.org/webgl/lessons/webgl-picking.html)
- [Learn OpenGL – Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers)
- [Learn OpenGL – Bloom](https://learnopengl.com/Advanced-Lighting/Bloom)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
