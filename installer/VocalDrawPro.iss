[Setup]
AppName=VOCAL DRAW PRO
AppVersion=1.0.0
AppPublisher=PRO BY IVER CHAMBI
DefaultDirName={commoncf64}\VST3\VOCAL DRAW PRO.vst3
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
UninstallFilesDir={commonappdata}\PRO BY IVER CHAMBI\VocalDrawPro
OutputDir=Output
OutputBaseFilename=VocalDrawPro-1.0.0-Windows-x64
Compression=lzma2
SolidCompression=yes

[Files]
Source: "..\build\VocalDrawPro_artefacts\Release\VST3\VOCAL DRAW PRO.vst3\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
