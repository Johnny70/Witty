# MODULE: packaging/install
# RESPONSIBILITY: Copy Witty to the user's program folder and add a Start menu entry (no admin rights needed).
# DEPENDS ON: witty.exe and wittyctl.exe next to this script
# EXPOSES: %LOCALAPPDATA%\Programs\Witty, Start menu shortcut, optional "Open Witty here" folder menu entry
param(
    [switch]$OpenHereMenu  # also add "Open Witty here" to the right-click menu of folders (current user only)
)
$ErrorActionPreference = 'Stop'

$installFolder = Join-Path $env:LOCALAPPDATA 'Programs\Witty'
$shortcutPath = Join-Path ([Environment]::GetFolderPath('Programs')) 'Witty.lnk'
$menuKeyPaths = @(
    'HKCU:\Software\Classes\Directory\shell\Witty',
    'HKCU:\Software\Classes\Directory\Background\shell\Witty'
)

foreach ($name in 'witty.exe', 'wittyctl.exe') {
    if (-not (Test-Path (Join-Path $PSScriptRoot $name))) { throw "$name is missing next to install.ps1" }
}

New-Item -ItemType Directory -Force $installFolder | Out-Null
foreach ($name in 'witty.exe', 'wittyctl.exe', 'uninstall.ps1') {
    Copy-Item (Join-Path $PSScriptRoot $name) $installFolder -Force
}
$exePath = Join-Path $installFolder 'witty.exe'

$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($shortcutPath)
$shortcut.TargetPath = $exePath
$shortcut.WorkingDirectory = $env:USERPROFILE
$shortcut.Description = 'Witty terminal'
$shortcut.Save()
Write-Output "Start menu entry: $shortcutPath"

if ($OpenHereMenu) {
    foreach ($keyPath in $menuKeyPaths) {
        New-Item -Path $keyPath -Force | Out-Null
        Set-ItemProperty -Path $keyPath -Name '(default)' -Value 'Open Witty here'
        Set-ItemProperty -Path $keyPath -Name 'Icon' -Value $exePath
        $commandPath = Join-Path $keyPath 'command'
        New-Item -Path $commandPath -Force | Out-Null
        # %V is the folder that was clicked (or the folder shown, for the background menu).
        Set-ItemProperty -Path $commandPath -Name '(default)' -Value ('"{0}" --cwd "%V"' -f $exePath)
    }
    Write-Output 'Folder menu entry: Open Witty here'
}
Write-Output "Installed in $installFolder"
