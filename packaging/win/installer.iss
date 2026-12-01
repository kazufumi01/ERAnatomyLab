; ER Anatomy Lab — Windows インストーラー（Inno Setup 6）
; GitHub Actions から:  iscc /DMyAppVersion=0.6.0 /DArtDir=..\..\build\ERAnatomyLab_artefacts\Release packaging\win\installer.iss
; 出力: dist\ERAnatomyLab-<ver>-win64.exe （コード署名なし）

#ifndef MyAppVersion
  #define MyAppVersion "0.6.0"
#endif
#ifndef ArtDir
  #define ArtDir "..\..\build\ERAnatomyLab_artefacts\Release"
#endif
#define MyAppName "ER Anatomy Lab"

[Setup]
AppId={{3E9A4D20-7B51-4C8E-9A14-4552416E6174}
AppName=ER Anatomy Lab
AppVersion={#MyAppVersion}
AppPublisher=JPK (by Johan Plus Kei)
AppPublisherURL=https://kazufumi01.github.io/
DefaultDirName={autopf}\JPK\ERAnatomyLab
DefaultGroupName=JPK
DisableProgramGroupPage=yes
LicenseFile=license-win.txt
OutputDir=..\..\dist
OutputBaseFilename=ERAnatomyLab-{#MyAppVersion}-win64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=ER Anatomy Lab

[Languages]
Name: "ja"; MessagesFile: "compiler:Languages\Japanese.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full";   Description: "Full / すべて"
Name: "custom"; Description: "Custom / カスタム"; Flags: iscustom

[Components]
Name: "vst3";       Description: "VST3 plug-in (Live / Cubase / Studio One / FL Studio …)"; Types: full custom
Name: "standalone"; Description: "Standalone app / DAWなしで試せるアプリ";                  Types: full

[Files]
Source: "{#ArtDir}\VST3\{#MyAppName}.vst3\*"; DestDir: "{commoncf64}\VST3\{#MyAppName}.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ArtDir}\Standalone\{#MyAppName}.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{group}\ER Anatomy Lab"; Filename: "{app}\{#MyAppName}.exe"; Components: standalone
Name: "{group}\Uninstall ER Anatomy Lab"; Filename: "{uninstallexe}"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#MyAppName}.vst3"
