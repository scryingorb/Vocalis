# Vocalis Studio installer for Windows x64

[Download Studio Setup](https://github.com/scryingorb/Vocalis/raw/refs/heads/main/dist/Vocalis-1.0.0-Studio-Setup.exe) � [SHA-256 checksums](../dist/SHA256SUMS.txt)

Use **Vocalis-1.0.0-Studio-Setup.exe** for the redesigned editor. The original
[1.0.0 installer](../dist/Vocalis-1.0.0-Setup.exe) remains available for the earlier interface.
Both use the same VST3 identifiers and Inno AppId, `745846CB-3E2F-4EB3-9D76-6B6B3469742A`.
Installing either version replaces the other in the standard scan path.

1. Close all audio hosts and keep backups outside plugin scan paths.
2. Run Studio Setup with administrator privileges. The installer is unsigned.
3. In FL Studio, open **Options > Manage plugins**, enable verification and
   rescanning of previously verified plugins, then choose **Find installed plugins**.
4. Insert Vocalis in a Mixer effect slot. Look for the orange Bloom dial.
   If another copy opens, verify the plugin path in Manage plugins.

The installer writes the complete bundle to
`C:\Program Files\Common Files\VST3\Vocalis.vst3` and verifies the module's
SHA-256 after copying. Documentation and the uninstaller live under
`C:\Program Files\Vocalis`. The plugin bundle is application-owned and is
removed during uninstall. Keep personal files elsewhere. Setup leaves DAW
settings untouched. Install the supported Microsoft Visual C++ v14 x64
runtime separately if needed.

## Build from source

Use a current Release build with tests enabled and Inno Setup 6.3 or newer.
The [main README](../README.md) has the CMake commands. In PowerShell run

```powershell
./installer/BuildInstaller.ps1 -BuildDirectory build -OutputDirectory build/installer-review
```

The default output directory is `dist`. Existing EXEs are never overwritten.
Use `-IsccPath` or `-CTestPath` to specify existing tools. The helper checks
the version and embedded Studio dial asset, runs the Release regression, hashes
the bundle before and after compilation, then records the EXE checksum.

## Package the tested Windows build

Run **Windows editor review** first. Provide its successful run ID to
**Windows Studio installer** in GitHub Actions. The installer job verifies the
source repository, workflow, build inputs, archive digest and complete bundle
manifest before using the already tested VST3. An expired or incompatible
artifact requires a new editor review. The job produces a review archive.
It does not publish a release or update tracked downloads.

The lifecycle test runs only on a fresh GitHub-hosted Windows runner. It checks
a clean install, removal, installation of the original 1.0.0 EXE, upgrade to
Studio and a second removal. Both installations must match the entire reviewed
bundle. The test checks that unrelated files survive and rejects a legacy module
as input to Studio packaging.

## Remaining manual checks

- Review the setup wizard, elevation, locked files, cancellation and missing runtime behavior.
- In FL Studio, play a vocal, check automation and reopen a copy of an existing session.
- Check distribution terms and code signing before commercial distribution.
  The current Inno compiler reports non-commercial use. The VST3 is unsigned.
