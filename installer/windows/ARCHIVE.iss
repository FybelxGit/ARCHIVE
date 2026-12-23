; Inno Setup script for ARCHIVE (Windows, 64-bit).  iscc /DAppVersion=0.1.0 /DDist=<abs path to dist> installer\windows\ARCHIVE.iss
[Setup]
AppId={{8C41E7B6-0D5A-4F19-9B37-A2E60C4D71F8}
AppName=ARCHIVE
AppVersion={#AppVersion}
AppPublisher=Fybel Audio
DefaultDirName={commonpf64}\Fybel Audio\ARCHIVE
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=ARCHIVE-{#AppVersion}-Windows-Setup
OutputDir={#Dist}\..\installer-out
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
SetupIconFile=ARCHIVE.ico
WizardImageFile=welcome.bmp
WizardSmallImageFile=header.bmp
CloseApplications=yes
[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom
[Components]
Name: "vst3"; Description: "VST3 (FL Studio, Ableton Live, Cubase ...)"; Types: full custom
Name: "clap"; Description: "CLAP (Bitwig, Reaper, FL Studio 2024+ ...)"; Types: full
Name: "standalone"; Description: "Standalone app"; Types: full
[Files]
Source: "{#Dist}\VST3\ARCHIVE.vst3\*"; DestDir: "{commoncf64}\VST3\ARCHIVE.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#Dist}\CLAP\ARCHIVE.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion
Source: "{#Dist}\Standalone\ARCHIVE.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
[Icons]
Name: "{autoprograms}\ARCHIVE"; Filename: "{app}\ARCHIVE.exe"; Components: standalone
