#define MyAppName "CrashAnalyzerAndroid"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "CrashAnalyzerAndroid"
#define MyAppExeName "CrashAnalyzerAndroid.exe"
#define MyRepoRoot AddBackslash(SourcePath) + "..\\"
#define MyStageDir MyRepoRoot + "dist\\stage\\CrashAnalyzerAndroid"
#define MyOutputDir MyRepoRoot + "dist\\installer"
#define MySetupIconFile MyRepoRoot + "assets\\app-icon.ico"

[Setup]
AppId={{C8C597E8-5A44-4B1C-88B7-3E0A5A5A4A31}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
OutputDir={#MyOutputDir}
OutputBaseFilename=CrashAnalyzerAndroid-Setup
Compression=lzma
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
SetupIconFile={#MySetupIconFile}
UninstallDisplayIcon={app}\{#MyAppExeName}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#MyStageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
