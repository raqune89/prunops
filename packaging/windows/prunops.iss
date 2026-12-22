; PrUn Ops Windows Installer Script (Inno Setup 6)
; Custom APEX-styled wizard artwork & branding for both Production and Dev builds.
; Upgrades cleanly in-place while preserving all user data in %LOCALAPPDATA%\prunops\.

#ifndef MyAppVersion
  #define MyAppVersion "0.1.2"
#endif

#ifdef MyDevBuild
  #define MyAppName "PrUn Ops Dev"
  #define MyAppId "{{C3E91F4A-7D2B-4C61-B80E-5F1A9D3C2E77}}"
  #define MyOutputBase "prunops-dev-windows-x64-setup"
  #define MyIconFile "..\..\share\prunops-dev.ico"
  #define MySidebarImg "wizard_sidebar_dev.bmp"
  #define MySmallImg "wizard_small_dev.bmp"
  #define MySubtitle "Pre-Release Development & Testing Build"
  #define MyDataDir "%LOCALAPPDATA%\prunops-dev\"
#else
  #define MyAppName "PrUn Ops"
  #define MyAppId "{{7B4D9C1E-2E5A-4F8B-9D1C-8A3F6E2B4D10}}"
  #define MyOutputBase "prunops-windows-x64-setup"
  #define MyIconFile "..\..\share\prunops.ico"
  #define MySidebarImg "wizard_sidebar.bmp"
  #define MySmallImg "wizard_small.bmp"
  #define MySubtitle "Prosperous Universe APEX Operations & Base Planner"
  #define MyDataDir "%LOCALAPPDATA%\prunops\"
#endif

#define MyAppPublisher "PrUn Ops Contributors"
#define MyAppURL "https://github.com/raqune89/prunops"
#define MyAppExeName "prunops.exe"

[Setup]
AppId={#MyAppId}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} v{#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}/issues
AppUpdatesURL={#MyAppURL}/releases
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
AllowNoIcons=yes
LicenseFile=..\..\LICENSE
OutputDir=..\..
OutputBaseFilename={#MyOutputBase}
SetupIconFile={#MyIconFile}
UninstallDisplayIcon={app}\{#MyAppExeName}
WizardImageFile={#MySidebarImg}
WizardSmallImageFile={#MySmallImg}
WizardImageStretch=yes
WizardImageBackColor=$16191E
WizardSmallImageBackColor=$26343E
WizardStyle=modern
WizardResizable=no
Compression=lzma2/ultra64
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
CloseApplications=yes
RestartApplications=yes
DisableProgramGroupPage=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Messages]
SetupWindowTitle={#MyAppName} v{#MyAppVersion} — APEX Setup
WelcomeLabel1=Install {#MyAppName} v{#MyAppVersion}
WelcomeLabel2={#MySubtitle}%n%nThis wizard installs or upgrades {#MyAppName} on your computer.%n%n• 100% read-only FIO integration (never asks for your PrUn password)%n• All plans, goals, trips, and settings stay safely in {#MyDataDir}%n• Future updates upgrade cleanly in-place with zero data loss%n%nClick Next to continue, or Cancel to exit Setup.
FinishedHeadingLabel={#MyAppName} v{#MyAppVersion} is Ready
FinishedLabelNoIcons={#MyAppName} has been installed on your computer.
FinishedLabel={#MyAppName} has been installed and is ready for launch.%n%nYour local plans, goals, and FIO cache remain safely preserved in {#MyDataDir}.

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "..\..\dist\prunops\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall
