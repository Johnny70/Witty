# MODULE: packaging/make-installer
# RESPONSIBILITY: Build Witty in Release, read the version from kWittyVersion and compile the Inno Setup installer.
# DEPENDS ON: cmake, a Visual Studio C++ toolchain, Inno Setup 6 (ISCC.exe), packaging\witty.iss
# EXPOSES: dist\Witty-Setup-<version>.exe, script parameter -SkipBuild
param(
    [string]$ProjectFolder = (Split-Path -Parent $PSScriptRoot),
    [switch]$SkipBuild
)
$ErrorActionPreference = 'Stop'

$header = Join-Path $ProjectFolder 'src\welcome\welcome_facts.h'
$match = Select-String -LiteralPath $header -Pattern 'kWittyVersion = "(\d+\.\d+\.\d+)"'
if (-not $match) { throw "Could not read kWittyVersion from $header" }
$version = $match.Matches[0].Groups[1].Value

$compilerCandidates = @(
    (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe'),
    (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
    (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe')
)
$compiler = $compilerCandidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if (-not $compiler) { throw 'Inno Setup 6 was not found (ISCC.exe). Install it from https://jrsoftware.org/isdl.php' }

if (-not $SkipBuild) {
    cmake --build (Join-Path $ProjectFolder 'build') --config Release -j 8 --target witty wittyctl
    if ($LASTEXITCODE -ne 0) { throw 'The Release build failed' }
}
foreach ($name in 'witty.exe', 'wittyctl.exe') {
    if (-not (Test-Path (Join-Path $ProjectFolder "build\Release\$name"))) { throw "$name was not built" }
}

& $compiler "/DAppVersion=$version" (Join-Path $PSScriptRoot 'witty.iss')
if ($LASTEXITCODE -ne 0) { throw 'Inno Setup failed' }
Write-Output "Created $(Join-Path $ProjectFolder "dist\Witty-Setup-$version.exe")"
