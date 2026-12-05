# MODULE: tools/make_release
# RESPONSIBILITY: Build Release and prepare the two files to upload: witty.zip and version.json (SHA-256 of the zip).
# DEPENDS ON: PowerShell, cmake, a configured build folder
# EXPOSES: script parameters -Version, -DownloadUrl, -OutputFolder, -SkipBuild, -DoNotOpen (all optional)
param(
    [string]$Version = "",
    [string]$DownloadUrl = "",
    [string]$OutputFolder = "",
    [switch]$SkipBuild,
    [switch]$DoNotOpen
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
if ($OutputFolder -eq "") {
    $OutputFolder = Join-Path $root "build\upload"
}
$exePath = Join-Path $root "build\Release\witty.exe"

# Without -Version the number is read from kWittyVersion, so the zip and the program always agree.
if ($Version -eq "") {
    $header = Join-Path $root "src\welcome\welcome_facts.h"
    $match = Select-String -LiteralPath $header -Pattern 'kWittyVersion = "(\d+\.\d+\.\d+)"'
    if (-not $match) {
        throw "Could not read kWittyVersion from $header"
    }
    $Version = $match.Matches[0].Groups[1].Value
}
if ($Version -notmatch '^\d{1,4}\.\d{1,4}\.\d{1,4}$') {
    throw "Version must look like 1.0.1, got '$Version'"
}
# Without -DownloadUrl the zip is the asset "witty.zip" of the GitHub release tagged v<version>.
if ($DownloadUrl -eq "") {
    $DownloadUrl = "https://github.com/Johnny70/Witty/releases/download/v$Version/witty.zip"
}
if ($DownloadUrl -notmatch '^https://') {
    throw "DownloadUrl must start with https:// and point at witty.zip"
}

if (-not $SkipBuild) {
    & cmake --build (Join-Path $root "build") --config Release -j 8 --target witty wittyctl
    if ($LASTEXITCODE -ne 0) {
        throw "The Release build failed"
    }
}
if (-not (Test-Path -LiteralPath $exePath)) {
    throw "No such file: $exePath (build Release first)"
}

New-Item -ItemType Directory -Force -Path $OutputFolder | Out-Null
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$zipPath = Join-Path $OutputFolder "witty.zip"
$jsonPath = Join-Path $OutputFolder "version.json"
foreach ($old in @($zipPath, $jsonPath)) {
    if (Test-Path -LiteralPath $old) {
        Remove-Item -LiteralPath $old
    }
}
# The entry must be called exactly witty.exe (the updater looks for that name).
$archive = [System.IO.Compression.ZipFile]::Open($zipPath, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $exePath, "witty.exe", [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
}
finally {
    $archive.Dispose()
}

$digest = (Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash.ToLowerInvariant()
$json = "{`n  `"version`": `"$Version`",`n  `"url`": `"$DownloadUrl`",`n  `"sha256`": `"$digest`"`n}`n"
[System.IO.File]::WriteAllText($jsonPath, $json, (New-Object System.Text.UTF8Encoding($false)))
Write-Output "Witty $Version is ready to upload: $zipPath and $jsonPath"

if (-not $DoNotOpen) {
    Start-Process explorer.exe -ArgumentList "`"$OutputFolder`""
}
