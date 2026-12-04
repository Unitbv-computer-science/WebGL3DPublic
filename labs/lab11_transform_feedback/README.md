# Laborator 11 – Transform feedback: particule pe GPU

**Scop:** actualizarea datelor direct pe GPU cu *transform feedback*: ieșirile unui vertex shader sunt
scrise într-un buffer, fără rasterizare. Aplicație: un sistem de sute de mii de particule.

**Curs asociat:** C8 – Transform feedback și calcul pe GPU în WebGL2.

**Cod de bază:** `starter/main.cpp` simulează pe CPU o fântână de particule (poziție, viteză, vârstă,
durată de viață: `struct Particle`, 32 de octeți). La fiecare cadru, bucla din `OnUpdate` actualizează
toate particulele și trimite bufferul întreg cu `glBufferSubData`; desenarea folosește `GL_POINTS`.
`update.vert` și `update.frag` sunt schelete, încă nefolosite.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab11_transform_feedback`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab11_transform_feedback` și `emrun build/web/bin/lab11_transform_feedback.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab11_transform_feedback/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Simularea pe CPU.** Un sistem de particule actualizat în C++ trebuie trimis la placa video la fiecare
cadru (`glBufferSubData`). La sute de mii de particule, bucla de pe CPU și transferul ajung să conteze mai
mult decât desenarea.

**Transform feedback.** WebGL2 nu are compute shadere, dar poate capta ieșirile unui vertex shader într-un
buffer. Variabilele de ieșire captate se aleg *înainte* de link, cu `glTransformFeedbackVaryings(program,
n, nume, GL_INTERLEAVED_ATTRIBS)`. La rulare: `glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, destinatie)`,
`glBeginTransformFeedback(GL_POINTS)`, `glDrawArrays`, `glEndTransformFeedback()`. Cu
`glEnable(GL_RASTERIZER_DISCARD)` nu se desenează nimic, doar se calculează.

**Ping-pong.** Un buffer nu poate fi citit și scris în același apel. Folosim două: în cadrul curent citim
din A și scriem în B, în cadrul următor invers. Fiecare buffer are un VAO pentru actualizare și unul pentru
desenare.

**Particule fără CPU.** Fiecare particulă are poziție, viteză, vârstă și durată de viață. Vertex
shader-ul de actualizare aplică gravitația (`v += g·dt`, `p += v·dt`), iar când vârsta depășește durata de
viață, particula renaște la emițător cu o viteză aleatoare. Numerele aleatoare se obțin dintr-o funcție
*hash* de `gl_VertexID` și timp. Desenarea folosește aceleași buffere, cu `GL_POINTS` și blending aditiv.

## Rezultatul așteptat

![Laborator 11 – Transform feedback: particule pe GPU – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Programul de actualizare (3 p).** Completați `update.vert`: integrare Euler
   (`viteza += acceleratie * dt`, `pozitia += viteza * dt`, `varsta += dt`). În C++, creați programul cu
   `CompileShader` (din codul de bază), `glCreateProgram`, `glAttachShader` și
   `glTransformFeedbackVaryings(program, 4, {"vPosition", "vVelocity", "vAge", "vLife"},
   GL_INTERLEAVED_ATTRIBS)` **înainte** de `glLinkProgram`.
2. **Ping-pong (2 p).** Două buffere cu particule și două VAO-uri (fiecare citește din bufferul lui). La
   fiecare cadru: `glEnable(GL_RASTERIZER_DISCARD)`, VAO-ul sursă, `glBindBufferBase(
   GL_TRANSFORM_FEEDBACK_BUFFER, 0, destinatie)`, `glBeginTransformFeedback(GL_POINTS)`,
   `glDrawArrays(GL_POINTS, 0, count)`, `glEndTransformFeedback()`; apoi desenați din destinație și
   inversați rolurile. Ștergeți actualizarea pe CPU.
3. **Renașterea pe GPU (2 p).** Când `varsta >= viata`, particula renaște în `uEmitter`, cu o direcție
   aleatoare într-un con. GLSL nu are `rand()`: folosiți o funcție *hash*, de exemplu
   `fract(sin(n) * 43758.5453)`, cu `n` calculat din `gl_VertexID` și `uTime`. Poziția emitter-ului și
   viteza se aleg din ImGui (sau emitter-ul se mișcă pe un cerc).
4. **Desenarea (2 p).** Particule rotunde și moi: în `render.frag`, distanța de la `gl_PointCoord` la
   centru dă transparența (`discard` în afara cercului). Culoarea și transparența depind de vârstă.
   Folosiți blending aditiv (`glBlendFunc(GL_ONE, GL_ONE)`); de ce nu trebuie sortare?
5. **Forțe și comparație (1 p).** Gravitația și vântul ca uniforme din ImGui. Notați în raport numărul
   maxim de particule la 60 de cadre/s pe CPU (codul de bază) și pe GPU.

## Bonus

- Coliziune cu podeaua: dacă `y < 0`, particula ricoșează (`viteza.y = -viteza.y * 0.5`).
- Citiți o dată pe secundă bufferul înapoi cu `glGetBufferSubData` și afișați câte particule sunt vii.
  Atenție: citirea sincronă oprește procesorul până termină GPU-ul.

## Indicații

- Ordinea din `glTransformFeedbackVaryings` stabilește ordinea în buffer: cu `GL_INTERLEAVED_ATTRIBS`,
  pentru fiecare vârf se scriu `vPosition`, `vVelocity`, `vAge`, `vLife`, exact ca în `struct Particle`.
- Un buffer nu poate fi în același timp sursă de atribute și destinație de transform feedback. După
  `glEndTransformFeedback`, dezlegați-l cu `glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, 0)`, altfel
  WebGL refuză desenarea din el.
- Un program WebGL are nevoie și de fragment shader, chiar dacă rasterizarea este oprită.
- La pornire, particulele au vârste negative diferite și apar treptat; altfel ar porni toate în același
  cadru, ca o explozie.
- `gl_PointSize` este în pixeli; împărțirea la distanța față de cameră (`-viewPosition.z`) micșorează
  particulele îndepărtate.

## Resurse

- [WebGL2 Fundamentals – GPGPU (include transform feedback)](https://webgl2fundamentals.org/webgl/lessons/webgl-gpgpu.html)
- [MDN – WebGLTransformFeedback](https://developer.mozilla.org/en-US/docs/Web/API/WebGLTransformFeedback)
- [Khronos wiki – Transform Feedback](https://www.khronos.org/opengl/wiki/Transform_Feedback)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
