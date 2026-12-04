# Laborator 2 – Shadere și variabile uniforme

**Scop:** compilarea și legarea shaderelor cu funcțiile WebGL2 (fără clasa `Shader` din engine), tratarea
erorilor de compilare și trimiterea datelor din C++ în shadere prin variabile uniforme: scalari, vectori,
tablouri.

**Curs asociat:** C2 – De la OpenGL 3.3 la WebGL2 (GLSL ES 3.00, precizie).

**Cod de bază:** `starter/main.cpp` compilează `point.vert` și `point.frag` cu `glCreateShader`,
`glShaderSource`, `glCompileShader`, `glLinkProgram` și desenează un punct albastru. Pozițiile,
dimensiunile și culorile sunt scrise direct în shadere.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab02_uniforms`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab02_uniforms` și `emrun build/web/bin/lab02_uniforms.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab02_uniforms/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Programul de shadere.** Fiecare shader se creează cu `glCreateShader`, primește codul sursă cu
`glShaderSource` și se compilează cu `glCompileShader`. Vertex shader-ul și fragment shader-ul se leagă apoi
într-un *program* (`glAttachShader`, `glLinkProgram`), activat cu `glUseProgram`. Compilarea poate eșua fără
niciun mesaj vizibil: starea se citește cu `glGetShaderiv(..., GL_COMPILE_STATUS)`, iar textul erorii cu
`glGetShaderInfoLog`. Același lucru pentru link (`glGetProgramiv`, `glGetProgramInfoLog`).

**Variabile uniforme.** O variabilă `uniform` are aceeași valoare pentru toate vârfurile și fragmentele
unui apel de desenare. Din C++ îi aflăm locația cu `glGetUniformLocation(program, "uNume")` și o setăm cu
funcția potrivită tipului: `glUniform1f`, `glUniform2f`, `glUniform4fv`, `glUniformMatrix4fv` etc. Un tablou
(`uniform vec2 uOffsets[5];`) se setează dintr-un singur apel, cu `glUniform2fv(locatie, 5, date)`. Locația
este -1 dacă variabila nu există sau a fost eliminată de compilator pentru că nu e folosită.

**Precizia în GLSL ES.** În fragment shader nu există o precizie implicită pentru `float`: trebuie scris
`precision mediump float;` sau `highp`. `mediump` garantează doar aproximativ 10 biți de mantisă. Pe
plăcile video desktop toate preciziile sunt de fapt 32 de biți, dar pe telefoane diferența se vede (de
exemplu la coordonate mari sau la culori calculate cu multe operații).

**Coordonate normalizate.** `gl_Position` este exprimat în NDC: x și y între −1 și 1, cu originea în
centrul canvas-ului. Mouse-ul vine în pixeli, cu originea în colțul din stânga sus, deci trebuie convertit
înainte de a fi trimis în shader.

## Rezultatul așteptat

![Laborator 2 – Shadere și variabile uniforme – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Erori de compilare (2 p).** Completați `CompileShader` și `LinkProgram`: verificați
   `GL_COMPILE_STATUS` / `GL_LINK_STATUS`, citiți mesajul cu `glGetShaderInfoLog` / `glGetProgramInfoLog`
   și afișați-l cu `webgl3d::log::Error`. Testați: ștergeți un `;` din shader și verificați mesajul din
   caseta roșie a paginii.
2. **Poziție și dimensiune (3 p).** Declarați `uniform vec2 uPosition` și `uniform float uPointSize` în vertex
   shader. Aflați locațiile o singură dată (`glGetUniformLocation` în `OnInit`) și trimiteți valorile la fiecare
   cadru (`glUniform2f`, `glUniform1f`). Poziția se modifică din ImGui (`DragFloat2`) și cu click stânga pe
   canvas (transformați coordonatele mouse-ului din pixeli în NDC).
3. **Tablou de culori (2 p).** În fragment shader: `uniform vec4 uColors[3]` și `uniform int uIndex`.
   Trimiteți toate cele 3 culori cu un singur apel `glUniform4fv(locatie, 3, ...)`. Culorile se editează cu
   `ImGui::ColorEdit4`, iar indicele se alege cu `ImGui::RadioButton`.
4. **Precizie (2 p).** Cu `glGetShaderPrecisionFormat`, aflați intervalul și numărul de biți pentru
   `GL_HIGH_FLOAT` și `GL_MEDIUM_FLOAT` în fragment shader și afișați-le în ImGui. Explicați de ce
   fragment shader-ul trebuie să declare `precision mediump float;` și ce s-ar întâmpla pe un telefon cu
   `lowp`.
5. **Șir de puncte (1 p).** Cu un checkbox activat, desenați N puncte pe o linie orizontală (N din
   `ImGui::SliderInt`), cu un apel `glDrawArrays` pentru fiecare punct. Între apeluri schimbați `uPosition`
   și `uIndex`, astfel încât culorile să alterneze.

## Bonus

- Înlocuiți `uniform int uIndex` cu un `uniform bool` și observați ce funcție `glUniform*` trebuie folosită.
- Comparați cu clasa `webgl3d::gl::Shader` din engine (`engine/src/gl/Shader.cpp`): ce face în plus
  (cache de locații) și de ce `Set()` folosește temporar `glUseProgram` (WebGL2 nu are `glProgramUniform*`).

## Indicații

- `glUniform*` modifică programul activ: apelați `glUseProgram(program)` înainte.
- O uniformă declarată dar nefolosită în shader este eliminată de compilator, iar `glGetUniformLocation`
  întoarce −1. Apelurile `glUniform*` cu locația −1 sunt ignorate, fără eroare.
- Pentru tablouri, `glGetUniformLocation(program, "uColors")` dă locația primului element.

## Resurse

- [WebGL2 Fundamentals – Shaders and GLSL](https://webgl2fundamentals.org/webgl/lessons/webgl-shaders-and-glsl.html)
- [Khronos – GLSL ES 3.00 (specificația)](https://registry.khronos.org/OpenGL/specs/es/3.0/GLSL_ES_Specification_3.00.pdf)
- [MDN – uniform](https://developer.mozilla.org/en-US/docs/Web/API/WebGL2RenderingContext/uniform)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
