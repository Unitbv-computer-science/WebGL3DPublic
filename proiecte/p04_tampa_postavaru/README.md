# Proiect 4 – Tâmpa și Postăvaru în 3D, cu imagine satelitară

**Scop:** Brașovul și munții din jur, reconstruiți din date reale: relieful SRTM peste care se întinde
o imagine satelitară Sentinel-2. Peste ele se adaugă traseele turistice citite din fișiere GPX, literele
„BRAȘOV” de pe Tâmpa, luminate noaptea, și telegondola din Poiana Brașov. Proiectul exersează texturile
mari (mipmap-uri, filtrare anizotropă), coordonatele geografice, liniile 3D așezate pe teren și luminile
multiple.

**Laboratoare pe care se sprijină:** lab05 (texturi, mipmap-uri), lab06 (atlas), lab08 (cameră, skybox),
lab09 (OBJ, iluminare), lab10 (UBO, lumini multiple).

**Cod de bază:** `starter/main.cpp` încarcă relieful de 12 × 12 km (`assets/relief.png`, ~23 m între
puncte, centrul la 45,605° N, 25,585° E) și îl desenează cu shaderul din `starter/shaders/terrain.*`,
deocamdată într-o singură culoare. Camera zboară liber (WASD/QE + click dreapta) și trece prin munți. În
`assets/` sunt deja imaginea satelitară (`ortofoto.jpg`, 2048 × 2048, aceeași grilă ca relieful), două
trasee GPX, literele (`litere.obj`) și piesele telegondolei (`cabina.obj`, `stalp.obj`, `statie.obj`).

Biblioteca comună a proiectelor (`proiecte/common`, namespace `webgl3d::proiect`) are `Heightfield`,
blocul uniform `Frame` (`shaders/frame.glsl`, cu `Lighting` și `ApplyFog`), `LitRenderer`, `Sky`,
`LoadObj` și HUD-ul. Citiți `proiecte/common/include/proiect/Common.h` înainte de a începe.


## Pregătire

1. Aduceți ultima versiune a repository-ului (`git pull`), ca în [îndrumarul general](../../docs/lucrul-cu-repository-ul.md).
2. În Visual Studio alegeți proiectul **`p04_tampa_postavaru`** și rulați cu Ctrl+F5. Din linia de comandă:
   `cmake --build build/web --target p04_tampa_postavaru` și `emrun build/web/bin/p04_tampa_postavaru.html`.
3. Lucrați în `proiecte/p04_tampa_postavaru/starter/`. Locurile de completat sunt marcate cu `TODO (cerinta N)`.
4. Pentru altă zonă: `tools/srtm_crop.py` (relieful) și `tools/sentinel_crop.py` (imaginea), cu același
   centru și aceeași latură; comenzile exacte sunt în `make_assets.py`.

## Noțiuni teoretice

**Imaginea satelitară.** Sentinel-2 (programul european Copernicus) fotografiază tot uscatul la câteva
zile, cu pixeli de 10 m. Imaginea în culori naturale (fișierul `TCI.tif` al unei scene) e în proiecția
UTM; `tools/sentinel_crop.py` o reeșantionează pe aceeași grilă ca relieful, deci coordonatele de textură
ale terenului (`u` = 0 la vest, `v` = 1 la nord) se potrivesc direct cu imaginea. Datele sunt gratuite,
cu atribuirea „Contains modified Copernicus Sentinel data 2022”. Capturile Google Earth **nu** au licență
de reutilizare.

**Mipmap-uri și filtrare anizotropă.** Văzută de departe, o textură de 2048² are mai mulți texeli pe
pixel; fără mipmap-uri imaginea „fâlfâie” (aliasing). Mipmap-urile sunt copii la ½, ¼, ... din rezoluție,
iar GPU-ul alege nivelul după cât de repede se schimbă coordonatele de textură între pixeli. Pe un teren
privit razant, amprenta pixelului e alungită: filtrarea anizotropă (extensia
`EXT_texture_filter_anisotropic`) ia mai multe eșantioane pe direcția lungă și păstrează imaginea clară.

**Coordonate geografice.** Pe o zonă mică, Pământul se poate aproxima cu un plan: 1° de latitudine are
~111 320 m, 1° de longitudine are `111 320 · cos(lat)` m. `GeoToLocal(lat, lon)` dă poziția în scenă.

**Fișiere GPX.** Formatul XML al GPS-urilor și al aplicațiilor de drumeție: un traseu (`<trk>`) are
segmente (`<trkseg>`) cu puncte `<trkpt lat="45.64" lon="25.59">`, eventual cu altitudine (`<ele>`) și
timp. Punctele sunt rare (zeci de metri), deci se îndesesc și se așază pe teren cu `HeightAt`.

**Linii pe teren.** O bandă așezată exact pe teren intră și iese din el (*z-fighting*). Se ridică puțin și
se desenează cu `glPolygonOffset`, care mută adâncimea spre cameră fără să schimbe poziția pe ecran.

