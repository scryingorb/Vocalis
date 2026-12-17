#define ProductName "Vocalis"
#ifndef ProductVersion
  #error "Use BuildInstaller.ps1 to supply the CMake product version and validate tests."
#endif
#define Publisher "Vocalis Audio"
#define ProjectRoot AddBackslash(SourcePath) + ".."
#ifndef BundleSource
  #error "Use BuildInstaller.ps1 to supply the validated bundle."
#endif
#ifndef ModuleHash
  #error "Use BuildInstaller.ps1 to supply the tested studio module hash."
#endif
#define OutputName ProductName + "-" + ProductVersion + "-Studio-Setup"

[Setup]
; Permanent installer identity: NEVER regenerate for subsequent releases.
AppId={{745846CB-3E2F-4EB3-9D76-6B6B3469742A}
AppName={#ProductName}
AppVersion={#ProductVersion}
AppVerName={#ProductName} {#ProductVersion} Studio Editor
AppPublisher={#Publisher}
VersionInfoVersion={#ProductVersion}
DefaultDirName={commonpf64}\Vocalis
UsePreviousAppDir=no
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir={#ProjectRoot}\dist
OutputBaseFilename={#OutputName}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
DisableWelcomePage=no
DisableFinishedPage=no
InfoBeforeFile=Prerequisites.txt
LicenseFile={#ProjectRoot}\LICENSE.txt
Uninstallable=yes
UninstallDisplayName={#ProductName} {#ProductVersion} Studio Editor
UninstallFilesDir={app}
CloseApplications=yes
RestartApplications=no
; Signing integration point: configure an actual trusted SignTool in ISCC,
; then add SignTool=<configured-name> and SignedUninstaller=yes here.

[Files]
; Copy CONTENTS into the one outer bundle; never nest Vocalis.vst3 twice.
Source: "{#BundleSource}\*"; DestDir: "{commoncf64}\VST3\Vocalis.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ProjectRoot}\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#ProjectRoot}\THIRD_PARTY_NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#ProjectRoot}\LICENSES\*"; DestDir: "{app}\LICENSES"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ProjectRoot}\docs\ReleaseChecklist.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "{#ProjectRoot}\docs\ReleaseCandidate.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "{#ProjectRoot}\docs\CurrentAudit.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "{#ProjectRoot}\docs\UIRedesign.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "{#ProjectRoot}\docs\screenshots\design-*.png"; DestDir: "{app}\docs\screenshots"; Flags: ignoreversion
Source: "{#ProjectRoot}\LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion

[InstallDelete]
; Let Inno replace the module in place. Keep the previous bundle intact if
; the host has not released the DLL. Remove only the obsolete nested bundle.
Type: filesandordirs; Name: "{commoncf64}\VST3\Vocalis.vst3\Vocalis.vst3"

[UninstallDelete]
; Never remove the shared VST3 parent or any other plugin.
Type: filesandordirs; Name: "{commoncf64}\VST3\Vocalis.vst3"
; Installed docs are tracked by Inno; preserve any unrelated user-added files.
Type: dirifempty; Name: "{app}\docs"
Type: dirifempty; Name: "{app}\LICENSES"
Type: dirifempty; Name: "{app}"

[Run]
Filename: "{sys}\notepad.exe"; Parameters: """{app}\README.md"""; Description: "Open the Vocalis README"; Flags: postinstall unchecked nowait skipifsilent runasoriginaluser

[Messages]
WelcomeLabel2=This installs the Vocalis Studio Editor for Windows x64. It updates the existing Vocalis VST3 in place.%n%nClose FL Studio and other audio hosts before continuing.%n%nMicrosoft Visual C++ v14 x64 Redistributable is required.
FinishedLabel=The Vocalis Studio Editor is installed. Open FL Studio, rescan previously verified plugins in Manage plugins, then load Vocalis in a Mixer effect slot.

[Code]
procedure CurStepChanged(CurStep: TSetupStep);
var
  ModulePath: String;
begin
  if CurStep = ssPostInstall then
  begin
    ModulePath := ExpandConstant('{commoncf64}\VST3\Vocalis.vst3\Contents\x86_64-win\Vocalis.vst3');
    if (not FileExists(ModulePath)) or
       (CompareText(GetSHA256OfFile(ModulePath), '{#ModuleHash}') <> 0) then
      RaiseException('Vocalis Studio Editor could not be verified. Close all audio hosts and run setup again.');
  end;
end;

