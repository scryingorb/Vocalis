# Destructive lifecycle checks belong only on a fresh GitHub-hosted VM.
$ErrorActionPreference = 'Stop'
if ($env:RUNNER_ENVIRONMENT -ne 'github-hosted' -or $env:GITHUB_ACTIONS -ne 'true' -or
    $env:GITHUB_REPOSITORY -ne 'scryingorb/Vocalis' -or $env:RUNNER_OS -ne 'Windows') {
    throw 'Requires an isolated GitHub-hosted Windows runner.'
}
. (Join-Path $PSScriptRoot 'ReleaseValidation.ps1')
. (Join-Path $PSScriptRoot 'StudioBundle.ps1')
$root = Split-Path $PSScriptRoot -Parent
$studio = @(Get-ChildItem "$root/build/setup/*-Studio-Setup.exe" -File)
if ($studio.Count -ne 1) { throw 'Expected one Studio installer.' }
$legacy = Join-Path $root 'dist/Vocalis-1.0.0-Setup.exe'
if ((Get-FileHash $legacy).Hash -ne '2566F3E1917EC3E84C7A732F0A15F8A8712B7B146B0437BC3D7BE800A4F79EE8') {
    throw 'Unexpected legacy installer.'
}
$bundle = Join-Path $env:CommonProgramFiles 'VST3/Vocalis.vst3'
$module = Join-Path $bundle 'Contents/x86_64-win/Vocalis.vst3'
$docs = Join-Path $env:ProgramFiles 'Vocalis'
$neighbor = Join-Path $env:CommonProgramFiles 'VST3/Vocalis-test-neighbor.txt'
$source = Join-Path $env:RUNNER_TEMP 'studio-review/Vocalis.vst3'
$expected = @(Get-VocalisBundleHashes $source)
foreach ($path in @($docs,$bundle,$neighbor)) {
    if (Test-Path -LiteralPath $path) { throw "Runner is not clean: $path" }
}
function Invoke-SetupCheck([string]$File, [string]$Stage) {
    $log = Join-Path $env:RUNNER_TEMP "$Stage.log"
    $process = Start-Process -FilePath $File -ArgumentList '/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-',"/LOG=`"$log`"" -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode -ne 0) {
        Get-Content $log -Tail 30
        throw "$Stage failed with code $($process.ExitCode)"
    }
}
function Assert-StudioInstallation {
    Assert-VocalisBundleUnchanged $bundle $expected
    Assert-StudioModule $root $module
    if (!(Test-Path "$docs/docs/UIRedesign.md") -or !(Test-Path "$docs/docs/screenshots/design-airy.png")) {
        throw 'Missing editor documentation.'
    }
    Write-Host "Installed Studio SHA-256: $((Get-FileHash $module).Hash)"
}
function Test-StudioUninstall {
    $uninstallers = @(Get-ChildItem "$docs/unins*.exe" -File)
    if ($uninstallers.Count -ne 1) { throw 'Expected one Vocalis uninstall entry.' }
    Invoke-SetupCheck $uninstallers[0].FullName 'uninstall'
    if ((Test-Path $bundle) -or (Test-Path "$docs/README.md") -or !(Test-Path $neighbor)) {
        throw 'Unexpected files after removal.'
    }
}
Invoke-SetupCheck $studio[0].FullName 'clean'
Assert-StudioInstallation
Set-Content -LiteralPath $neighbor -Value 'unrelated file'
Test-StudioUninstall
Write-Host 'PASS: Studio clean install and uninstall'
Invoke-SetupCheck $legacy 'legacy'
if (!(Test-Path $module) -or (Get-FileHash $module).Hash -eq (Get-FileHash "$source/Contents/x86_64-win/Vocalis.vst3").Hash) {
    throw 'Original VST3 was not installed.'
}
$oldRejected = $false
try { Assert-StudioModule $root $module } catch { if ($_.Exception.Message -notlike 'Missing Studio dial*') { throw }; $oldRejected = $true }
if (!$oldRejected) { throw 'Legacy VST3 passed the Studio guard.' }
Set-Content "$docs/user-note.txt" 'preserve'
Invoke-SetupCheck $studio[0].FullName 'upgrade'
Assert-StudioInstallation
Test-StudioUninstall
if ((Get-Content "$docs/user-note.txt") -ne 'preserve' -or (Get-Content $neighbor) -ne 'unrelated file') {
    throw 'Unrelated files changed.'
}
Write-Host 'PASS: Original installer upgraded to Studio, verified all files, preserved unrelated files'
