# PrusaSlicer Mod v1.4

[User manual](MOD_MANUAL.md) · [Changelog](MOD_CHANGELOG.md) · [Upstream README](README.md)

This fork of PrusaSlicer 2.9.4 adds controls for seam placement, perimeter direction and continuous extrusion on concentric walls. Its experimental seam planner was developed for flexible bellows. The working branch is **release-2.9.4-mod**.

For a first test, select an FFF printer, open **Modifications** and save a copy of your print preset. Continuous seams are off by default. [Compare a direct join with a smooth crossover](MOD_MANUAL.md#first-comparison) before changing several settings at once.

## Update an existing Windows build

Close PrusaSlicer first. These PowerShell examples use a short local path and a Visual Studio Release build. Change the root if your checkout is elsewhere.

```powershell
Set-Location 'C:\src\PrusaSlicer-Mod'
git remote -v
git branch --show-current
git status --short
```

Check that origin points to U-Type/PrusaSlicer and that the current branch is release-2.9.4-mod. Preserve any local source edits before updating. If Git reports a conflict, stop and review it.

```powershell
git pull --ff-only origin release-2.9.4-mod
if ($LASTEXITCODE -ne 0) { throw 'Update failed' }
Get-Content .\src\slic3r\GUI\PrusaModVersion.hpp
```

Continue with [Build and launch](#build-and-launch). An existing configured checkout can reuse its dependencies. The branch includes the seam and title changes. Skip the old standalone patch installers.

## Set up a new Windows checkout

Install Git, CMake and Visual Studio 2022 with Desktop development with C++. Open an x64 Developer PowerShell. Keep the checkout near the drive root because dependency paths can be long. Use an empty destination.

```powershell
git clone --branch release-2.9.4-mod https://github.com/U-Type/PrusaSlicer.git C:\src\PrusaSlicer-Mod
if ($LASTEXITCODE -ne 0) { throw 'Clone failed' }
Set-Location 'C:\src\PrusaSlicer-Mod'
cmake -S deps -B deps/build -G "Visual Studio 17 2022" -A x64 -DDEP_DEBUG=OFF
if ($LASTEXITCODE -ne 0) { throw 'Dependency configuration failed' }
cmake --build deps/build --config Release
if ($LASTEXITCODE -ne 0) { throw 'Dependency build failed' }
$prefix = (Resolve-Path '.\deps\build\destdir\usr\local' -ErrorAction Stop).Path
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$prefix"
if ($LASTEXITCODE -ne 0) { throw 'Application configuration failed' }
```

See the [upstream Windows build notes](doc/How%20to%20build%20-%20Windows.md) for alternative setups. Use this fork's clone URL and branch.

## Build and launch

Run from the source root after either procedure above.

```powershell
cmake --build build --config Release --parallel
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
$release = Join-Path $PWD 'build\src\Release'
robocopy .\resources "$release\resources" /E /R:2 /W:2
if ($LASTEXITCODE -ge 8) { throw 'Resource copy failed' }
if (!(Test-Path "$release\resources\profiles")) { throw 'Missing profiles' }
Start-Process "$release\prusa-slicer.exe" -WorkingDirectory $release
```

Check the title bar for **Mod v1.4**. A launcher can retain an older timestamp when only PrusaSlicer.dll was rebuilt. Launch the executable beside the new DLL. A missing resources\\profiles error means the runtime resources need copying into that same directory.

For a local portable copy, keep the executables, runtime DLLs and resources together. Keep matching PDBs separately for crash debugging. Generated build directories and the downloaded dependency build tree do not belong in a source backup. Keep the dependency recipes under `deps`.

## Versioning and maintenance

[PrusaModVersion.hpp](src/slic3r/GUI/PrusaModVersion.hpp) supplies the mod label independently of the upstream release. Ordinary builds retain that label. Increment the minor number once per functional release, including v1.9 → v1.10 → v1.11. Update this overview, the manual and the changelog together. Documentation-only changes retain the existing version.
