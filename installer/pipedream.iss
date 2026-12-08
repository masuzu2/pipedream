; PipeDream installer (Inno Setup 6)
#define AppName "PipeDream"
#define AppVersion "1.3.0"
#define AppExe "pipedream.exe"

[Setup]
AppId={{8E7B4C1A-52D0-4E6E-9A3B-PIPE0DREAM01}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=PipeDream
DefaultDirName={localappdata}\{#AppName}
DisableProgramGroupPage=yes
OutputDir=.
OutputBaseFilename=PipeDream-Setup-{#AppVersion}
SetupIconFile=..\resources\pipedream.ico
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
CloseApplications=force
UninstallDisplayIcon={app}\{#AppExe}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\Release\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Registry]
; remove autostart entry on uninstall (the app manages it while installed)
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "PipeDream"; Flags: uninsdeletevalue

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
