; Wizky Windows x64 installer (Inno Setup 6)
#define MyAppName "Wizky"
#define MyAppVersion "0.3.0"
#define MyAppPublisher "Wizky Project"

[Setup]
AppId={{9D9E2E0D-8F54-4C9A-8F19-3C6A5B79D2C1}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\Wizky
DefaultGroupName=Wizky
UninstallDisplayIcon={app}\wizky_manager.exe
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename=Wizky-Setup-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
DisableProgramGroupPage=yes

[Files]
Source: "..\dist\wizky.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\wizky_manager.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\*.dll"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist
Source: "..\dist\README.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Wizky Manager"; Filename: "{app}\wizky_manager.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\Wizky Manager"; Filename: "{app}\wizky_manager.exe"; WorkingDir: "{app}"

[Run]
Filename: "{app}\wizky_manager.exe"; Description: "تشغيل Wizky Manager"; Flags: postinstall nowait skipifsilent
