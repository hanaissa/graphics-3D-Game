param(
    [Parameter(Mandatory=$true)][string]$Archive,
    [Parameter(Mandatory=$true)][string]$Destination
)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root=[IO.Path]::GetFullPath($Destination)
[IO.Directory]::CreateDirectory($root) | Out-Null
$zip=[IO.Compression.ZipFile]::OpenRead([IO.Path]::GetFullPath($Archive))
try {
    foreach($entry in $zip.Entries) {
        $name=$entry.FullName
        if(-not ($name.StartsWith('Template/External/include/assimp/') -or
                 $name.StartsWith('Template/include/glm/') -or
                 $name -eq 'Template/stb_image.h' -or
                 $name -eq 'Template/x64/Debug/assimp-vc143-mt.dll')) { continue }
        if($name.EndsWith('/')) { continue }
        $target=[IO.Path]::GetFullPath((Join-Path $root $name.Substring(9)))
        if(-not $target.StartsWith($root+[IO.Path]::DirectorySeparatorChar)) { throw 'Unsafe ZIP path.' }
        [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target)) | Out-Null
        if(Test-Path -LiteralPath $target) { throw "Destination already contains $target. Use a new empty directory." }
        [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$target,$false)
    }
} finally { $zip.Dispose() }
Write-Output "Lab headers and Assimp DLL extracted to $root"