## Rezultatul așteptat

![Proiect 4 – rezultatul așteptat](img/rezultat.jpg)

*Captură din rezolvare (imaginea satelitară, traseul de pe Tâmpa, etichete).*

## Cerințe minime (nota 5)

Pe lângă [cerințele comune](../../docs/PROIECTE.md#cerințe-comune-și-punctaj):

1. **Imaginea satelitară.** Terenul folosește `ortofoto.jpg` ca textură, cu mipmap-uri, amestecată cu
   iluminarea scenei (imaginea are deja umbrele de la ora fotografierii). Atribuirea sursei apare în
   aplicație.
2. **Coliziunea cu terenul.** Camera nu intră în relief și nu iese din zonă. Tasta F comută modul
   „pe jos”: camera la 1,8 m deasupra solului, cu viteza unui om.
3. **Traseele GPX.** Citiți cele două fișiere GPX, desenați traseele pe relief (bandă colorată, fără
   z-fighting) și afișați pentru fiecare lungimea, diferența de nivel urcată și altitudinile extreme.
4. **Literele „BRAȘOV”.** Așezați `litere.obj` pe versantul Tâmpei dinspre centrul vechi, cu fața spre
   oraș. Noaptea, literele se aprind (emisie) și sunt luminate de proiectoare (lumini punctuale).
5. **Repere.** Etichete pentru vârfuri și locuri (Tâmpa, Postăvaru, Poiana Brașov, Piața Sfatului)
   proiectate pe ecran, și coordonatele geografice ale camerei în HUD.

**Umbrele și sunetul** (din cerințele comune), în această temă: umbrele reliefului, ale literelor TÂMPA și ale
stâlpilor, stațiilor și cabinelor telegondolei; sunetele: vântul (mai tare în zbor), păsările ziua, motorul
telegondolei în cabină, pașii și clopoțelul la urcare.

## Extinderi (nota 7: două, nota 9: patru, dintre care una „avansată”)

- Telegondola Poiana Brașov – Cristianul Mare: stâlpi, cablu cu săgeată, cabine care urcă și coboară,
  plimbare în cabină.
- Filtrare anizotropă reglabilă și vizualizarea nivelului de mipmap ales de GPU.
- Luminile orașului noaptea, detectate din culorile imaginii (zone construite) (*avansată* dacă se
  folosește bloom).
- Atlas de tile-uri: imaginea împărțită în tile-uri de rezoluții diferite, încărcate după distanță.
- Încărcarea unui GPX propriu prin drag & drop pe pagină.
- Bloom pe literele și pe stațiile luminate noaptea, în post-procesare (*avansată*).

**Nota 10:** portarea în WebGPU a terenului cu imaginea satelitară (WGSL, sampler cu mipmap-uri și
anizotropie), pe lângă varianta WebGL2.

## Indicații

- `LoadTexture(cale, true)` generează mipmap-urile; imaginile se întorc la încărcare (rândul de sus al
  fișierului ajunge la `v = 1`), deci nordul imaginii e la `v = 1`, ca la teren.
- Extensia anizotropă se activează în Emscripten cu
  `emscripten_webgl_enable_extension(emscripten_webgl_get_current_context(), "EXT_texture_filter_anisotropic")`
  (din `<emscripten/html5.h>`), apoi `glTexParameterf(GL_TEXTURE_2D, 0x84FE, valoare)`.
- Pentru GPX ajunge `std::regex` pe atributele `lat` și `lon`; nu e nevoie de o bibliotecă XML.
- Pentru etichete: `clip = P · V · (x, y, z, 1)`; punctul e în fața camerei dacă `clip.w > 0`, iar pe ecran
  la `((clip.x / clip.w + 1) / 2 · lățime, (1 − clip.y / clip.w) / 2 · înălțime)`. Desenați cu
  `ImGui::GetBackgroundDrawList()->AddText`.
- Literele au fața spre +Z în modelul lor: unghiul de rotație în jurul lui Y este `atan2(dir.x, dir.z)`,
  unde `dir` e direcția spre oraș.

## Resurse

- [Copernicus Sentinel-2](https://dataspace.copernicus.eu) și
  [Sentinel-2 pe AWS (COG)](https://registry.opendata.aws/sentinel-2-l2a-cogs/)
- [Terrain Tiles pe AWS (SRTM)](https://registry.opendata.aws/terrain-tiles/)
- [GPX 1.1 – schema](https://www.topografix.com/GPX/1/1/)
- [Learn OpenGL – Textures (mipmaps)](https://learnopengl.com/Getting-started/Textures)
- [MDN – EXT_texture_filter_anisotropic](https://developer.mozilla.org/en-US/docs/Web/API/EXT_texture_filter_anisotropic)
- [Lista temelor și punctajul](../../docs/PROIECTE.md)
