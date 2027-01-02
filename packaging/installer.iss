#ifndef Artifacts
  #define Artifacts "..\build\GBoyAdvance2_artefacts\Release"
#endif
#ifndef Output
  #define Output "..\dist"
#endif
#ifndef AppVersion
  #error AppVersion must be supplied by scripts/package-windows.ps1 from CMakeLists.txt
#endif
#ifndef TargetArch
  #define TargetArch "x64"
#endif
#if TargetArch != "x64"
  #error Only 64-bit x64 Windows releases are supported
#endif
#define AppGuid "{{2C50A781-6FD5-4B9C-BC20-C0CF1C2D8CA2}"
#define ProgramFolder "{autopf}"
#define CommonFolder "{commoncf64}"
#define AppSuffix ""
[Setup]
AppId={#AppGuid}
AppName=G Boy Advance 2{#AppSuffix}
AppVersion={#AppVersion}
AppPublisher=Treezy Audio
DefaultDirName={#ProgramFolder}\Treezy Audio\G Boy Advance 2
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir={#Output}
OutputBaseFilename=G-Boy-Advance-2-Setup-{#TargetArch}
Compression=lzma2
SolidCompression=yes
UninstallDisplayName=G Boy Advance 2{#AppSuffix}
[Files]
Source: "{#Artifacts}\VST3\G Boy Advance 2.vst3\*"; DestDir: "{#CommonFolder}\VST3\G Boy Advance 2.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Artifacts}\Standalone\G Boy Advance 2.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\USER_MANUAL.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_2.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_3.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_4.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_9.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_8.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_7.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_6.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_5.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_24_0.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_25_0.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_26_0.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_26_1.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_27_0.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_27_1.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_1.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_28_0.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_27_2.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_23_1.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\RELEASE_0_23_0.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\LOOP_GENERATOR.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\FL_STUDIO.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\scripts\collect-windows-diagnostics.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\LICENSING.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\Presets\factory.json"; DestDir: "{app}\Factory Presets"; Flags: ignoreversion
Source: "..\docs\licenses\*"; DestDir: "{app}\Third-party notices"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{autoprograms}\G Boy Advance 2{#AppSuffix}"; Filename: "{app}\G Boy Advance 2.exe"
