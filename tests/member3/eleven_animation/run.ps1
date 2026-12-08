$ErrorActionPreference = 'Stop'
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
$demoBuild = Join-Path $PSScriptRoot 'build'
& cmake -S $PSScriptRoot -B $demoBuild -G 'MinGW Makefiles' -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw 'Demo configuration failed. Build the main game first; see README.md.' }
& cmake --build $demoBuild -j 4
if ($LASTEXITCODE -ne 0) { throw 'Demo build failed.' }
Push-Location $demoBuild
try { & (Join-Path $demoBuild 'eleven_animation.exe') @args }
finally { Pop-Location }
