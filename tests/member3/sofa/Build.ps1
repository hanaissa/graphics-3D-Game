param()
$ErrorActionPreference = 'Stop'
$oldPath = $env:PATH
try {
    $env:PATH = 'C:\msys64\ucrt64\bin;' + $env:PATH
    cmake -S $PSScriptRoot -B "$PSScriptRoot/build" -G 'MinGW Makefiles' -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/mingw32-make.exe -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed' }
    cmake --build "$PSScriptRoot/build" -j 6
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
} finally { $env:PATH = $oldPath }
