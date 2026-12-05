# MODULE: packaging/make-portable-zip
# RESPONSIBILITY: Build Witty in Release and pack witty.exe, wittyctl.exe and the install scripts into one zip.
# DEPENDS ON: cmake, a Visual Studio C++ toolchain
# EXPOSES: dist\Witty-portable.zip
param(
    [string]$ProjectFolder = (Split-Path -Parent $PSScriptRoot)
)
$ErrorActionPreference = 'Stop'

$buildFolder = Join-Path $ProjectFolder 'build'
$distFolder = Join-Path $ProjectFolder 'dist'
$stageFolder = Join-Path $distFolder 'Witty'
$zipPath = Join-Path $distFolder 'Witty-portable.zip'

cmake -S $ProjectFolder -B $buildFolder
if ($LASTEXITCODE -ne 0) { throw 'cmake configure failed' }
cmake --build $buildFolder --config Release --target witty wittyctl
if ($LASTEXITCODE -ne 0) { throw 'release build failed' }

$releaseFolder = Join-Path $buildFolder 'Release'
foreach ($name in 'witty.exe', 'wittyctl.exe') {
    if (-not (Test-Path (Join-Path $releaseFolder $name))) { throw "$name was not built" }
}

if (Test-Path $stageFolder) { Remove-Item -Recurse -Force $stageFolder }
New-Item -ItemType Directory -Force $stageFolder | Out-Null
Copy-Item (Join-Path $releaseFolder 'witty.exe') $stageFolder
Copy-Item (Join-Path $releaseFolder 'wittyctl.exe') $stageFolder
Copy-Item (Join-Path $ProjectFolder 'README.md') $stageFolder
Copy-Item (Join-Path $PSScriptRoot 'install.ps1') $stageFolder
Copy-Item (Join-Path $PSScriptRoot 'uninstall.ps1') $stageFolder

if (Test-Path $zipPath) { Remove-Item -Force $zipPath }
Compress-Archive -Path $stageFolder -DestinationPath $zipPath
Write-Output "Created $zipPath"
