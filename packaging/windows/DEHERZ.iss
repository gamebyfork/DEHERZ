#ifndef MyAppVersion
  #define MyAppVersion "1.1.0"
#endif

#ifndef ArtifactDir
  #define ArtifactDir "..\\..\\build\\DEHERZ_artefacts\\Release\\VST3"
#endif

[Setup]
AppId={{6FB6A6F7-47BA-4795-8298-E5F441899A8D}
AppName=DEHERZ
AppVersion={#MyAppVersion}
AppPublisher=fork
DefaultDirName={commoncf}\VST3
DisableProgramGroupPage=yes
UsePreviousAppDir=no
PrivilegesRequired=admin
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
WizardStyle=modern
InfoBeforeFile=..\..\docs\QuickStart.txt
OutputDir=..\..\dist\windows
OutputBaseFilename=DEHERZ-{#MyAppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
UninstallDisplayName=DEHERZ VST3
DisableDirPage=no

[Types]
Name: "full"; Description: "Typical installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plug-in"; Types: full custom

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[Files]
Source: "{#ArtifactDir}\*"; DestDir: "{app}\DEHERZ.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\docs\QuickStart.txt"; DestDir: "{app}\DEHERZ-Docs"; Flags: ignoreversion
Source: "..\..\docs\ThirdPartyNotices.txt"; DestDir: "{app}\DEHERZ-Docs"; Flags: ignoreversion
Source: "..\..\LICENSE"; DestDir: "{app}\DEHERZ-Docs"; DestName: "LICENSE-AGPLv3.txt"; Flags: ignoreversion
Source: "..\..\docs\JUCE.spdx.json"; DestDir: "{app}\DEHERZ-Docs"; Flags: ignoreversion
Source: "..\..\Assets\OFL.txt"; DestDir: "{app}\DEHERZ-Docs"; Flags: ignoreversion
Source: "..\..\docs\licenses\*"; DestDir: "{app}\DEHERZ-Docs\licenses"; Flags: ignoreversion recursesubdirs createallsubdirs
