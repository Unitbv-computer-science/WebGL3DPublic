# Laborator 4 – Indici și mai multe obiecte cu VAO-uri

**Scop:** desenarea indexată (`glDrawElements`) pentru a refolosi vârfurile comune, generarea geometriei
în C++, mai multe obiecte desenate cu VAO-uri diferite și conturul obiectelor fără `glPolygonMode`.

**Curs asociat:** C3 – Date de vârf (index buffer, VAO).

**Cod de bază:** `starter/main.cpp` desenează un pentagon din 5 triunghiuri colorate cu `glDrawArrays`.
Centrul și vârfurile de pe margine se repetă în buffer: 15 vârfuri pentru doar 6 puncte distincte.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab04_indices`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab04_indices` și `emrun build/web/bin/lab04_indices.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab04_indices/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Vârfuri comune.** Într-o suprafață închisă, același vârf aparține mai multor triunghiuri. Cu
`glDrawArrays` el trebuie copiat de fiecare dată în buffer. Cu desenarea indexată, vârfurile se scriu o
singură dată, iar un al doilea buffer (*index buffer*, `GL_ELEMENT_ARRAY_BUFFER`) spune, cu numere întregi,
ce vârfuri formează fiecare triunghi. `glDrawElements(GL_TRIANGLES, numarIndici, GL_UNSIGNED_SHORT, 0)`
desenează din indici. Placa video poate refolosi și rezultatul vertex shader-ului pentru indicii repetați.

**Tipul indicilor.** `GL_UNSIGNED_BYTE` (cel mult 256 de vârfuri), `GL_UNSIGNED_SHORT` (65 536) și, în
WebGL2, `GL_UNSIGNED_INT`. Un tip mai mic înseamnă mai puțină memorie de transferat.

**Index buffer-ul și VAO-ul.** Legarea la `GL_ELEMENT_ARRAY_BUFFER` se memorează în VAO-ul activ. Dacă
fiecare obiect are VAO-ul lui (cu VBO și index buffer), desenarea unui obiect înseamnă doar
`glBindVertexArray` urmat de `glDrawElements`.

**Geometrie generată în C++.** Pentru un poligon regulat cu n laturi, vârful k se află la unghiul
`2πk/n`: `(r cos θ, r sin θ)`. Triunghiurile pleacă din centru: `(0, k, k+1)`. Aceeași idee (vârfuri
calculate, indici calculați) stă la baza sferelor, cilindrilor și terenurilor.

**Conturul fără `glPolygonMode`.** WebGL2 nu are modul *wireframe*. Conturul se desenează cu un al doilea
index buffer pentru `GL_LINES` (perechi de vârfuri pentru fiecare muchie) sau cu `GL_LINE_LOOP`. Grosimea
liniilor este practic mereu 1 pixel în browser.

## Rezultatul așteptat

![Laborator 4 – Indici și mai multe obiecte cu VAO-uri – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Pentagonul indexat (3 p).** Creați un al doilea VAO cu doar 6 vârfuri (centrul + 5 pe margine) și
   un index buffer (`GL_ELEMENT_ARRAY_BUFFER`) cu 15 indici `GLubyte`. Desenați-l cu
   `glDrawElements(GL_TRIANGLES, 15, GL_UNSIGNED_BYTE, 0)`. Afișați în ImGui câți octeți ocupă fiecare
   variantă și explicați de ce culorile arată altfel (vârfurile comune au o singură culoare).
2. **Poligon regulat (2 p).** Generați în C++ un poligon cu N laturi (N între 3 și 64, din
   `ImGui::SliderInt`): centrul plus N vârfuri pe cerc și N triunghiuri cu indici `GLushort`. La schimbarea
   lui N, înlocuiți conținutul bufferelor cu `glBufferData`.
3. **Mai multe obiecte (2 p).** Desenați pe ecran cele trei obiecte (pentagonul cu `glDrawArrays`,
   pentagonul indexat și poligonul), fiecare cu VAO-ul lui. Între apeluri schimbați doar VAO-ul legat și
   uniforma `uOffset`.
4. **Al doilea index buffer (2 p).** Creați un VAO nou care folosește **același** VBO ca poligonul, dar alt
   index buffer: perechi de indici pentru `GL_LINES` (laturile și razele poligonului).
5. **Contur (1 p).** WebGL2 nu are `glPolygonMode(GL_LINE)`. Cu un checkbox, desenați conturul de la
   cerința 4 peste poligonul plin, cu o culoare fixă (`uUseOverride`, `uOverrideColor`).

## Bonus

- Desenați două poligoane cu un singur `glDrawElements(GL_TRIANGLE_FAN, ...)`, folosind *primitive
  restart*. În WebGL2 este mereu activ: indicele 255 (`GLubyte`) sau 65535 (`GLushort`) începe o
  primitivă nouă.
- Folosiți `webgl3d::gl::Buffer` și `webgl3d::gl::VertexArray` din engine pentru poligon.

## Indicații

- Legarea `GL_ELEMENT_ARRAY_BUFFER` face parte din starea VAO-ului: legați index buffer-ul **după**
  `glBindVertexArray`. Legarea `GL_ARRAY_BUFFER`, în schimb, nu se salvează în VAO, ci doar sursa fiecărui
  atribut (la `glVertexAttribPointer`).
- Ultimul argument al `glDrawElements` este un offset în bytes în index buffer, nu un pointer la date
  (în WebGL nu există index buffer în memoria CPU).
- Tipul indicilor (`GL_UNSIGNED_BYTE`, `GL_UNSIGNED_SHORT`, `GL_UNSIGNED_INT`) trebuie să corespundă cu
  tipul folosit la `glBufferData`.

## Resurse

- [WebGL2 Fundamentals – Indexed vertices](https://webgl2fundamentals.org/webgl/lessons/webgl-indexed-vertices.html)
- [MDN – drawElements](https://developer.mozilla.org/en-US/docs/Web/API/WebGLRenderingContext/drawElements)
- [Learn OpenGL – Hello Triangle (Element Buffer Objects)](https://learnopengl.com/Getting-started/Hello-Triangle)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
