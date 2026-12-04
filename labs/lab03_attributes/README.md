# Laborator 3 – Atribute de vârf și buffere

**Scop:** descrierea datelor fiecărui vârf (poziție, dimensiune, culoare) într-un Vertex Buffer Object,
citirea lor prin `glVertexAttribPointer` și păstrarea configurației într-un Vertex Array Object. Interpolarea
atributelor între vertex și fragment shader, valorile constante ale atributelor și tipurile normalizate.

**Curs asociat:** C3 – Date de vârf (buffere, atribute, VAO, layout-uri intercalate).

**Cod de bază:** `starter/main.cpp` desenează un triunghi alb dintr-un VBO care conține doar pozițiile.
Shaderele sunt în `starter/shaders`; aici folosim deja clasa `webgl3d::gl::Shader`, scrisă de voi în
laboratorul 2.


## Pregătire

1. Salvați lucrul de la laboratorul anterior (`git commit`) și aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio deschideți `WebGL3D.sln`, alegeți proiectul **`lab03_attributes`** (click dreapta > *Set as Startup Project*) și rulați cu Ctrl+F5. Din linia de comandă: `cmake --build build/web --target lab03_attributes` și `emrun build/web/bin/lab03_attributes.html`. Fără modificări, pagina se deschide în browser și afișează scena de pornire descrisă mai sus.
3. Lucrați în `labs/lab03_attributes/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`. După ce modificați un shader, recompilați și reîncărcați pagina.

## Noțiuni teoretice

**Atribute de vârf.** Un atribut este o valoare diferită pentru fiecare vârf (poziție, culoare,
dimensiune). În vertex shader se declară cu `layout(location = N) in vec2 aPosition;`. Datele stau într-un
*Vertex Buffer Object* (VBO), creat cu `glGenBuffers`, legat la `GL_ARRAY_BUFFER` și umplut cu
`glBufferData`.

**Cum se citește bufferul.** `glVertexAttribPointer(locatie, componente, tip, normalizat, stride, offset)`
spune unde găsește placa video atributul: câte componente are, de ce tip sunt, la ce distanță (*stride*) se
află vârful următor și de la ce octet începe primul. Atributul se activează cu
`glEnableVertexAttribArray(locatie)`. Când toate atributele unui vârf stau unul după altul în aceeași
structură (*interleaved*), stride-ul este `sizeof(Vertex)`, iar offset-ul este `offsetof(Vertex, camp)`.

**Vertex Array Object (VAO).** Toate aceste setări se memorează într-un VAO (`glGenVertexArrays`,
`glBindVertexArray`). La desenare legăm doar VAO-ul potrivit, nu mai repetăm configurarea.

**Interpolare.** Ieșirile vertex shader-ului (`out vec3 vColor;`) ajung în fragment shader (`in vec3
vColor;`) interpolate între vârfurile triunghiului. Calificativul `flat` oprește interpolarea: toate
fragmentele primesc valoarea ultimului vârf.

**Atribute constante și tipuri normalizate.** Dacă un atribut nu este activat, shader-ul primește o
valoare constantă, setată cu `glVertexAttrib4f`. Culorile se pot trimite ca `GL_UNSIGNED_BYTE` (0–255) cu
`normalized = GL_TRUE`, iar shader-ul le primește ca `float` între 0 și 1: de 4 ori mai puțină memorie decât
cu `float`.

## Rezultatul așteptat

![Laborator 3 – Atribute de vârf și buffere – rezultatul așteptat](img/rezultat.jpg)

*Captură din aplicația cu toate cerințele rezolvate.*

## Cerințe (10 puncte)

1. **Atribute intercalate (3 p).** Adăugați în structura `Vertex` câmpurile `float pointSize` și
   `glm::vec4 color`, dați vârfurilor culorile roșu, verde, albastru și dimensiuni diferite. Descrieți
   atributele 1 și 2 cu `glVertexAttribPointer` (stride `sizeof(Vertex)`, offset `offsetof(Vertex, câmp)`)
   și transmiteți culoarea din vertex shader în fragment shader (`out vec4 vColor` / `in vec4 vColor`).
2. **Primitive (1 p).** Din ImGui alegeți cum se desenează aceleași 3 vârfuri: `GL_TRIANGLES`, `GL_POINTS`
   (fiecare punct cu dimensiunea lui) sau `GL_LINE_LOOP`. Observați interpolarea culorii pe suprafață și pe
   laturi.
3. **Atribut constant (2 p).** Cu un checkbox „Culoare constantă”, dezactivați atributul 2
   (`glDisableVertexAttribArray`) și setați valoarea lui cu `glVertexAttrib4f`, din `ImGui::ColorEdit4`.
   Explicați de ce valoarea constantă nu se salvează în VAO.
4. **Tipuri normalizate (2 p).** Creați un al doilea VAO + VBO cu aceleași vârfuri, dar pozițiile ca
   `std::int16_t` și culorile ca `std::uint8_t`, citite cu `GL_SHORT` / `GL_UNSIGNED_BYTE` și
   `normalized = GL_TRUE`. Afișați în ImGui numărul de octeți al fiecărui buffer.
5. **Buffere separate (2 p).** Al treilea VAO folosește două VBO-uri: unul doar cu poziții, unul doar cu
   culori (stride 0). Atributul 1 (dimensiunea punctului) nu are buffer: folosiți valoarea constantă
   `glVertexAttrib1f`, reglabilă din ImGui. Bufferul desenat (float / normalizat / separat) se alege cu
   `ImGui::RadioButton`.

## Bonus

- Desenați același VBO intercalat de două ori, cu două VAO-uri care citesc atributele în ordine diferită.
- Folosiți clasele `webgl3d::gl::Buffer` și `webgl3d::gl::VertexArray` din engine și comparați codul.

## Indicații

- `glVertexAttribPointer` leagă atributul de bufferul activ **în acel moment** la `GL_ARRAY_BUFFER`.
- Dacă pozițiile sunt `GL_SHORT` cu `normalized = GL_FALSE`, shader-ul primește 32767 în loc de 1.0, iar
  triunghiul iese din ecran.
- `stride = 0` înseamnă „valori consecutive, fără spații între ele”.

## Resurse

- [WebGL2 Fundamentals – How it works](https://webgl2fundamentals.org/webgl/lessons/webgl-how-it-works.html)
- [WebGL2 Fundamentals – Attributes](https://webgl2fundamentals.org/webgl/lessons/webgl-attributes.html)
- [MDN – vertexAttribPointer](https://developer.mozilla.org/en-US/docs/Web/API/WebGLRenderingContext/vertexAttribPointer)
- Cursul asociat și [îndrumarul general](../../docs/lucrul-cu-repository-ul.md)
