# Build pentru proiectele Visual Studio (vs/*.vcxproj, de tip Makefile).
# Visual Studio nu stie de Emscripten: fiecare proiect apeleaza acest script, care configureaza
# (prima data) si compileaza laboratorul cu CMake + Ninja + emcc.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\vs_build.ps1 -Preset web -Target lab01_hello
#   ... -Action Rebuild | Clean
#
# Visual Studio poate compila mai multe proiecte in paralel, dar toate folosesc acelasi folder de
# build; un mutex global le pune la coada, ca Ninja sa nu ruleze de doua ori in acelasi folder.

param(
    [Parameter(Mandatory = $true)][string]$Preset,
    [Parameter(Mandatory = $true)][string]$Target,
    [ValidateSet('Build', 'Rebuild', 'Clean')][string]$Action = 'Build',
    [string]$Emsdk = ''
)

# Continue: in PowerShell 5.1, mesajele emcc de pe stderr nu trebuie sa opreasca scriptul.
$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $root "build\$Preset"

# Visual Studio pastreaza variabilele de mediu de la pornire. Daca emsdk / CMake / Ninja au fost
# instalate dupa ce s-a deschis Visual Studio, completam mediul din registry (utilizator + sistem).
foreach ($scope in 'User', 'Machine') {
    $vars = [Environment]::GetEnvironmentVariables($scope)
    foreach ($name in $vars.Keys) {
        if ($name -ne 'Path' -and -not (Test-Path "env:$name")) {
            Set-Item "env:$name" $vars[$name]
        }
    }
}
$env:Path = $env:Path + ';' + [Environment]::GetEnvironmentVariable('Path', 'User') + ';' +
            [Environment]::GetEnvironmentVariable('Path', 'Machine')

# EMSDK: din mediu, din proiect (-Emsdk) sau dintr-una din locatiile obisnuite.
$candidates = @($env:EMSDK, $Emsdk, 'C:\emsdk', (Join-Path $HOME 'emsdk'), (Join-Path (Split-Path -Parent $root) 'emsdk'))
$found = $candidates | Where-Object { $_ -and (Test-Path (Join-Path $_ 'upstream\emscripten\emcc.py')) } | Select-Object -First 1
if (-not $found) {
    Write-Host "error: nu gasesc emsdk. Am cautat in: $(($candidates | Where-Object { $_ }) -join ', '). Rulati 'emsdk activate latest --permanent' (vezi docs/INSTALARE.md)."
    exit 1
}
$env:EMSDK = $found
if (-not $env:EMSDK_PYTHON) {
    $py = Get-ChildItem (Join-Path $found 'python') -Filter python.exe -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($py) { $env:EMSDK_PYTHON = $py.FullName }
}
$env:Path = (Join-Path $found 'upstream\emscripten') + ';' + $env:Path
foreach ($tool in 'cmake', 'ninja') {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        Write-Host "error: nu gasesc $tool in PATH. Instalati-l (vezi docs/INSTALARE.md) si reporniti Visual Studio."
        exit 1
    }
}

# Erorile emcc in formatul MSVC, ca Visual Studio sa le afiseze in Error List (dublu-click -> linia din cod).
$env:EMCC_CFLAGS = '-fdiagnostics-format=msvc'

$mutex = New-Object System.Threading.Mutex($false, 'Local\WebGL3D-build')
try {
    [void]$mutex.WaitOne()
} catch [System.Threading.AbandonedMutexException] {
    # un build anterior a fost oprit fortat; mutex-ul este acum al nostru
}

$code = 0
try {
    Set-Location $root
    if ($Action -eq 'Clean') {
        if (Test-Path (Join-Path $buildDir 'build.ninja')) {
            & cmake --build $buildDir --target clean
            $code = $LASTEXITCODE
        }
    } else {
        if (-not (Test-Path (Join-Path $buildDir 'build.ninja'))) {
            Write-Host "Prima configurare ($Preset): descarca GLM, stb si Dear ImGui, poate dura cateva minute..."
            & cmake --preset $Preset
            $code = $LASTEXITCODE
        }
        if ($code -eq 0) {
            $buildArgs = @('--build', $buildDir, '--target', $Target)
            if ($Action -eq 'Rebuild') { $buildArgs += '--clean-first' }
            & cmake @buildArgs
            $code = $LASTEXITCODE
        }
    }
} finally {
    $mutex.ReleaseMutex()
    $mutex.Dispose()
}
exit $code
