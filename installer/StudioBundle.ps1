# The legacy editor and Studio both report 1.0.0. JUCE embeds Dials.png
# byte-for-byte in the new module, even in a stripped Release build.
function Assert-StudioModule([string]$Root, [string]$Module) {
    $dialFile = Join-Path $Root 'Assets/Dials.png'
    $latin1 = [Text.Encoding]::GetEncoding(28591)
    $dials = $latin1.GetString([IO.File]::ReadAllBytes($dialFile))
    $image = $latin1.GetString([IO.File]::ReadAllBytes($Module))
    if (!$dials.Length -or !$image.Contains($dials)) {
        throw 'Missing Studio dial artwork. Rebuild the current Release VST3 before packaging.'
    }
}

# The hosted packaging job can reuse the exact VST3 that already passed
# Windows editor review. Local builds still run CTest from the build tree.
function Get-ReviewedStudioBundle([string]$Root, [long]$RunId) {
    if ($env:GITHUB_ACTIONS -ne 'true' -or $env:GITHUB_REPOSITORY -ne 'scryingorb/Vocalis' -or $RunId -le 0) {
        throw 'Review artifacts can only be packaged by the Vocalis Actions workflow.'
    }
    $api = "repos/$env:GITHUB_REPOSITORY/actions"
    $run = gh api "$api/runs/$RunId" | ConvertFrom-Json
    if ($LASTEXITCODE -or $run.conclusion -ne 'success' -or $run.path -ne '.github/workflows/windows-editor.yml' -or
        $run.head_repository.full_name -ne $env:GITHUB_REPOSITORY -or $run.event -notin @('push','workflow_dispatch') -or
        $run.head_branch -notin @('main','codex/vocalis-studio-editor') -or $run.head_sha -notmatch '^[a-f0-9]{40}$') {
        throw 'Expected a successful Windows editor review from the official source.'
    }
    git -C $Root diff --exit-code --quiet $run.head_sha HEAD -- Source Tests Assets CMakeLists.txt LICENSES THIRD_PARTY_NOTICES.md .github/workflows/windows-editor.yml tools/PackageRelease.ps1 installer/ReleaseValidation.ps1
    if ($LASTEXITCODE) { throw 'The editor or its checks changed. Run Windows editor review again.' }
    $items = gh api "$api/runs/$RunId/artifacts" | ConvertFrom-Json
    $zip = @($items.artifacts | Where-Object { $_.name -eq 'Vocalis-Windows-x64-Review' -and !$_.expired })
    if ($LASTEXITCODE -or $zip.Count -ne 1 -or $zip[0].digest -notmatch '^sha256:[0-9a-f]{64}$') {
        throw 'The verified review archive is unavailable.'
    }
    $archive = Join-Path $env:RUNNER_TEMP 'studio-review.zip'
    $target = Join-Path $env:RUNNER_TEMP 'studio-review'
    if (Test-Path -LiteralPath $target) { throw 'Expected a fresh staging directory.' }
    gh api "$api/artifacts/$($zip[0].id)/zip" > $archive
    if ($LASTEXITCODE -or "sha256:$((Get-FileHash -LiteralPath $archive).Hash)" -ne $zip[0].digest) {
        throw 'Windows review artifact digest mismatch.'
    }
    Expand-Archive -LiteralPath $archive -DestinationPath $target
    $bundle = Join-Path $target 'Vocalis.vst3'
    $expected = @(Get-Content -LiteralPath (Join-Path $target 'SHA256SUMS.txt') | ForEach-Object {
        if ($_ -match '^([0-9a-f]{64})  Vocalis\.vst3/(.+)$') { "$($Matches[1])  $($Matches[2])" }
    })
    if (!$expected.Count) { throw 'Missing review manifest.' }
    Assert-VocalisBundleUnchanged $bundle $expected
    $module = Join-Path $bundle 'Contents/x86_64-win/Vocalis.vst3'
    Write-Host "Using run $RunId at $($run.head_sha), artifact $($zip[0].digest)"
    [pscustomobject]@{ Version=(Get-Item $module).VersionInfo.ProductVersion; Bundle=$bundle; Hashes=$expected; ModuleHash=(Get-FileHash $module).Hash }
}
