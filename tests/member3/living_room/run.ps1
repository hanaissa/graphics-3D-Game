param([switch]$Audit)
$ErrorActionPreference = 'Stop'
$env:PATH = 'C:\msys64\ucrt64\bin;' + $env:PATH
$buildPath = Join-Path $PSScriptRoot 'build'
& cmake -S $PSScriptRoot -B $buildPath -G 'MinGW Makefiles' -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/mingw32-make.exe
if ($LASTEXITCODE) { throw 'Configure failed' }
& cmake --build $buildPath --parallel 4
if ($LASTEXITCODE) { throw 'Build failed' }
$viewer = Join-Path $buildPath 'living_room_viewer.exe'
if ($Audit) { & $viewer --audit } else { & $viewer }
if ($LASTEXITCODE) { throw 'Viewer failed' }
