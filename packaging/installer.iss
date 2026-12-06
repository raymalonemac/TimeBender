; TimeBender Windows installer (Inno Setup 6). Built by GitHub Actions:
;   iscc /DAppVer=1.0.N packaging\installer.iss
#ifndef AppVer
  #define AppVer "1.0.0"
#endif

[Setup]
AppId={{6D4C9E2A-3B7F-4E1A-9C55-7A1B2C3D4E5F}
AppName=TimeBender
AppVersion={#AppVer}
AppPublisher=Ray Malone
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayName=TimeBender (VST3)
OutputDir=..
OutputBaseFilename=TimeBender-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "..\build\TimeBender_artefacts\Release\VST3\TimeBender.vst3\*"; DestDir: "{commoncf64}\VST3\TimeBender.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
