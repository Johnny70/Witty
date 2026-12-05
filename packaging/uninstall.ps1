# MODULE: packaging/uninstall
# RESPONSIBILITY: Remove what install.ps1 added. The settings in %APPDATA%\Witty are kept.
# DEPENDS ON: nothing
# EXPOSES: removes %LOCALAPPDATA%\Programs\Witty, the Start menu shortcut and the folder menu entry
$ErrorActionPreference = 'Stop'

$installFolder = Join-Path $env:LOCALAPPDATA 'Programs\Witty'
$shortcutPath = Join-Path ([Environment]::GetFolderPath('Programs')) 'Witty.lnk'
$menuKeyPaths = @(
    'HKCU:\Software\Classes\Directory\shell\Witty',
    'HKCU:\Software\Classes\Directory\Background\shell\Witty'
)

if (Test-Path $shortcutPath) { Remove-Item -Force $shortcutPath }
foreach ($keyPath in $menuKeyPaths) {
    if (Test-Path $keyPath) { Remove-Item -Recurse -Force $keyPath }
}
# This script runs from inside the install folder, so the folder is removed after PowerShell exits.
if (Test-Path $installFolder) {
    Start-Process -WindowStyle Hidden powershell -ArgumentList '-NoProfile', '-Command', "Start-Sleep -Seconds 2; Remove-Item -Recurse -Force '$installFolder'"
}
Write-Output 'Witty removed. Settings in %APPDATA%\Witty were kept.'
