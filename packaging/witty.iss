; MODULE: packaging/witty.iss
; RESPONSIBILITY: Inno Setup script for the Windows installer: per user, no admin rights, one Witty-Setup-<version>.exe.
; DEPENDS ON: Inno Setup 6, build\Release\witty.exe and wittyctl.exe, img\witty.ico, README.md, /DAppVersion=x.y.z
; EXPOSES: dist\Witty-Setup-<version>.exe, an uninstall entry in Windows Settings, optional folder menu and PATH entry

#ifndef AppVersion
  #error Pass the version: ISCC /DAppVersion=1.0.14 witty.iss (packaging\make-installer.ps1 does this)
#endif

[Setup]
AppId={{9F779640-0D86-4CE8-93D6-329C56EC91E6}
AppName=Witty
AppVersion={#AppVersion}
AppPublisher=Witty
AppPublisherURL=https://github.com/Johnny70/Witty
DefaultDirName={localappdata}\Programs\Witty
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=..\dist
OutputBaseFilename=Witty-Setup-{#AppVersion}
SetupIconFile=..\img\witty.ico
UninstallDisplayIcon={app}\witty.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
CloseApplications=yes

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked
Name: "foldermenu"; Description: "Add ""Open Witty here"" to the folder right-click menu"
Name: "addtopath"; Description: "Add wittyctl to PATH (remote control from any terminal)"

[Files]
Source: "..\build\Release\witty.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\Release\wittyctl.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Witty"; Filename: "{app}\witty.exe"
Name: "{autodesktop}\Witty"; Filename: "{app}\witty.exe"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Witty"; ValueType: string; ValueData: "Open Witty here"; Flags: uninsdeletekey; Tasks: foldermenu
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Witty"; ValueType: string; ValueName: "Icon"; ValueData: "{app}\witty.exe"; Tasks: foldermenu
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Witty\command"; ValueType: string; ValueData: """{app}\witty.exe"" --cwd ""%V"""; Tasks: foldermenu
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Witty"; ValueType: string; ValueData: "Open Witty here"; Flags: uninsdeletekey; Tasks: foldermenu
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Witty"; ValueType: string; ValueName: "Icon"; ValueData: "{app}\witty.exe"; Tasks: foldermenu
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Witty\command"; ValueType: string; ValueData: """{app}\witty.exe"" --cwd ""%V"""; Tasks: foldermenu
Root: HKCU; Subkey: "Environment"; ValueType: expandsz; ValueName: "Path"; ValueData: "{olddata};{app}"; Check: NeedsPathEntry; Tasks: addtopath

[Run]
Filename: "{app}\witty.exe"; Description: "Start Witty"; Flags: nowait postinstall skipifsilent

[Code]
const
  PathKey = 'Environment';

function ReadUserPath(): string;
begin
  if not RegQueryStringValue(HKEY_CURRENT_USER, PathKey, 'Path', Result) then
    Result := '';
end;

function NeedsPathEntry(): Boolean;
begin
  Result := Pos(';' + Lowercase(ExpandConstant('{app}')) + ';', ';' + Lowercase(ReadUserPath()) + ';') = 0;
end;

// Takes the install folder out of the user's PATH again; the settings window and other entries stay as they are.
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  CurrentPath: string;
  Entry: string;
  Position: Integer;
begin
  if CurUninstallStep <> usPostUninstall then
    exit;
  CurrentPath := ReadUserPath();
  Entry := ';' + ExpandConstant('{app}');
  Position := Pos(Lowercase(Entry), Lowercase(CurrentPath));
  if Position > 0 then
  begin
    Delete(CurrentPath, Position, Length(Entry));
    RegWriteExpandStringValue(HKEY_CURRENT_USER, PathKey, 'Path', CurrentPath);
  end;
end;
