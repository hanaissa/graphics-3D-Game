param([switch]$Audit)
$ErrorActionPreference = 'Stop'
$oldPath = $env:PATH
try {
    $env:PATH = 'C:\msys64\ucrt64\bin;' + $env:PATH
    $exe = Join-Path $PSScriptRoot 'build/sofa_viewer.exe'
    if (!(Test-Path -LiteralPath $exe)) { throw 'Run Build.ps1 first' }
    if ($Audit) { & $exe --audit } else { & $exe }
    if ($LASTEXITCODE -ne 0) { throw "Viewer failed; inspect $PSScriptRoot/run.log" }
    if ($Audit) { Copy-Item -LiteralPath "$PSScriptRoot/run.log" -Destination "$PSScriptRoot/audit.log" }
} finally { $env:PATH = $oldPath }
