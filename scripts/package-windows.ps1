param([string]$Configuration='Release',[string]$Iscc='ISCC.exe',[ValidateSet('x64')][string]$Architecture='x64',[string]$BuildDirectory='')
$ErrorActionPreference='Stop'
$Architecture='x64'
$root=Split-Path $PSScriptRoot -Parent
# CMake is the single release-version source for plugin and installer.
$project=Get-Content -LiteralPath (Join-Path $root 'CMakeLists.txt') -Raw
$version=[regex]::Match($project,'(?m)^project\(GBoyAdvance2\s+VERSION\s+(\d+\.\d+\.\d+)').Groups[1].Value
if (-not $version) { throw 'Cannot read the product version from CMakeLists.txt.' }
if(-not $BuildDirectory){$BuildDirectory='build'}
$artifacts=Join-Path $root "$BuildDirectory/GBoyAdvance2_artefacts/$Configuration"
$vst=Join-Path $artifacts 'VST3\G Boy Advance 2.vst3'
$standalone=Join-Path $artifacts 'Standalone\G Boy Advance 2.exe'
if (-not (Test-Path $vst) -or -not (Test-Path $standalone)) { throw 'Build the Windows targets first.' }
$dist=Join-Path $root 'dist'
New-Item -ItemType Directory -Force $dist | Out-Null
$stage=Join-Path $dist "G Boy Advance 2-$Architecture"
# A clean stage prevents stale runtime files from leaking into a new archive.
if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item -Recurse -Force $vst $stage
Copy-Item -Force $standalone,$(Join-Path $root 'README.md'),$(Join-Path $root 'docs\USER_MANUAL.md'),$(Join-Path $root 'docs\LOOP_GENERATOR.md'),$(Join-Path $root 'docs\RELEASE_0_23_0.md'),$(Join-Path $root 'docs\RELEASE_0_23_1.md'),$(Join-Path $root 'docs\RELEASE_0_24_0.md'),$(Join-Path $root 'docs\RELEASE_0_25_0.md'),$(Join-Path $root 'docs\RELEASE_0_26_0.md'),$(Join-Path $root 'docs\RELEASE_0_26_1.md'),$(Join-Path $root 'docs\RELEASE_0_27_0.md'),$(Join-Path $root 'docs\RELEASE_0_27_1.md'),$(Join-Path $root 'docs\RELEASE_0_27_2.md'),$(Join-Path $root 'docs\RELEASE_0_28_0.md'),$(Join-Path $root 'docs\RELEASE_0_28_1.md'),$(Join-Path $root 'docs\RELEASE_0_28_2.md'),$(Join-Path $root 'docs\RELEASE_0_28_3.md'),$(Join-Path $root 'docs\RELEASE_0_28_4.md'),$(Join-Path $root 'docs\RELEASE_0_28_5.md'),$(Join-Path $root 'docs\RELEASE_0_28_6.md'),$(Join-Path $root 'docs\RELEASE_0_28_7.md'),$(Join-Path $root 'docs\RELEASE_0_28_8.md'),$(Join-Path $root 'docs\RELEASE_0_28_9.md') $stage
Copy-Item -Force (Join-Path $root 'docs\FL_STUDIO.md'),(Join-Path $root 'scripts\collect-windows-diagnostics.ps1') $stage
$factory=Join-Path $stage 'Presets'
New-Item -ItemType Directory -Force $factory | Out-Null
Copy-Item -Force (Join-Path $root 'Presets\factory.json') $factory
Copy-Item -Force (Join-Path $root 'docs\LICENSING.md') $stage
Copy-Item -Recurse -Force (Join-Path $root 'docs\licenses') (Join-Path $stage 'Third-party notices')
Compress-Archive -Force -Path "$stage\*" -DestinationPath (Join-Path $dist "G-Boy-Advance-2-Windows-$Architecture.zip")
& $Iscc "/DAppVersion=$version" "/DTargetArch=$Architecture" "/DArtifacts=$artifacts" "/DOutput=$dist" (Join-Path $root 'packaging\installer.iss')
if ($LASTEXITCODE -ne 0) { throw 'Inno Setup compilation failed.' }
