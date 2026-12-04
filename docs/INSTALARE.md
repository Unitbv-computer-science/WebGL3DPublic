# Instalarea toolchain-ului: CMake, Ninja și emsdk

Pentru laboratoare aveți nevoie de:

| Unealtă | De ce | Versiune |
| --- | --- | --- |
| **Git** | clonarea repository-ului și a emsdk | orice versiune recentă |
| **Python 3** | rulează scripturile emsdk (emsdk îl aduce și singur pe Windows) | 3.8+ |
| **CMake** | descrie proiectul (laboratoare, engine, dependențe) | 3.24+ |
| **Ninja** | sistemul de build folosit de preset-ul `web` | 1.10+ |
| **emsdk** | Emscripten: compilatorul C++ → WebAssembly (clang + linker + biblioteci) | ultima (`latest`) |
| **Browser** | Chrome, Edge sau Firefox recent (WebGL2); Chrome/Edge pentru WebGPU | |

Instalarea durează 10–20 de minute, în mare parte descărcarea emsdk (aproximativ 1 GB). Faceți-o
înainte de primul laborator.

## Windows

Folosiți **PowerShell** sau **Command Prompt**. `winget` este inclus în Windows 10/11.

### 1. Git, CMake și Ninja

```bat
winget install --id Git.Git -e
winget install --id Kitware.CMake -e
winget install --id Ninja-build.Ninja -e
```

La prima folosire, `winget` cere acceptarea termenilor sursei `msstore`: răspundeți cu `Y`. Într-un script
adăugați `--accept-source-agreements --accept-package-agreements`.

CMake se adaugă în `PATH`-ul sistemului, iar Ninja în `PATH`-ul utilizatorului (în
`%LOCALAPPDATA%\Microsoft\WinGet\Packages\Ninja-build.Ninja_...`). Ambele apar doar în terminalele deschise
**după** instalare.

Dacă nu aveți `winget`, descărcați installer-ele de pe <https://git-scm.com>, <https://cmake.org/download/>
(bifați „Add CMake to the system PATH”) și <https://github.com/ninja-build/ninja/releases> (`ninja-win.zip`,
dezarhivați `ninja.exe` într-un folder din `PATH`, de exemplu `C:\Tools`).

Visual Studio 2022 aduce deja CMake și Ninja, dar doar în „Developer Command Prompt”. Pentru linia de comandă
obișnuită instalați-le separat, ca mai sus.

**Închideți și redeschideți terminalul**, apoi verificați:

```bat
git --version
cmake --version
ninja --version
```

### 2. emsdk

Alegeți o cale scurtă, **fără spații și fără diacritice** (de exemplu `C:\emsdk`). Descărcarea are
aproximativ 700 MB, iar folderul instalat ocupă câțiva GB.

```bat
git clone https://github.com/emscripten-core/emsdk.git C:\emsdk
cd C:\emsdk
emsdk install latest
emsdk activate latest --permanent
```

- `install latest` descarcă clang, Node.js, Python și bibliotecile Emscripten.
- `activate latest --permanent` setează pentru utilizatorul curent variabila **`EMSDK`** (cu `/`, de exemplu
  `C:/emsdk`; este corect), plus `EMSDK_NODE`, `EMSDK_PYTHON`, și adaugă uneltele în `PATH`. Preset-ul CMake `web` găsește compilatorul prin `EMSDK`.

Închideți și redeschideți terminalul (și Visual Studio, dacă era deschis), apoi verificați:

```bat
echo %EMSDK%
emcc --version
```

Dacă `emcc` nu este găsit, rulați `C:\emsdk\emsdk_env.bat` în terminalul curent sau reluați
`emsdk activate latest --permanent` dintr-un terminal deschis ca administrator.

## Linux (Ubuntu / Debian)

```bash
sudo apt update
sudo apt install git python3 cmake ninja-build
git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
cd ~/emsdk
./emsdk install latest
./emsdk activate latest
echo 'source "$HOME/emsdk/emsdk_env.sh" > /dev/null' >> ~/.bashrc
source ~/.bashrc
emcc --version
```

Dacă CMake din distribuție este mai vechi de 3.24, instalați-l cu `pip install cmake` sau de pe cmake.org.

## macOS

```bash
xcode-select --install
brew install cmake ninja
git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
cd ~/emsdk && ./emsdk install latest && ./emsdk activate latest
echo 'source "$HOME/emsdk/emsdk_env.sh" > /dev/null' >> ~/.zshrc
```

## Primul build

```bash
git clone https://github.com/Unitbv-computer-science/WebGL3DPublic
cd WebGL3DPublic
cmake --preset web
cmake --build build/web
emrun build/web/bin/lab01_hello.html
```

`emrun` pornește un server local și deschide pagina în browser. Prima configurare descarcă GLM, stb și
Dear ImGui (are nevoie de internet) și poate dura **câteva minute** (aproximativ 5); nu s-a blocat. Tot la
prima rulare, `emcc` face o verificare a instalării și compilează bibliotecile de sistem, care se păstrează
apoi în cache.

Visual Studio nu este necesar: CMake, Ninja și emsdk dintr-un terminal sunt suficiente.

În **Visual Studio** (2022 sau mai nou, cu workload-ul *Desktop development with C++*): deschideți
`WebGL3D.sln`, alegeți laboratorul ca **Startup Project** și apăsați **Ctrl+F5**: se compilează și se
deschide în browser. Visual Studio trebuie pornit **după** `emsdk activate latest --permanent`, ca să vadă
variabilele `EMSDK` și `EMSDK_PYTHON`. Alternativ: `File > Open > Folder...` și configurația
**Web (Emscripten, Ninja, Debug)**.

## Probleme frecvente

| Simptom | Cauză și rezolvare |
| --- | --- |
| `Could not find toolchain file: /upstream/emscripten/...` | variabila `EMSDK` nu e setată: `emsdk activate latest --permanent`, apoi redeschideți terminalul / Visual Studio |
| `CMake was unable to find a build program corresponding to "Ninja"` | Ninja nu e în `PATH`: verificați `ninja --version`; după `winget` deschideți un terminal nou |
| Visual Studio: `error: variabila EMSDK nu este setata` sau F5 nu pornește `emrun` | Visual Studio era deschis înainte de `emsdk activate latest --permanent`: închideți-l și redeschideți-l |
| `cmake` / `ninja` / `emcc` nu sunt recunoscute imediat după instalare | terminalul (sau VS Code / Visual Studio) era deschis dinainte: închideți-l și redeschideți-l |
| `Proiectul se compileaza doar cu Emscripten` | ați configurat fără preset: folosiți `cmake --preset web` |
| Pagina rămâne la „Se incarca...” sau e albă | ați deschis fișierul direct (`file://`): folosiți `emrun` sau `python -m http.server` în `build/web/bin` |
| `Browserul nu suporta WebGL2` | actualizați browserul și activați accelerarea hardware în setări |
| Erori ciudate după o actualizare a emsdk | ștergeți folderul `build/` și configurați din nou |
